#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_memory.h"

extern "C" {
void sdk_sqrtf(uint8_t*, recomp_context*); // f12: square root, f0
void vec3_scale_in_place(uint8_t*, recomp_context*); // vector, factor: multiply
void vec3_direction_between(uint8_t*, recomp_context*); // out, from, to: unit direction
void tire_mark_recycle_distant_strip(uint8_t*, recomp_context*); // marks, point, strip: end it or keep it
void tire_mark_add_piece(uint8_t*, recomp_context*); // marks, edges, strip, strength, old strength, surface: add a piece
void tire_mark_lengthen_piece(uint8_t*, recomp_context*); // the same, lengthening the newest piece
void tire_mark_take_oldest_strip(uint8_t*, recomp_context*); // marks: takes the oldest strip
void tire_mark_free_strip(uint8_t*, recomp_context*); // marks, strip: gives it back
void tire_mark_setup_strip(uint8_t*, recomp_context*); // strip: set up
}

// The strips that hold the tire marks of src/game_tire_marks.cpp. A strip is a
// small model of up to 24 four-sided pieces. 48 strips take turns: a wheel holds
// one while it slides, and a strip that it gave back stays on the road until it
// is the oldest one and a wheel needs it. Game thread.
namespace {
using namespace wdc::guest;
using layout::Vec3;

constexpr uint32_t track_record_bytes = 0x44;
constexpr int mark_colors = 0x24;                  // u32 RGBA per surface, in a track record

// The marks: colours for every surface and strength, the strips, and a queue of
// the strips that no wheel holds.
constexpr int colors = 0x0, surfaces = 8, strengths = 16; // u32 RGBA
constexpr int strips = 0x200, strip_count = 48;
constexpr int queue = 0xDE80, queue_first = 0xDF40, queue_length = 0xDF44; // u32[48], s32, s32
constexpr int marks_bytes = 0xDF48;

// A strip: its place, one submodel and that submodel's data.
constexpr int submodel = 0x0;                      // u32
constexpr int origin = 0x4;                        // s32[3], 16.16 metres
constexpr int vertices = 0x10, vertex_count = 0x14, pieces = 0x18, piece_count = 0x1C, texture_points = 0x20,
    texture_point_count = 0x24, color_table = 0x28, colors_per_surface = 0x2C;
constexpr int own_pieces = 0x38, own_texture_point = 0x338, own_vertices = 0x340;
constexpr int age = 0x490;                         // 0 while a wheel holds it, then 1 and up
constexpr int strip_bytes = 0x498;
constexpr int most_pieces = 24, most_vertices = 56, vertex_bytes = 6, piece_bytes = 0x20;

// A vertex.
constexpr int vertex_x = 0, vertex_y = 2, vertex_z = 4;

// A piece.
enum Corner { old_left, old_right, new_right, new_left };
constexpr int sort_bias = 0x0;                     // s16, thirds of a metre
constexpr int material = 0x4;                      // u8
constexpr int corners = 0x8, corner_texture = 0x10, corner_colors = 0x18; // s16[4] each
constexpr int marks_bias = -0x2C;                  // draws them before whatever stands on the road

// Vertices are s16, 1/32 metre from the origin, and stay within 63 metres.
constexpr float units_per_metre = 32.0f;
constexpr int farthest = 63 * 32;
constexpr float origin_lead = 2097152.0f;          // 32 metres in 16.16
constexpr float longest_piece = 2.5f;              // metres

int32_t to_units(const uint8_t* rdram, gpr point, int axis) {
    return TRUNC_W_S(load_float(rdram, point, axis * 4) * units_per_metre);
}
bool within(int32_t distance) { return distance > -farthest && distance < farthest; }
// The strip's origin in vertex units.
int32_t origin_units(uint8_t* rdram, gpr strip, int axis) { return int32_t(MEM_W(origin + axis * 4, strip)) >> 11; }
gpr piece(gpr strip, int32_t index) { return ADD32(strip, own_pieces + int32_t(uint32_t(index) * piece_bytes)); }
int color_index(int32_t surface, int32_t strength) { return surface * strengths | strength >> 4; }
}

