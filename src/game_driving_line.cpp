#include "guest_call.h"
#include "guest_memory.h"

#include <initializer_list>

extern "C" {
void rotation_facing_direction(uint8_t*, recomp_context*); // out matrix, up, direction: rotation that faces it
void driving_line_nearest_on_segment(uint8_t*, recomp_context*); // point, line, segment, out distance, along, unbounded along, nearest
void driving_line_search(uint8_t*, recomp_context*); // point, line, segment, out line, segment, along, nearest: search
void cubic_curve_point(uint8_t*, recomp_context*); // curve, out, 0 to 1: point on it
void cubic_curve_direction(uint8_t*, recomp_context*); // curve, out, 0 to 1: its direction, not to scale
void driving_line_place_at(uint8_t*, recomp_context*); // out place, line, segment, 0 to 1
void driving_line_measure_piece(uint8_t*, recomp_context*); // line: measure its segments
void vec3_copy(uint8_t*, recomp_context*); // out, source: copy a vector
void vec3_add_scaled_in_place(uint8_t*, recomp_context*); // a, b, factor: a += b * factor
void vec3_add_scaled(uint8_t*, recomp_context*); // out, a, b, factor: a + b * factor
void vec3_dot(uint8_t*, recomp_context*); // vector, vector: dot product in f0
void vec3_subtract(uint8_t*, recomp_context*); // out, a, b: a - b
void vec3_divide(uint8_t*, recomp_context*); // out, vector, divisor
void vec3_scale_in_place(uint8_t*, recomp_context*); // vector, factor: scale in place
void vec3_scale(uint8_t*, recomp_context*); // out, vector, factor
void vec3_cross(uint8_t*, recomp_context*); // out, a, b: cross product
void vec3_midpoint(uint8_t*, recomp_context*); // out, a, b: the middle
void vec3_distance_squared(uint8_t*, recomp_context*); // a, b: distance squared in f0
void vec3_normalize_in_place(uint8_t*, recomp_context*); // vector: normalize
void vec2_add_in_place(uint8_t*, recomp_context*); // a, b: a += b, x and y
void vec2_subtract(uint8_t*, recomp_context*); // out, a, b: a - b, x and y
void vec2_dot(uint8_t*, recomp_context*); // a, b: dot product of x and y in f0
void vec2_direction_between(uint8_t*, recomp_context*); // out, from, to: direction, x and y
void vec2_normalize_in_place(uint8_t*, recomp_context*); // vector: normalize x and y
void relocate_pointer_unless_null(uint8_t*, recomp_context*); // pointer, base: relocate unless it is 0
void relocate_pointer(uint8_t*, recomp_context*); // pointer, base: relocate
void wdc_distance3(uint8_t*, recomp_context*); // a, b: distance in f0
void wdc_length3(uint8_t*, recomp_context*);   // vector: length in f0
}

