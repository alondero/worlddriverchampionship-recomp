#include "game_polygons.h"
#include "game_scene_room.h"
#include "game_visibility.h"
#include "guest_memory.h"

extern "C" {
void cartridge_unpack_file(uint8_t*, recomp_context*); // out, ROM start, async: read and unpack
void smoke_build_puff_squares(uint8_t*, recomp_context*); // stamp, bucket tails, last bucket, display lists: draw
void scene_append_draw(uint8_t*, recomp_context*); // scene, node: append to the draw list
void memory_copy(uint8_t*, recomp_context*); // out, source, bytes: copy
void rsp_matrix_move(uint8_t*, recomp_context*); // out matrix, scale matrix, fixed s32[3]
void model_transform_rigid_points(uint8_t*, recomp_context*); // draw one submodel
void rsp_end_job_with_signal(uint8_t*, recomp_context*); // asks the RSP to signal that the vertices are ready
void rsp_wait_job(uint8_t*, recomp_context*); // waits for the next such signal
void scene_memory_matrix(uint8_t*, recomp_context*); // arena matrix
void scene_memory_stamp_reference(uint8_t*, recomp_context*); // object: arena stamp
void scene_memory_node(uint8_t*, recomp_context*); // node type: arena node
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
}

// Draws the smoke and dust of src/game_tire_marks.cpp: one flat square per puff
// that always faces the screen (the ROM's texts call it a stamp). The scene's
// first pass has the RSP transform the puffs; the second builds the squares.
// Game thread.
namespace {
using namespace wdc::guest;

constexpr gpr active_scene = address(0x8007E570), section_scale = address(0x8007E924);
constexpr gpr view_matrix = address(0x8007ED68);
constexpr gpr viewport = address(0x8007ED60);         // N64 viewport; s16 vertical scale at +2, quarter pixels
constexpr gpr perspective_scale = address(0x8007ED64); // u16
constexpr gpr camera = address(0x8007ED6C);
constexpr int focal_length = 0x78;                    // float32, 1 / tan(half the view's angle)
constexpr gpr display = address(0x8007D75C);
constexpr int shape = 0x1C, wide_pixels = 1;          // of a display descriptor
constexpr gpr bucket_tails = address(0x8007ED9C), bucket_count = address(0x8007EDA0);
constexpr gpr packet_cursor = address(0x8007FE74), command_cursor = address(0x8007ED84);
constexpr gpr arena_full = address(0x8009A400);       // "Allocated some polygons too far back! ..."

// Smoke, see src/game_tire_marks.cpp.
constexpr int puffs = 0x00, origin = 0x04, next_puff = 0x14, puff_count = 0x18, smoke_bytes = 0x1C;
constexpr int puff_capacity = 0x04, puff_looks = 0x10; // of `puffs`
constexpr int look_bytes = 8, look_size = 0, look_age = 3, look_color = 4;
constexpr int smoke_node = 0x306, node_stamp = 0x8, node_lists = 0xC;

// A transformed vertex.
constexpr int vertex_bytes = 0x10, screen_x = 0x0, screen_y = 0x2, reciprocal_depth = 0x4, fogged_alpha = 0xD, depth = 0xE;
constexpr int nearest = 0x40; // of `depth`, 1/32 metre

// A puff's display lists by its age: 32 for smoke, then 32 for dirt.
constexpr gpr puff_lists = address(0x8007DF18);       // addresses of the three tables below
constexpr uint32_t mode_table = 0x800AB5E0, texture_table = 0x800AB6E0, color_table = 0x800AB7E0; // u32[64] each
constexpr uint32_t color_lists = 0x800AB8E0;          // [64], two commands each
constexpr uint32_t smoke_mode = 0x8007DE38, dirt_mode = 0x8007DE68;       // without dither; with noise
constexpr uint32_t smoke_texture = 0x8007DE98, dirt_texture = 0x8007DED8; // equal
constexpr uint32_t normal_dither = 0x8007DE20;        // for whatever is drawn next
constexpr gpr texture = address(0x800AB3E0);          // 32 by 32, 4-bit intensity
constexpr uint32_t texture_rom = 0x99A100;
constexpr int ages = 32;

// BOSS packets: a link, three display lists, then vertices.
constexpr uint32_t packet_link = 0x10000000, two_triangles = 4;
constexpr int square_bytes = 0x50, lists_bytes = 0x10;

uint32_t link(gpr packet) { return bits(packet) & 0xFFFFFF | packet_link; }

// How solid a puff is: it fades in over 4 samples, then out.
int opacity(int age) {
    if (age == ages - 1) return 8;
    if (age < 4) return age << 6;
    const int faded = age - 3, alpha = 64 / faded - faded * 2 + 71;
    return alpha < 256 ? alpha : 255;
}
}