// tire_mark_recycle_distant_strip(marks, point, strip): gives the strip back when the point,
// float32[3], is too far from its origin. Returns the strip that is left, or 0.
extern "C" void tire_mark_recycle_distant_strip(uint8_t* rdram, recomp_context* ctx) {
    const gpr marks = ctx->r4, point = ctx->r5, strip = ctx->r6;
    const Frame frame(rdram, ctx, 0x38);
    ctx->r2 = strip;
    if (strip == 0) return;
    wdc_require_guest_range(point, Vec3::bytes, 4);
    wdc_require_guest_range(strip, strip_bytes, 4);
    for (int axis = 0; axis < 3; ++axis) {
        if (within(int32_t(uint32_t(to_units(rdram, point, axis)) - uint32_t(origin_units(rdram, strip, axis))))) continue;
        frame.call(tire_mark_free_strip, marks, strip);
        ctx->r2 = 0;
        return;
    }
}

// tire_mark_add_piece(marks, edges, strip, strength, old strength, surface): adds
// a piece and returns its strip. `edges` is float32[4][3]: old right, old left,
// new right, new left. `strip` may be 0. A strip that is full or too far away is
// given back for a new one. Strengths are 0 to 255.
extern "C" void tire_mark_add_piece(uint8_t* rdram, recomp_context* ctx) {
    const gpr marks = ctx->r4, edges = ctx->r5;
    gpr strip = ctx->r6;
    const int32_t strength = ctx->r7, old_strength = argument(rdram, ctx, 5), surface = argument(rdram, ctx, 6);
    wdc_require_guest_range(edges, 4 * Vec3::bytes, 4);
    const Frame frame(rdram, ctx, 0xB0);

    int32_t points[4][3];
    for (int point = 0; point < 4; ++point)
        for (int axis = 0; axis < 3; ++axis) points[point][axis] = to_units(rdram, ADD32(edges, point * Vec3::bytes), axis);
    const auto move = [&](int32_t direction) {
        bool fits = true;
        for (auto& point : points) {
            for (int axis = 0; axis < 3; ++axis) {
                point[axis] = int32_t(uint32_t(point[axis]) + uint32_t(origin_units(rdram, strip, axis) * direction));
                fits = fits && within(point[axis]);
            }
        }
        return fits;
    };
    const auto store = [&](gpr to, int first) {
        for (int point = first; point < 4; ++point)
            for (int axis = 0; axis < 3; ++axis) MEM_H((point - first) * vertex_bytes + axis * 2, to) = points[point][axis];
    };

    if (strip == 0) strip = frame.call(tire_mark_take_oldest_strip, marks);
    int32_t used, first_corner;
    // Only the strip it came with can be too far: a new one starts right here.
    for (bool distance_matters = true;; distance_matters = false) {
        wdc_require_guest_range(strip, strip_bytes, 4);
        if (MEM_W(piece_count, strip) == 0) {
            // The origin leads the way, so that the strip can grow long.
            const gpr ahead = frame.local(0x64);
            frame.call(vec3_direction_between, ahead, edges, ADD32(edges, 2 * Vec3::bytes));
            frame.call(vec3_scale_in_place, ahead, origin_lead);
            for (int axis = 0; axis < 3; ++axis)
                MEM_W(origin + axis * 4, strip) =
                    (uint32_t(points[2][axis]) << 11) + uint32_t(TRUNC_W_S(load_float(rdram, ahead, axis * 4)));
        }
        const bool fits = move(-1);
        if ((fits || !distance_matters) && MEM_W(piece_count, strip) != most_pieces) {
            used = MEM_W(vertex_count, strip);
            const gpr next_vertex = ADD32(MEM_W(vertices, strip), uint32_t(used) * vertex_bytes);
            const gpr last_pair = ADD32(next_vertex, -2 * vertex_bytes);
            const bool joined = used != 0 && points[0][0] == MEM_H(vertex_x, last_pair) && points[0][1] == MEM_H(vertex_y, last_pair) &&
                points[0][2] == MEM_H(vertex_z, last_pair);
            if (used <= most_vertices - (joined ? 2 : 4)) {
                if (joined) {
                    store(ADD32(strip, own_vertices + uint32_t(used) * vertex_bytes), 2);
                    first_corner = used - 2;
                } else {
                    store(next_vertex, 0);
                    first_corner = used;
                }
                break;
            }
        }
        move(1);
        frame.call(tire_mark_free_strip, marks, strip);
        strip = frame.call(tire_mark_take_oldest_strip, marks);
    }

    const gpr added = piece(strip, MEM_W(piece_count, strip));
    MEM_H(corners + old_left * 2, added) = first_corner + 1;
    MEM_H(corners + old_right * 2, added) = first_corner;
    MEM_H(corners + new_right * 2, added) = first_corner + 2;
    MEM_H(corners + new_left * 2, added) = first_corner + 3;
    const int old_color = color_index(surface, old_strength), new_color = color_index(surface, strength);
    MEM_H(corner_colors + old_left * 2, added) = old_color;
    MEM_H(corner_colors + old_right * 2, added) = old_color;
    MEM_H(corner_colors + new_right * 2, added) = new_color;
    MEM_H(corner_colors + new_left * 2, added) = new_color;
    MEM_H(sort_bias, added) = marks_bias;
    MEM_W(vertex_count, strip) = first_corner + 4;
    MEM_W(piece_count, strip) = MEM_W(piece_count, strip) + 1;
    ctx->r2 = strip;
}