// The driving line runs round the course and tells where a car is on it. It is
// a ring of pieces that come with the track:
//   +0x00 u32 next, +0x04 u32 previous piece
//   +0x08 s32 segments
//   +0x0C float32 length, +0x10 float32 distance from the start of the ring
//   +0x1C s32 count and +0x20 u32 list: u16 track sections, see
//         src/game_track_list.cpp
//   +0x24 u32 wall lists, see src/game_wall_window.cpp
//   +0x28 a node for each segment's start and one for the last one's end
// A node is 0x18 bytes: float32[3] position, +0x0C float32 length of the
// segment that starts here, +0x10 float32 distance from the start of the piece.
// Everything is in metres. Game thread; pieces belong to the loaded track.
namespace {
using wdc::guest::address, wdc::guest::load_float, wdc::guest::store_float;
using wdc::guest::Frame;

constexpr int next = 0x00, previous = 0x04, segment_count = 0x08, piece_length = 0x0C;
constexpr int section_count = 0x1C, section_list = 0x20, wall_lists = 0x24;
constexpr int nodes = 0x28, node_bytes = 0x18, node_length = 0x0C, node_start = 0x10;

// A place: a matrix that faces along the curve, and where that is.
constexpr int place_position = 0x30, place_line = 0x40, place_segment = 0x44, place_part = 0x48, place_bytes = 0x4C;

constexpr gpr track = address(0x800821B0);    // track data pointer first
constexpr int line_table = 0x4C;              // u32, pieces by number
constexpr gpr world_up = address(0x8007E6E0); // float32[3]

// The pieces and segments a search has looked at, u32 and s32.
constexpr uint32_t searched_lines = 0x800B12C0, searched_segments = 0x800B16C0;
constexpr int search_limit = 256;

// The part of a piece before its nodes, checked.
gpr checked(gpr line) {
    wdc_require_guest_range(line, nodes, 4);
    return line;
}
gpr node(gpr line, int32_t index) { return ADD32(line, uint32_t(nodes) + uint32_t(index) * node_bytes); }
gpr checked_node(gpr line, int32_t index) {
    const gpr at = node(line, index);
    wdc_require_guest_range(at, node_bytes, 4);
    return at;
}
// Start of the segment before the piece's first.
gpr last_node_before(uint8_t* rdram, gpr line) {
    const gpr before = checked(MEM_W(previous, line));
    return node(before, int32_t(MEM_W(segment_count, before)) - 1);
}

// Stack offsets shared by the two functions that place something on a curve.
struct CurveLocals { int points, after, middle, direction; };

// Finds a place on the curve whose start, end and slopes are ready on the stack.
void set_place(uint8_t* rdram, const Frame& frame, const CurveLocals& locals, gpr place, gpr line, int32_t segment, float part) {
    const gpr curve = frame.local(locals.points), middle = frame.local(locals.middle), direction = frame.local(locals.direction);
    frame.call(cubic_curve_point, curve, middle, part);
    frame.call(cubic_curve_direction, curve, direction, part);
    frame.call(vec3_normalize_in_place, direction);
    frame.call(rotation_facing_direction, place, world_up, direction);
    frame.call(vec3_copy, ADD32(place, place_position), middle);
    MEM_W(place_line, place) = line;
    MEM_W(place_segment, place) = segment;
    store_float(rdram, place, place_part, part);
}
}

