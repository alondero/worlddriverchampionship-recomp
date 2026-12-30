#include "game_scene_rsp.h"
#include "guest_memory.h"

extern "C" {
void matrix_scale_pivot_turn_move(uint8_t*, recomp_context*); // out, scale, pivot, angles, position: matrix
void matrix_scale_pivot_turn_move_scaled(uint8_t*, recomp_context*); // out, scale, pivot, angles, position, size: the same, all scaled by size
void vec3_subtract_in_place(uint8_t*, recomp_context*); // a -= b
void matrix_to_rsp(uint8_t*, recomp_context*); // matrix, out: the RSP's form
void matrix_set_identity(uint8_t*, recomp_context*); // out: identity matrix
void profiler_start_span(uint8_t*, recomp_context*); // profiler: track, red, green, blue, label
void profiler_open_span_color(uint8_t*, recomp_context*); // profiler: track; returns its state
void profiler_return_to_color(uint8_t*, recomp_context*); // profiler: track, state: restore
void scene_memory_copy_matrix(uint8_t*, recomp_context*); // matrix: arena copy in the RSP's form
void scene_memory_matrices(uint8_t*, recomp_context*); // count: arena matrices
void scene_memory_viewport(uint8_t*, recomp_context*); // (): arena viewport, 16 bytes
void scene_memory_points(uint8_t*, recomp_context*); // count: arena transformed points, 16 bytes each
void scene_memory_texture_coordinates(uint8_t*, recomp_context*); // count: arena texture coordinates, 4 bytes each
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
void osRecvMesg_recomp(uint8_t*, recomp_context*);
void wdc_invalidate_cache(uint8_t*, recomp_context*); // address, bytes
}

// The viewport, and the RSP work that turns a model's points into the screen
// points the CPU later sorts polygons with. Each job ends with a signal; the
// CPU waits for as many signals as it needs jobs. Game thread.
namespace {
using namespace wdc::scene;
using wdc::guest::address;
using wdc::guest::Frame;
using wdc::guest::load_float;

constexpr gpr camera = address(0x8007ED6C);          // u32: float32 matrix, position at +0x30
constexpr gpr viewport = address(0x8007ED60);        // u32
constexpr gpr depth_scale = address(0x8007ED58), depth_offset = address(0x8007ED5C); // s32
constexpr gpr signals_expected = address(0x8007ED74); // s32
constexpr gpr signals = address(0x800B2B40);         // OSMesgQueue of 512
constexpr gpr work = address(0x800B2980);            // float32 matrix
constexpr gpr too_many_signals = address(0x8009AAB0), waiting = address(0x8009AAD4); // texts
constexpr int max_signals = 512, translation = 0x30;

// A draw: u32 address of the field that holds the model, then what the RSP made.
constexpr int draw_model = 0x0, draw_points = 0x4, draw_reflections = 0x8;
constexpr int model_points = 0x0, model_point_count = 0x4;     // s16[3] each
constexpr int model_normals = 0x20, model_normal_count = 0x24; // s8[3] each
constexpr int normal_bytes = 3, reflection_bytes = 4, normals_at_once = 0x80;

// A joint of an articulated model.
constexpr int joint_position = 0x0, joint_angles = 0xC, joint_pivot = 0x18; // float32[3]
constexpr int joint_scale = 0x24, joint_children = 0x28, joint_child_count = 0x2C;
constexpr int joint_groups = 0x30, joint_group_count = 0x34;
constexpr int group_bytes = 8, group_first = 0x0, group_points = 0x2, group_size = 0x4; // u16, u16, float32
constexpr float units_per_point = 1.0f / 32;

// The joints above the current one.
constexpr uint32_t joint_stack = 0x800B2440;
constexpr int level_bytes = 0x10, max_levels = 64;
constexpr int level_joint = 0x0, level_matrices = 0x4, level_matrix = 0x8, level_child = 0xC;

gpr model_of(const uint8_t* rdram, gpr draw) { return MEM_W(0, MEM_W(draw_model, draw)); }

struct Articulated {
    uint8_t* rdram;
    const Frame& frame;
    gpr model_draw;

    // Makes a matrix relative to rsp_model, for the RSP's later use and in RAM.
    void place(gpr matrix) const {
        rsp_load_matrix(rdram, rsp_product, matrix);
        rsp_multiply(rdram, rsp_product, rsp_model, rsp_product);
        rsp_store(rdram, matrix, rsp_product, matrix_bytes);
    }