// smoke_draw_car_queue(node's draw): the second pass over a car's puffs.
extern "C" void smoke_draw_car_queue(uint8_t* rdram, recomp_context* ctx) {
    const gpr draw = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(rsp_wait_job);
    frame.call(smoke_build_puff_squares, int32_t(MEM_W(0, draw)), int32_t(MEM_W(0, bucket_tails)),
        int32_t(MEM_W(0, bucket_count)) - 1, int32_t(MEM_W(4, draw)));
}

// smoke_build_puff_squares(stamp, bucket tails, last bucket, display lists): puts a
// square for each puff, 2 metres away or more, in the bucket of its depth. The
// last bucket is the nearest one. A stamp is a smoke object and the RSP's
// vertices for it. A puff counts as 13 metres further away than it is, so that
// a car hides its own smoke.
extern "C" void smoke_build_puff_squares(uint8_t* rdram, recomp_context* ctx) {
    const gpr stamp = ctx->r4, tails = ctx->r5, lists = ctx->r7;
    const int32_t last_bucket = ctx->r6;
    const Frame frame(rdram, ctx, 0x68);
    const gpr points = MEM_W(4, stamp), buffer = MEM_W(puffs, MEM_W(0, stamp));
    const gpr looks = MEM_W(puff_looks, buffer);
    const gpr points_end = ADD32(points, uint32_t(MEM_W(puff_capacity, buffer)) * vertex_bytes);
    const gpr modes = MEM_W(0, lists), textures = MEM_W(4, lists), colors = MEM_W(8, lists);

    const int32_t scale_y = TRUNC_W_S(float(MEM_H(2, MEM_W(0, viewport)) * MEM_HU(0, perspective_scale)) *
        load_float(rdram, MEM_W(0, camera), focal_length));
    const int32_t scale_x = MEM_W(shape, MEM_W(0, display)) & wide_pixels ? scale_y >> 1 : scale_y;

    gpr packet = MEM_W(0, packet_cursor);
    const auto append = [&](gpr tail, uint32_t flags) {
        MEM_W(0, MEM_W(0, tail)) = link(packet) + flags;
        MEM_W(0, tail) = packet;
        MEM_W(0, packet) = packet_link;
    };
    gpr look = looks;
    bool full = false; // then the port leaves out the other puffs
    for (gpr point = points; bits(point) < bits(points_end);
         point = ADD32(point, vertex_bytes), look = ADD32(look, look_bytes)) {
        const int32_t size = MEM_H(look_size, look);
        if (size == 0) continue;
        const int32_t away = MEM_H(depth, point);
        if (away < nearest) continue;
        const int32_t steps = (away * 3 >> 5) + 40;
        if (last_bucket < steps) continue;
        const gpr tail = ADD32(tails, uint32_t(last_bucket - steps) * 4);

        full = !wdc::polygon::packet_fits(rdram, packet, square_bytes + lists_bytes);
        if (full) break;
        packet = ADD32(packet, -square_bytes);
        append(tail, two_triangles);
        const int32_t radius = int32_t(uint32_t(MEM_W(reciprocal_depth, point)) * uint32_t(size)) >> 21;
        const auto reach = [&](int32_t scale) { return int32_t(uint32_t(radius) * uint32_t(scale)) >> 12; };
        const int32_t reach_x = reach(scale_x), reach_y = reach(scale_y);
        const int32_t left = MEM_H(screen_x, point) - reach_x, top = MEM_H(screen_y, point) - reach_y;
        constexpr int32_t texture_size = 32 << 5;
        for (int corner = 0; corner < 4; ++corner) {
            const bool right = corner & 1, bottom = corner & 2;
            const gpr vertex = ADD32(packet, (corner + 1) * vertex_bytes);
            MEM_H(0x0, vertex) = right ? left + reach_x * 2 : left;
            MEM_H(0x2, vertex) = bottom ? top + reach_y * 2 : top;
            MEM_W(0x4, vertex) = MEM_W(look_color, look);
            MEM_B(0x7, vertex) = MEM_BU(fogged_alpha, point);
            MEM_H(0x8, vertex) = right ? texture_size : 0;
            MEM_H(0xA, vertex) = bottom ? 0 : texture_size;
            MEM_W(0xC, vertex) = 0xF000;
        }
        const int age = MEM_BU(look_age, look) * 4;
        MEM_W(0x4, packet) = MEM_W(age, modes);
        MEM_W(0x8, packet) = MEM_W(age, textures);
        MEM_W(0xC, packet) = MEM_W(age, colors);

        packet = ADD32(packet, -lists_bytes);
        append(tail, 0);
        MEM_W(0x4, packet) = normal_dither;
        MEM_W(0x8, packet) = 0;
        MEM_W(0xC, packet) = 0;
    }
    const uint32_t cursor = bits(packet) & ~0xFu;
    MEM_W(0, packet_cursor) = cursor;
    if (full || uint32_t(MEM_W(0, command_cursor)) >= cursor) frame.call(sdk_rmonPrintf_empty, arena_full);
}