// driving_line_nearest_on_segment(point, line, segment, out distance, out along, out unbounded
// along, out nearest): how far a point is from one segment, and the nearest
// point on it. Seen from above, a segment owns what lies between the lines that
// halve the angles with its neighbours, and "unbounded along" is where the
// point is between those, times the segment's length: below 0 it belongs to an
// earlier segment, above the length to a later one. `along` is the same kept
// within the segment. Always returns 1.
extern "C" void driving_line_nearest_on_segment(uint8_t* rdram, recomp_context* ctx) {
    const gpr point = ctx->r4, line = checked(ctx->r5), out_distance = ctx->r7;
    const int32_t segment = ctx->r6;
    const gpr out_along = MEM_W(0x10, ctx->r29), out_unbounded = MEM_W(0x14, ctx->r29), out_nearest = MEM_W(0x18, ctx->r29);
    for (gpr out : {out_distance, out_along, out_unbounded}) wdc_require_guest_range(out, 4, 4);
    const gpr start = checked_node(line, segment), end = ADD32(start, node_bytes);
    const Frame frame(rdram, ctx, 0xA0);
    const gpr from_start = frame.local(0x80), whole = frame.local(0x8C), from_end = frame.local(0x74);
    const gpr start_split = frame.local(0x5C), end_split = frame.local(0x44); // the halving lines
    const gpr direction = frame.local(0x50), square = frame.local(0x30);
    const auto at_node = [&](gpr nearest, float distance, float along) {
        store_float(rdram, out_distance, 0, distance);
        store_float(rdram, out_along, 0, along);
        frame.call(vec3_copy, out_nearest, nearest);
        ctx->r2 = 1;
    };
    const auto at_start = [&](float distance) {
        store_float(rdram, out_distance, 0, distance);
        store_float(rdram, out_along, 0, 0.0f);
        store_float(rdram, out_unbounded, 0, 0.0f);
        frame.call(vec3_copy, out_nearest, start);
        ctx->r2 = 1;
    };

    frame.call(vec3_subtract, from_start, point, start);
    if (load_float(rdram, from_start) == 0.0f && load_float(rdram, from_start, 4) == 0.0f && load_float(rdram, from_start, 8) == 0.0f) {
        at_start(0.0f);
        return;
    }
    frame.call(vec3_subtract, whole, end, start);
    const float length = load_float(rdram, start, node_length);
    if (length == 0.0f) {
        at_start(frame.call_float(wdc_length3, from_start));
        return;
    }

    const gpr before = segment != 0 ? ADD32(start, -node_bytes) : last_node_before(rdram, line);
    frame.call(vec2_direction_between, start_split, before, ADD32(before, node_bytes));
    frame.call(vec3_divide, direction, whole, length);
    const gpr after = segment < int32_t(MEM_W(segment_count, line)) - 1 ? end : node(MEM_W(next, line), 0);
    frame.call(vec2_direction_between, end_split, after, ADD32(after, node_bytes));
    for (gpr split : {end_split, start_split}) {
        frame.call(vec2_add_in_place, split, direction);
        frame.call(vec2_normalize_in_place, split);
    }
    frame.call(vec2_subtract, from_end, point, end);
    const float start_slant = frame.call_float(vec2_dot, direction, start_split);
    const float past_end = frame.call_float(vec2_dot, from_end, end_split);
    const float end_slant = frame.call_float(vec2_dot, direction, end_split);
    const float past_start = frame.call_float(vec2_dot, from_start, start_split);
    const float along = length / (1.0f - past_end * start_slant / (past_start * end_slant));
    store_float(rdram, out_unbounded, 0, along);

    if (along < 0.0f) {
        at_node(start, frame.call_float(wdc_length3, from_start), 0.0f);
    } else if (length < along) {
        at_node(end, frame.call_float(wdc_distance3, point, end), length);
    } else {
        frame.call(vec3_cross, square, whole, from_start);
        frame.call(vec3_cross, square, square, whole);
        frame.call(vec3_normalize_in_place, square);
        store_float(rdram, out_distance, 0, frame.call_float(vec3_dot, square, from_start));
        store_float(rdram, out_along, 0, along);
        frame.call(vec3_add_scaled, out_nearest, start, direction, along);
        ctx->r2 = 1;
    }
}