// tire_mark_lengthen_piece(marks, edges, strip, strength, old strength, surface): moves
// the end of the strip's newest piece to the new edges, or adds a piece when it
// would be longer than 2.5 metres or leave the strip's reach. Returns the strip.
extern "C" void tire_mark_lengthen_piece(uint8_t* rdram, recomp_context* ctx) {
    const gpr marks = ctx->r4, edges = ctx->r5, strip = ctx->r6;
    const int32_t strength = ctx->r7, old_strength = argument(rdram, ctx, 5), surface = argument(rdram, ctx, 6);
    wdc_require_guest_range(edges, 4 * Vec3::bytes, 4);
    wdc_require_guest_range(strip, strip_bytes, 4);
    const Frame frame(rdram, ctx, 0x88);
    const auto add = [&] {
        ctx->r2 = frame.call(tire_mark_add_piece, marks, edges, strip, strength, old_strength, surface);
    };

    constexpr int new_edges = 2 * Vec3::bytes;
    int32_t ends[2][3];
    for (int side = 0; side < 2; ++side) {
        for (int axis = 0; axis < 3; ++axis) {
            const int32_t place = to_units(rdram, ADD32(edges, new_edges + side * Vec3::bytes), axis);
            ends[side][axis] = int32_t(uint32_t(place) - uint32_t(origin_units(rdram, strip, axis)));
            if (!within(ends[side][axis])) return add();
        }
    }
    // The newest piece owns the last four vertices.
    const gpr start = ADD32(MEM_W(vertices, strip), (uint32_t(MEM_W(vertex_count, strip)) - 4) * vertex_bytes);
    const int32_t across = MEM_H(vertex_x, start) - int16_t(ends[0][0]), along = MEM_H(vertex_y, start) - int16_t(ends[0][1]);
    const uint32_t squared = uint32_t(across) * uint32_t(across) + uint32_t(along) * uint32_t(along);
    const float metres = frame.call_float(sdk_sqrtf, float(int32_t(squared))) * (1.0f / units_per_metre);
    if (metres > longest_piece) return add();

    for (int side = 0; side < 2; ++side)
        for (int axis = 0; axis < 3; ++axis) MEM_H((2 + side) * vertex_bytes + axis * 2, start) = ends[side][axis];
    const int color = color_index(surface, strength);
    const gpr newest = ADD32(MEM_W(pieces, strip), (uint32_t(MEM_W(piece_count, strip)) - 1) * piece_bytes);
    MEM_H(corner_colors + new_right * 2, newest) = color;
    MEM_H(corner_colors + new_left * 2, newest) = color;
    MEM_H(sort_bias, newest) = marks_bias - TRUNC_W_S(metres);
    ctx->r2 = strip;
}

// tire_mark_take_oldest_strip(marks): takes the strip that was given back first, empties
// it and returns it.
extern "C" void tire_mark_take_oldest_strip(uint8_t* rdram, recomp_context* ctx) {
    const gpr marks = ctx->r4;
    const int32_t first = MEM_W(queue_first, marks);
    const gpr strip = MEM_W(queue, ADD32(marks, uint32_t(first) * 4));
    MEM_W(queue_first, marks) = (first + 1) % strip_count;
    MEM_W(queue_length, marks) = MEM_W(queue_length, marks) - 1;
    MEM_W(piece_count, strip) = 0;
    MEM_W(vertex_count, strip) = 0;
    MEM_W(age, strip) = 0;
    ctx->r2 = strip;
}

// tire_mark_free_strip(marks, strip): gives a strip back. It starts to age.
extern "C" void tire_mark_free_strip(uint8_t* rdram, recomp_context* ctx) {
    const gpr marks = ctx->r4, strip = ctx->r5;
    const int32_t last = int32_t(MEM_W(queue_first, marks) + MEM_W(queue_length, marks)) % strip_count;
    MEM_W(queue, ADD32(marks, last * 4)) = strip;
    MEM_W(queue_length, marks) = MEM_W(queue_length, marks) + 1;
    MEM_W(age, strip) = 1;
}