    // Points first, first + 1, ... with the matrix in rsp_product. A load starts
    // at a multiple of 8 bytes, so up to three points before them go along.
    void transform(int first, int count) const {
        const int extra = first & 3, total = count + extra;
        const gpr from = ADD32(MEM_W(model_points, model_of(rdram, model_draw)), (first - extra) * point_bytes);
        const gpr to = ADD32(MEM_W(draw_points, model_draw), (first - extra) * transformed_bytes);
        for (int done = 0; done < total; done += points_at_once) {
            const int now = total - done > points_at_once ? points_at_once : total - done;
            const int skipped = done == 0 ? extra : 0;
            rsp_load(rdram, rsp_points, ADD32(from, done * point_bytes), (now * point_bytes + 7) & ~7);
            rsp_transform(rdram, now);
            rsp_store(rdram, ADD32(to, (done + skipped) * transformed_bytes),
                rsp_buffer + skipped * transformed_bytes, (now - skipped) * transformed_bytes);
        }
    }

    struct Matrices { gpr groups, joint; };
    // Draws a joint's own points. rsp_model holds its parent's matrix before and
    // its last group's after.
    Matrices draw(gpr joint) const {
        const auto group = [&](int i) { return ADD32(MEM_W(joint_groups, joint), i * group_bytes); };
        Matrices made{frame.call(scene_memory_matrices, int32_t(MEM_W(joint_group_count, joint))), 0};
        const auto matrix = [&](int i) { return ADD32(made.groups, i * matrix_bytes); };
        for (int i = 0; i < int32_t(MEM_W(joint_group_count, joint)); ++i) {
            frame.call(matrix_scale_pivot_turn_move_scaled, work, load_float(rdram, joint, joint_scale) * units_per_point, ADD32(joint, joint_pivot),
                ADD32(joint, joint_angles), joint, load_float(rdram, group(i), group_size));
            frame.call(matrix_to_rsp, work, matrix(i));
            place(matrix(i));
        }
        if (MEM_W(joint_child_count, joint) != 0) {
            frame.call(matrix_scale_pivot_turn_move, work, load_float(rdram, joint, joint_scale), ADD32(joint, joint_pivot),
                ADD32(joint, joint_angles), joint);
            made.joint = frame.call(scene_memory_copy_matrix, work);
            place(made.joint);
        }
        for (int i = 0; i < int32_t(MEM_W(joint_group_count, joint)); ++i) {
            rsp_load_matrix(rdram, rsp_model, matrix(i));
            rsp_multiply(rdram, rsp_model, rsp_view, rsp_product);
            transform(MEM_HU(group_first, group(i)), MEM_HU(group_points, group(i)));
        }
        return made;
    }
};
}

// model_transform_articulated_points(draw, joint): transforms an articulated model's points, the
// joint and then its children, depth first. Joints turn about their pivot.
extern "C" void model_transform_articulated_points(uint8_t* rdram, recomp_context* ctx) {
    const gpr draw = ctx->r4;
    gpr joint = ctx->r5;
    wdc_require_guest_range(draw, 8, 4);
    const Frame frame(rdram, ctx, 0xE0);
    const auto count = [&] { return int32_t(MEM_W(model_point_count, model_of(rdram, draw))); };
    MEM_W(draw_points, draw) = int32_t(frame.call(scene_memory_points, count()));
    const Articulated articulated{rdram, frame, draw};

    frame.call(matrix_set_identity, work);
    frame.call(vec3_subtract_in_place, work + translation, ADD32(MEM_W(0, camera), translation));
    const gpr world = frame.call(scene_memory_copy_matrix, work);
    rsp_load_matrix(rdram, rsp_model, world);

    const gpr bottom = address(joint_stack);
    gpr top = bottom;
    for (;;) {
        wdc_require_guest_range(joint, 0x38, 4);
        Articulated::Matrices made = articulated.draw(joint);
        int32_t child = 0;
        if (MEM_W(joint_child_count, joint) == 0) {
            // Back to the nearest joint with another child.
            do {
                if (top == bottom) {
                    frame.call(wdc_invalidate_cache, int32_t(MEM_W(draw_points, draw)), count() * transformed_bytes);
                    return;
                }
                top = ADD32(top, -level_bytes);
                joint = MEM_W(level_joint, top);
                child = MEM_W(level_child, top) + 1;
            } while (child >= int32_t(MEM_W(joint_child_count, joint)));
            made = {MEM_W(level_matrices, top), MEM_W(level_matrix, top)};
            rsp_load_matrix(rdram, rsp_model, top != bottom ? gpr(MEM_W(level_matrix - level_bytes, top)) : world); // overwritten below, as in the ROM
        }
        wdc_require_guest_index((top - bottom) / level_bytes, max_levels);
        MEM_W(level_joint, top) = int32_t(joint);
        MEM_W(level_matrices, top) = int32_t(made.groups);
        MEM_W(level_matrix, top) = int32_t(made.joint);
        MEM_W(level_child, top) = child;
        top = ADD32(top, level_bytes);
        rsp_load_matrix(rdram, rsp_model, made.joint);
        joint = MEM_W(child * 4, MEM_W(joint_children, joint));
    }
}