// driving_line_search(point, line, segment, out line, out segment, out along, out
// nearest): the segment nearest to a point, searched from a given one. It goes
// on in the direction the point lies until it reaches the segment that owns the
// point. When that direction turns round on the way, the search starts again
// the other way, once. It also ends after a whole lap or 256 segments.
extern "C" void driving_line_search(uint8_t* rdram, recomp_context* ctx) {
    enum Direction { Undecided = 0, Ahead = 1, Back = 2 };
    const gpr point = ctx->r4, out_line = ctx->r7;
    const gpr out_segment = MEM_W(0x10, ctx->r29), out_along = MEM_W(0x14, ctx->r29), out_nearest = MEM_W(0x18, ctx->r29);
    for (gpr out : {out_line, out_segment, out_along}) wdc_require_guest_range(out, 4, 4);
    const gpr first_line = ctx->r5;
    const int32_t first_segment = ctx->r6;
    const Frame frame(rdram, ctx, 0xB0);
    const gpr distance = frame.local(0x88), along = frame.local(0x90), unbounded = frame.local(0x8C);
    const gpr nearest = frame.local(0x7C), best_nearest = frame.local(0x70);

    const auto line_at = [&](int i) { return address(searched_lines + uint32_t(i) * 4); };
    const auto segment_at = [&](int i) { return address(searched_segments + uint32_t(i) * 4); };
    MEM_W(0, line_at(0)) = first_line;
    MEM_W(0, segment_at(0)) = first_segment;

    gpr best_line = 0;
    int32_t best_segment = 0;
    float best_distance = 0.0f, best_along = 0.0f;
    int searched = 0, tried = 0;
    Direction direction = Undecided;
    for (;;) {
        const gpr line = checked(MEM_W(0, line_at(searched)));
        const int32_t segment = MEM_W(0, segment_at(searched));
        frame.call(driving_line_nearest_on_segment, point, line, segment, distance, along, unbounded, nearest);
        if (best_line == 0 || load_float(rdram, distance) < best_distance) {
            best_distance = load_float(rdram, distance);
            best_along = load_float(rdram, along);
            best_line = line;
            best_segment = segment;
            frame.call(vec3_copy, best_nearest, nearest);
        }

        Direction wanted = Undecided;
        if (load_float(rdram, unbounded) < 0.0f) wanted = Back;
        else if (load_float(rdram, checked_node(line, segment), node_length) < load_float(rdram, unbounded)) wanted = Ahead;
        if (wanted == Undecided) break;
        if (direction != Undecided && direction != wanted) searched = 0;
        if (searched == 0) {
            direction = wanted;
            if (tried & wanted) break;
            tried |= wanted;
        }

        // The neighbour of the segment the search is at, or was sent back to.
        gpr next_line = MEM_W(0, line_at(searched));
        int32_t next_segment = MEM_W(0, segment_at(searched));
        if (++searched == search_limit) break;
        if (wanted == Back) {
            if (next_segment == 0) {
                next_line = checked(MEM_W(previous, next_line));
                next_segment = MEM_W(segment_count, next_line);
            }
            --next_segment;
        } else if (++next_segment == int32_t(MEM_W(segment_count, next_line))) {
            next_line = MEM_W(next, next_line);
            next_segment = 0;
        }
        MEM_W(0, line_at(searched)) = next_line;
        MEM_W(0, segment_at(searched)) = next_segment;
        if (int32_t(next_line) == int32_t(MEM_W(0, line_at(0))) && next_segment == int32_t(MEM_W(0, segment_at(0)))) break;
    }
    MEM_W(0, out_line) = best_line;
    MEM_W(0, out_segment) = best_segment;
    store_float(rdram, out_along, 0, best_along);
    frame.call(vec3_copy, out_nearest, best_nearest);
}

// driving_line_nearest_place(ground probe, out line, out along, out segment, out nearest):
// the place on the driving line nearest to a car. The search starts where the
// first vertex of the track triangle under the car says: u16 piece and segment
// at +0x10, or 0xFFFF and an index into the section's own list of such pairs.
// Off the track, or when nothing is found, it returns 0 and the outputs stay as
// they are; otherwise 1.
extern "C" void driving_line_nearest_place(uint8_t* rdram, recomp_context* ctx) {
    constexpr int probe_section = 0x04, probe_point = 0x78;
    constexpr int section_vertices = 0x08, section_places = 0x18;
    constexpr int vertex_bytes = 0x14, vertex_line = 0x10, vertex_segment = 0x12;
    constexpr int in_list = 0xFFFF;
    const gpr probe = ctx->r4, out_line = ctx->r5, out_along = ctx->r6, out_segment = ctx->r7;
    const gpr out_nearest = MEM_W(0x10, ctx->r29);
    wdc_require_guest_range(probe, 8, 4);
    const Frame frame(rdram, ctx, 0x60);
    ctx->r2 = 0;
    const gpr polygon = MEM_W(0, probe);
    if (polygon == 0) return;
    wdc_require_guest_range(polygon, 2, 2);
    const gpr section = MEM_W(probe_section, probe);
    wdc_require_guest_range(section, section_places + 4, 4);
    const gpr vertex = ADD32(MEM_W(section_vertices, section), MEM_HU(0, polygon) * vertex_bytes);
    wdc_require_guest_range(vertex, vertex_bytes, 2);
    int number = MEM_HU(vertex_line, vertex), start = MEM_HU(vertex_segment, vertex);
    if (number == in_list) {
        const gpr place = ADD32(MEM_W(section_places, section), start * 4);
        wdc_require_guest_range(place, 4, 2);
        number = MEM_HU(0, place);
        start = MEM_HU(2, place);
    }
    const gpr line = frame.local(0x34), segment = frame.local(0x48), along = frame.local(0x30), nearest = frame.local(0x38);
    MEM_W(0, segment) = start;
    const gpr pieces = MEM_W(line_table, MEM_W(0, track));
    frame.call(driving_line_search, ADD32(probe, probe_point), int32_t(MEM_W(number * 4, pieces)), start, line, segment, along, nearest);
    ctx->r2 = MEM_W(0, line) != 0;
    if (MEM_W(0, line) == 0) return;
    MEM_W(0, out_line) = MEM_W(0, line);
    MEM_W(0, out_segment) = MEM_W(0, segment);
    store_float(rdram, out_along, 0, load_float(rdram, along));
    frame.call(vec3_copy, out_nearest, nearest);
    ctx->r2 = 1;
}