// tire_mark_setup_strip(strip): an empty strip that uses its own arrays. Marks have
// no texture, so every corner shares one texture point.
extern "C" void tire_mark_setup_strip(uint8_t* rdram, recomp_context* ctx) {
    const gpr strip = ctx->r4;
    wdc_require_guest_range(strip, strip_bytes, 4);
    MEM_W(submodel, strip) = ADD32(strip, vertices);
    MEM_W(pieces, strip) = ADD32(strip, own_pieces);
    MEM_W(piece_count, strip) = 0;
    MEM_W(vertices, strip) = ADD32(strip, own_vertices);
    MEM_W(vertex_count, strip) = 0;
    MEM_W(color_table, strip) = int32_t(globals::skid_marks + colors);
    MEM_W(colors_per_surface, strip) = strengths;
    MEM_W(texture_points, strip) = ADD32(strip, own_texture_point);
    MEM_W(texture_point_count, strip) = 1;
    for (int i = 0; i < most_pieces; ++i) {
        const gpr empty = piece(strip, i);
        MEM_H(sort_bias, empty) = marks_bias;
        MEM_B(material, empty) = 0;
        for (int corner = 0; corner < 4; ++corner) {
            MEM_H(corner_texture + corner * 2, empty) = 0;
            MEM_H(corner_colors + corner * 2, empty) = 0;
        }
    }
    MEM_W(age, strip) = 0;
}

// tire_marks_setup(marks): when a track loads, empties every strip and mixes
// the colours: the track's own for each surface, with 16 steps of alpha from
// 0x20 to 0x9F.
extern "C" void tire_marks_setup(uint8_t* rdram, recomp_context* ctx) {
    const gpr marks = ctx->r4;
    wdc_require_guest_range(marks, marks_bytes, 4);
    const Frame frame(rdram, ctx, 0x30);
    for (int i = 0; i < strip_count; ++i) {
        const gpr strip = ADD32(marks, strips + i * strip_bytes);
        frame.call(tire_mark_setup_strip, strip);
        MEM_W(queue + i * 4, marks) = strip;
    }
    MEM_W(queue_first, marks) = 0;
    MEM_W(queue_length, marks) = strip_count;
    const gpr record = address(globals::track_records.address + uint32_t(globals::race_track_number(rdram)) * track_record_bytes);
    for (int surface = 0; surface < surfaces; ++surface) {
        const uint32_t color = MEM_W(mark_colors + surface * 4, record);
        for (int strength = 0; strength < strengths; ++strength)
            MEM_W(colors + (surface * strengths + strength) * 4, marks) = color | ((strength << 3 | strength >> 1) + 0x20);
    }
}

// tire_mark_end_or_keep(edges, strip): tire_mark_recycle_distant_strip on the game's marks, for the
// first edge.
extern "C" void tire_mark_end_or_keep(uint8_t* rdram, recomp_context* ctx) {
    const gpr edges = ctx->r4, strip = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = frame.call(tire_mark_recycle_distant_strip, globals::skid_marks, edges, strip);
}

// tire_marks_add(edges, strip, strength, old strength, surface): adds a piece
// to the game's marks. See tire_mark_add_piece.
extern "C" void tire_marks_add(uint8_t* rdram, recomp_context* ctx) {
    const gpr edges = ctx->r4, strip = ctx->r5, strength = ctx->r6, old_strength = ctx->r7;
    const int32_t surface = argument(rdram, ctx, 5);
    const Frame frame(rdram, ctx, 0x20);
    ctx->r2 = frame.call(tire_mark_add_piece, globals::skid_marks, edges, strip, strength, old_strength, surface);
}

// tire_marks_lengthen(edges, strip, strength, old strength, surface): the same,
// lengthening the newest piece if it can. See tire_mark_lengthen_piece.
extern "C" void tire_marks_lengthen(uint8_t* rdram, recomp_context* ctx) {
    const gpr edges = ctx->r4, strip = ctx->r5, strength = ctx->r6, old_strength = ctx->r7;
    const int32_t surface = argument(rdram, ctx, 5);
    const Frame frame(rdram, ctx, 0x20);
    ctx->r2 = frame.call(tire_mark_lengthen_piece, globals::skid_marks, edges, strip, strength, old_strength, surface);
}