// smoke_queue_car(smoke): the first pass over a car's puffs, if it has any and
// they are within 128 metres of the camera, or further with a longer draw distance.
extern "C" void smoke_queue_car(uint8_t* rdram, recomp_context* ctx) {
    const gpr smoke = ctx->r4;
    const Frame frame(rdram, ctx, 0x78);
    if (MEM_W(puff_count, smoke) == 0) return;
    // An N64 matrix: s16[4][4] whole parts, then u16[4][4] fractions.
    const gpr placed = frame.local(0x38);
    constexpr int whole_translation = 0x18, fractions = 0x20;
    frame.call(rsp_matrix_move, placed, int32_t(MEM_W(0, section_scale)), ADD32(smoke, origin));
    int32_t squared = 0;
    for (int axis = 0; axis < 3; ++axis) {
        const int32_t distance = MEM_H(whole_translation + axis * 2, placed);
        squared = int32_t(uint32_t(squared) + uint32_t(distance * distance));
    }
    if (wdc::visibility::effect_too_far(squared)) return;
    // The track's scale is for 1/32 metre. Puffs are placed to 1/128.
    for (int axis = 0; axis < 3; ++axis) {
        const int scale = fractions + axis * 10;
        MEM_H(scale, placed) = MEM_HU(scale, placed) >> 2;
    }

    const auto smoke_memory = [&] {
        using namespace wdc::scene;
        return node_bytes + reference_bytes + matrix_bytes + 3 * command_bytes + job_bytes + model_bytes(rdram, smoke);
    };
    if (!wdc::scene::fits(rdram, frame, smoke_memory)) return;
    const gpr node = frame.call(scene_memory_node, smoke_node);
    frame.call(scene_append_draw, int32_t(MEM_W(0, active_scene)), node);
    const gpr matrix = frame.call(scene_memory_matrix);
    frame.call(memory_copy, matrix, placed, 0x40);
    wdc::scene::command(rdram, 0x0403F870, uint32_t(MEM_W(0, view_matrix)) & 0xFFFFFF);
    wdc::scene::command(rdram, 0x0403F830, bits(matrix) & 0xFFFFFF);
    wdc::scene::command(rdram, 0x0A000830, 0x087008B0);
    const gpr stamp = frame.call(scene_memory_stamp_reference, smoke);
    MEM_W(node_stamp, node) = stamp;
    MEM_W(node_lists, node) = puff_lists;
    frame.call(model_transform_rigid_points, stamp);
    frame.call(rsp_end_job_with_signal);
}

// smoke_setup_car(smoke, position): when a race loads, empties a car's smoke
// and builds the display lists that all smoke shares. The origin should be 16.16
// like tire_smoke_move's, but the position is not scaled, so it is near 0. The
// first sample corrects it, while there are no puffs yet.
extern "C" void smoke_setup_car(uint8_t* rdram, recomp_context* ctx) {
    const gpr smoke = ctx->r4, position = ctx->r5;
    wdc_require_guest_range(smoke, smoke_bytes, 4);
    wdc_require_guest_range(position, 12, 4);
    const Frame frame(rdram, ctx, 0x40);
    for (int axis = 0; axis < 3; ++axis)
        MEM_W(origin + axis * 4, smoke) = TRUNC_W_S(load_float(rdram, position, axis * 4)) & ~0x1FF;
    MEM_W(next_puff, smoke) = 0;
    MEM_W(puff_count, smoke) = 0;
    const gpr buffer = MEM_W(puffs, smoke), looks = MEM_W(puff_looks, buffer);
    const int32_t capacity = MEM_W(puff_capacity, buffer);
    for (int32_t i = 0; i < capacity; ++i) MEM_H(look_size, ADD32(looks, i * look_bytes)) = 0;

    // The colour lists set the RDP's primitive colour.
    constexpr uint32_t set_color = 0xFA001700, end_list = 0xDF000000;
    struct Kind { uint32_t mode, texture, color; };
    constexpr Kind kinds[] = {{smoke_mode, smoke_texture, 0xFFFFFF00}, {dirt_mode, dirt_texture, 0xFFC08000}};
    for (int age = 0; age < ages; ++age) {
        for (int kind = 0; kind < 2; ++kind) {
            const uint32_t index = kind * ages + age;
            const gpr list = address(color_lists + index * 0x10);
            MEM_W(0, address(mode_table + index * 4)) = kinds[kind].mode;
            MEM_W(0, address(texture_table + index * 4)) = kinds[kind].texture;
            MEM_W(0, address(color_table + index * 4)) = list;
            MEM_W(0x0, list) = set_color;
            MEM_W(0x4, list) = kinds[kind].color | uint32_t(opacity(age) & 0xFF);
            MEM_W(0x8, list) = end_list;
            MEM_W(0xC, list) = 0;
        }
    }
    frame.call(cartridge_unpack_file, texture, texture_rom, 0);
}