// cubic_curve_point(curve, out, float32 part): a point on a cubic Hermite curve.
// The curve is four float32[3]: start, end, and the slope at each.
extern "C" void cubic_curve_point(uint8_t* rdram, recomp_context* ctx) {
    const gpr curve = ctx->r4, out = ctx->r5;
    const float t = std::bit_cast<float>(uint32_t(ctx->r6)), square = t * t, cube = square * t;
    const Frame frame(rdram, ctx, 0x40);
    frame.call(vec3_scale, out, curve, 2.0f * cube - 3.0f * square + 1.0f);
    frame.call(vec3_add_scaled_in_place, out, ADD32(curve, 12), -2.0f * cube + 3.0f * square);
    frame.call(vec3_add_scaled_in_place, out, ADD32(curve, 24), cube - 2.0f * square + t);
    frame.call(vec3_add_scaled_in_place, out, ADD32(curve, 36), cube - square);
}

// cubic_curve_direction(curve, out, float32 part): which way the curve goes there,
// not to scale: from a point 0.05 before to one 0.05 after, less near the ends,
// and the slope itself at the ends.
extern "C" void cubic_curve_direction(uint8_t* rdram, recomp_context* ctx) {
    constexpr float reach = 0.05f, last_reach = 0.95f, at_start = 0.001f, at_end = 0.999f;
    const gpr curve = ctx->r4, out = ctx->r5;
    const float part = std::bit_cast<float>(uint32_t(ctx->r6));
    const Frame frame(rdram, ctx, 0x38);
    float before = part - reach, after = part + reach;
    if (part < reach) {
        if (!(at_start < part)) {
            frame.call(vec3_copy, out, ADD32(curve, 24));
            return;
        }
        before = 0.0f;
        after = 2.0f * part;
    } else if (last_reach < part) {
        if (!(part < at_end)) {
            frame.call(vec3_copy, out, ADD32(curve, 36));
            return;
        }
        before = 2.0f * part - 1.0f;
        after = 1.0f;
    }
    const gpr behind = frame.local(0x2C), ahead = frame.local(0x20);
    frame.call(cubic_curve_point, curve, behind, before);
    frame.call(cubic_curve_point, curve, ahead, after);
    frame.call(vec3_subtract, out, ahead, behind);
}