// model_transform_rigid_points(draw): transforms a rigid model's points with the matrix in
// rsp_product. A model without points gets no buffer.
extern "C" void model_transform_rigid_points(uint8_t* rdram, recomp_context* ctx) {
    const gpr draw = ctx->r4;
    wdc_require_guest_range(draw, 8, 4);
    const Frame frame(rdram, ctx, 0x20);
    const gpr model = model_of(rdram, draw);
    const int32_t count = MEM_W(model_point_count, model);
    if (count == 0) return;
    wdc_require_guest_index(count, 0x800000 / point_bytes);
    const gpr to = frame.call(scene_memory_points, count), from = MEM_W(model_points, model);
    MEM_W(draw_points, draw) = int32_t(to);
    for (int done = 0; done < count; done += points_at_once) {
        const int now = count - done < points_at_once ? count - done : points_at_once;
        rsp_load(rdram, rsp_points, ADD32(from, done * point_bytes), (now * point_bytes + 7) & ~7);
        rsp_transform(rdram, now);
        rsp_store(rdram, ADD32(to, done * transformed_bytes), rsp_buffer, now * transformed_bytes);
    }
}

// reflection_make_texture_coordinates(draw): makes a reflecting model's texture coordinates from
// its normals. The light vectors must be loaded. The colors made beside them
// stay in the RSP.
extern "C" void reflection_make_texture_coordinates(uint8_t* rdram, recomp_context* ctx) {
    const gpr draw = ctx->r4;
    wdc_require_guest_range(draw, 0xC, 4);
    const Frame frame(rdram, ctx, 0x20);
    const gpr model = model_of(rdram, draw);
    const int32_t count = MEM_W(model_normal_count, model);
    if (count == 0) return;
    wdc_require_guest_index(count, 0x800000 / normal_bytes);
    const gpr to = frame.call(scene_memory_texture_coordinates, count), from = MEM_W(model_normals, model);
    MEM_W(draw_reflections, draw) = int32_t(to);
    for (int done = 0; done < count; done += normals_at_once) {
        const int now = count - done < normals_at_once ? count - done : normals_at_once;
        rsp_load(rdram, rsp_buffer, ADD32(from, done * normal_bytes), (now * normal_bytes + 7) & ~7);
        command(rdram, 0x14000000 | rsp_colors << 12 | rsp_buffer,
            uint32_t(now - 1) << 24 | rsp_light_colors << 12 | rsp_texture_points);
        rsp_store(rdram, ADD32(to, done * reflection_bytes), rsp_texture_points, (now * reflection_bytes + 7) & ~7);
    }
}

// rsp_set_viewport(x, y, width, height): sets the view's rectangle on screen, in
// pixels. A negative width mirrors it. Eight s16: scale, then center, each x
// and y in quarter pixels, depth, and the fog's factor or offset.
extern "C" void rsp_set_viewport(uint8_t* rdram, recomp_context* ctx) {
    const int32_t x = ctx->r4, y = ctx->r5, width = ctx->r6, height = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    const gpr made = frame.call(scene_memory_viewport);
    MEM_W(0, viewport) = int32_t(made);
    const int32_t values[8] = {width * 2, height * -2, 0x1FF, 0x55,
        (x * 2 + (width < 0 ? -width : width)) * 2, (y * 2 + height) * 2, 0x1FF, 0};
    for (int i = 0; i < 8; ++i) MEM_H(i * 2, made) = values[i];
    rsp_load(rdram, rsp_viewport, made, 0x10);
    MEM_W(0, depth_scale) = MEM_H(4, made);
    MEM_W(0, depth_offset) = MEM_H(12, made);
}

// rsp_reset_signal_count(): a new command list has raised no signals.
extern "C" void rsp_reset_signal_count(uint8_t* rdram, recomp_context*) {
    MEM_W(0, signals_expected) = 0;
}

// rsp_end_job_with_signal(): ends a job: the RSP signals the CPU when it gets here.
extern "C" void rsp_end_job_with_signal(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0, signals_expected) = MEM_W(0, signals_expected) + 1;
    if (MEM_W(0, signals_expected) >= max_signals) frame.call(sdk_rmonPrintf_empty, too_many_signals);
    command(rdram, 0x12000000, 0);
}

// rsp_wait_job(): waits for the next job, and shows a wait in the profiler.
extern "C" void rsp_wait_job(uint8_t* rdram, recomp_context* ctx) {
    constexpr int track = 2, no_wait = 0, wait = 1;
    const Frame frame(rdram, ctx, 0x28);
    if (frame.call(osRecvMesg_recomp, signals, 0, no_wait) != 0) {
        const int32_t state = frame.call(profiler_open_span_color, track);
        frame.call(profiler_start_span, track, 0, 0, 0, waiting);
        frame.call(osRecvMesg_recomp, signals, 0, wait);
        frame.call(profiler_return_to_color, track, state);
    }
    MEM_W(0, signals_expected) = MEM_W(0, signals_expected) - 1;
}