// path_place_at(out place, path, segment, float32 part, first, end): a place
// on a smooth curve through a path of points, 0 to 1 along one segment. A path
// is an s32 number of segments, then a point for each and one more: float32[3]
// position and float32 length of the segment. Only segments from `first` to
// before `end` (-1: all) shape the curve; the ends of a path that closes to
// 0.01 m join. Nothing calls it.
extern "C" void path_place_at(uint8_t* rdram, recomp_context* ctx) {
    constexpr int points = 0x04, point_bytes = 0x10, point_length = 0x0C;
    constexpr float same_point = 0.0001f; // squared
    const gpr place = ctx->r4, path = ctx->r5;
    const int32_t segment = ctx->r6, first = MEM_W(0x10, ctx->r29), limit = MEM_W(0x14, ctx->r29);
    const float part = std::bit_cast<float>(uint32_t(ctx->r7));
    wdc_require_guest_range(place, place_bytes, 4);
    wdc_require_guest_range(path, points, 4);
    const Frame frame(rdram, ctx, 0x98);
    const auto point = [&](int32_t index) { return ADD32(path, uint32_t(points) + uint32_t(index) * point_bytes); };
    const int32_t end_segment = limit == -1 ? int32_t(MEM_W(0, path)) : limit;
    const gpr start = point(segment), end = point(segment + 1);
    wdc_require_guest_range(start, point_bytes, 4);

    gpr after = segment + 1 < end_segment ? end : start;
    gpr before = first < segment ? point(segment - 1) : start;
    if (before == start && frame.call_float(vec3_distance_squared, point(MEM_W(0, path)), start) < same_point)
        before = point(int32_t(MEM_W(0, path)) - 1);
    if (after == start && frame.call_float(vec3_distance_squared, point(0), end) < same_point) after = point(0);

    const CurveLocals locals{.points = 0x5C, .after = 0x50, .middle = 0x44, .direction = 0x38};
    const gpr curve = frame.local(locals.points), start_slope = ADD32(curve, 24), end_slope = ADD32(curve, 36);
    const gpr after_slope = frame.local(locals.after);
    frame.call(vec3_subtract, start_slope, ADD32(before, point_bytes), before);
    frame.call(vec3_subtract, end_slope, end, start);
    frame.call(vec3_subtract, after_slope, ADD32(after, point_bytes), after);
    for (gpr slope : {start_slope, end_slope, after_slope}) frame.call(vec3_normalize_in_place, slope);
    if (before != start) frame.call(vec3_midpoint, start_slope, start_slope, end_slope);
    if (after != start) frame.call(vec3_midpoint, end_slope, end_slope, after_slope);
    for (gpr slope : {start_slope, end_slope}) {
        // Makes the slope as long as the segment. The ROM measures it twice.
        const float length = frame.call_float(wdc_length3, slope);
        const float again = frame.call_float(wdc_length3, slope);
        frame.call(vec3_scale_in_place, slope, load_float(rdram, start, point_length) / (again * length));
    }
    frame.call(vec3_copy, curve, start);
    frame.call(vec3_copy, ADD32(curve, 12), end);
    set_place(rdram, frame, locals, place, path, segment, part);
}

// driving_line_place_at(out place, line, segment, float32 part): a place on a smooth
// curve along the driving line, 0 to 1 along one segment.
extern "C" void driving_line_place_at(uint8_t* rdram, recomp_context* ctx) {
    const gpr place = ctx->r4, line = checked(ctx->r5);
    const int32_t segment = ctx->r6;
    const float part = std::bit_cast<float>(uint32_t(ctx->r7));
    wdc_require_guest_range(place, place_bytes, 4);
    const Frame frame(rdram, ctx, 0x90);
    const gpr start = checked_node(line, segment), end = ADD32(start, node_bytes);
    const gpr after = segment + 1 < int32_t(MEM_W(segment_count, line)) ? end : node(MEM_W(next, line), 0);
    const gpr before = segment > 0 ? ADD32(start, -node_bytes) : last_node_before(rdram, line);

    const CurveLocals locals{.points = 0x54, .after = 0x48, .middle = 0x3C, .direction = 0x30};
    const gpr curve = frame.local(locals.points), start_slope = ADD32(curve, 24), end_slope = ADD32(curve, 36);
    const gpr after_slope = frame.local(locals.after);
    frame.call(vec3_subtract, start_slope, ADD32(before, node_bytes), before);
    frame.call(vec3_subtract, end_slope, end, start);
    frame.call(vec3_subtract, after_slope, ADD32(after, node_bytes), after);
    if (before != start) frame.call(vec3_midpoint, start_slope, start_slope, end_slope);
    if (after != start) frame.call(vec3_midpoint, end_slope, end_slope, after_slope);
    for (gpr slope : {start_slope, end_slope}) frame.call(vec3_normalize_in_place, slope);
    for (gpr slope : {start_slope, end_slope}) frame.call(vec3_scale_in_place, slope, int32_t(MEM_W(node_length, start)));
    frame.call(vec3_copy, curve, start);
    frame.call(vec3_copy, ADD32(curve, 12), end);
    set_place(rdram, frame, locals, place, line, segment, part);
}

// driving_line_move_along(place, float32 metres): moves a place along the driving
// line, back for a negative distance.
extern "C" void driving_line_move_along(uint8_t* rdram, recomp_context* ctx) {
    const gpr place = ctx->r4;
    wdc_require_guest_range(place, place_bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    gpr line = checked(MEM_W(place_line, place));
    int32_t segment = MEM_W(place_segment, place);
    const auto length_of = [&](int32_t index) { return load_float(rdram, checked_node(line, index), node_length); };
    float length = length_of(segment);
    float along = std::bit_cast<float>(uint32_t(ctx->r5)) + length * load_float(rdram, place, place_part);
    while (along < 0.0f) {
        if (segment == 0) {
            line = checked(MEM_W(previous, line));
            segment = MEM_W(segment_count, line);
        }
        length = length_of(--segment);
        along += length;
    }
    while (length < along) {
        along -= length;
        if (++segment == int32_t(MEM_W(segment_count, line))) {
            line = checked(MEM_W(next, line));
            segment = 0;
        }
        length = length_of(segment);
    }
    frame.call(driving_line_place_at, place, line, segment, along / length);
}

// driving_line_measure_piece(line): measures a piece: each segment's length and start,
// then the whole. The last node starts nothing and gets length 0.
extern "C" void driving_line_measure_piece(uint8_t* rdram, recomp_context* ctx) {
    const gpr line = checked(ctx->r4);
    const Frame frame(rdram, ctx, 0x38);
    float start = 0.0f;
    for (int32_t i = 0; i < int32_t(MEM_W(segment_count, line)); ++i) {
        const gpr at = checked_node(line, i);
        const float length = frame.call_float(wdc_distance3, at, ADD32(at, node_bytes));
        store_float(rdram, at, node_length, length);
        store_float(rdram, at, node_start, start);
        start += length;
    }
    const gpr last = checked_node(line, MEM_W(segment_count, line));
    store_float(rdram, last, node_length, 0.0f);
    store_float(rdram, last, node_start, start);
    store_float(rdram, line, piece_length, start);
}

// driving_line_link(line, base): makes a freshly loaded piece usable: turns its
// offsets into pointers and measures it.
extern "C" void driving_line_link(uint8_t* rdram, recomp_context* ctx) {
    const gpr line = checked(ctx->r4), base = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    for (int pointer : {next, previous, wall_lists}) frame.call(relocate_pointer_unless_null, ADD32(line, pointer), base);
    if (MEM_W(section_count, line) != 0) frame.call(relocate_pointer, ADD32(line, section_list), base);
    frame.call(driving_line_measure_piece, line);
}

// track_ring_link(object, base): turns the two links that begin any other
// loaded ring of track objects into pointers.
extern "C" void track_ring_link(uint8_t* rdram, recomp_context* ctx) {
    const gpr object = ctx->r4, base = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(relocate_pointer_unless_null, ADD32(object, next), base);
    frame.call(relocate_pointer_unless_null, ADD32(object, previous), base);
}
