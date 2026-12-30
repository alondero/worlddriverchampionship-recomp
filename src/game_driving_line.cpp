#include "game_track.h"
#include "guest_globals.h"
#include "guest_layouts.h"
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
void wdc_distance3(uint8_t*, recomp_context*); // a, b: distance in f0
void wdc_length3(uint8_t*, recomp_context*);   // vector: length in f0
}

// The driving line runs round the course and tells where a car is on it. It is
// a ring of road pieces that come with the track, src/game_track.h. A piece has a
// node for each segment's start and one for the last one's end. A node starts with
// its float32[3] position.
// Everything is in metres. Game thread; pieces belong to the loaded track.
namespace {
using namespace wdc::track;
using wdc::guest::argument;
using layout::Vec3, layout::GroundProbe, layout::GroundTriangle;

constexpr int node_start = 0x10;              // float32, distance from the start of the piece

// A place: a matrix that faces along the curve, and where that is.
struct Place : layout::Matrix {
    static constexpr int line = 0x40, segment = 0x44; // u32, s32
    static constexpr int part = 0x48;         // float32, of the segment
    static constexpr int bytes = 0x4C;
};
// A cubic Hermite curve: float32[3] each.
struct Curve {
    static constexpr int start = 0x00, end = 0x0C, start_slope = 0x18, end_slope = 0x24;
};

// The most pieces and segments a search can look at.
constexpr int search_limit = 256;

void store(uint8_t* rdram, gpr out, float value) { AT_W(out) = wdc::guest::word(value); }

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
    frame.call(rotation_facing_direction, place, globals::world_up, direction);
    frame.call(vec3_copy, ADD32(place, Place::position), middle);
    MEM_W(Place::line, place) = line;
    MEM_W(Place::segment, place) = segment;
    store_float(rdram, place, Place::part, part);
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
    const gpr out_along = argument(rdram, ctx, 5), out_unbounded = argument(rdram, ctx, 6), out_nearest = argument(rdram, ctx, 7);
    for (gpr out : {out_distance, out_along, out_unbounded}) wdc_require_guest_range(out, 4, 4);
    const gpr start = checked_node(line, segment), end = ADD32(start, node_bytes);
    const Frame frame(rdram, ctx, 0xA0);
    const gpr from_start = frame.local(0x80), whole = frame.local(0x8C), from_end = frame.local(0x74);
    const gpr start_split = frame.local(0x5C), end_split = frame.local(0x44); // the halving lines
    const gpr direction = frame.local(0x50), square = frame.local(0x30);
    const auto at_node = [&](gpr nearest, float distance, float along) {
        store(rdram, out_distance, distance);
        store(rdram, out_along, along);
        frame.call(vec3_copy, out_nearest, nearest);
        ctx->r2 = 1;
    };
    const auto at_start = [&](float distance) {
        store(rdram, out_distance, distance);
        store(rdram, out_along, 0.0f);
        store(rdram, out_unbounded, 0.0f);
        frame.call(vec3_copy, out_nearest, start);
        ctx->r2 = 1;
    };

    frame.call(vec3_subtract, from_start, point, start);
    if (load_float(rdram, from_start, Vec3::x) == 0.0f && load_float(rdram, from_start, Vec3::y) == 0.0f && load_float(rdram, from_start, Vec3::z) == 0.0f) {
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
    store(rdram, out_unbounded, along);

    if (along < 0.0f) {
        at_node(start, frame.call_float(wdc_length3, from_start), 0.0f);
    } else if (length < along) {
        at_node(end, frame.call_float(wdc_distance3, point, end), length);
    } else {
        frame.call(vec3_cross, square, whole, from_start);
        frame.call(vec3_cross, square, square, whole);
        frame.call(vec3_normalize_in_place, square);
        store(rdram, out_distance, frame.call_float(vec3_dot, square, from_start));
        store(rdram, out_along, along);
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
    const gpr out_segment = argument(rdram, ctx, 5), out_along = argument(rdram, ctx, 6), out_nearest = argument(rdram, ctx, 7);
    for (gpr out : {out_line, out_segment, out_along}) wdc_require_guest_range(out, 4, 4);
    const gpr first_line = ctx->r5;
    const int32_t first_segment = ctx->r6;
    const Frame frame(rdram, ctx, 0xB0);
    const gpr distance = frame.local(0x88), along = frame.local(0x90), unbounded = frame.local(0x8C);
    const gpr nearest = frame.local(0x7C), best_nearest = frame.local(0x70);

    const auto line_at = [&](int i) { return address(globals::searched_lines.address + uint32_t(i) * 4); };
    const auto segment_at = [&](int i) { return address(globals::searched_segments.address + uint32_t(i) * 4); };
    AT_W(line_at(0)) = first_line;
    AT_W(segment_at(0)) = first_segment;

    gpr best_line = 0;
    int32_t best_segment = 0;
    float best_distance = 0.0f, best_along = 0.0f;
    int searched = 0, tried = 0;
    Direction direction = Undecided;
    for (;;) {
        const gpr line = checked(AT_W(line_at(searched)));
        const int32_t segment = AT_W(segment_at(searched));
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
        gpr next_line = AT_W(line_at(searched));
        int32_t next_segment = AT_W(segment_at(searched));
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
        AT_W(line_at(searched)) = next_line;
        AT_W(segment_at(searched)) = next_segment;
        if (int32_t(next_line) == int32_t(AT_W(line_at(0))) && next_segment == int32_t(AT_W(segment_at(0)))) break;
    }
    AT_W(out_line) = best_line;
    AT_W(out_segment) = best_segment;
    store(rdram, out_along, best_along);
    frame.call(vec3_copy, out_nearest, best_nearest);
}

// driving_line_nearest_place(ground probe, out line, out along, out segment, out nearest):
// the place on the driving line nearest to a car. The search starts where the
// first vertex of the track triangle under the car says: a piece and segment, or
// `shared` and an index into the section's own list of such pairs.
// Off the track, or when nothing is found, it returns 0 and the outputs stay as
// they are; otherwise 1.
extern "C" void driving_line_nearest_place(uint8_t* rdram, recomp_context* ctx) {
    const gpr probe = ctx->r4, out_line = ctx->r5, out_along = ctx->r6, out_segment = ctx->r7;
    const gpr out_nearest = argument(rdram, ctx, 5);
    wdc_require_guest_range(probe, 8, 4);
    const Frame frame(rdram, ctx, 0x60);
    ctx->r2 = 0;
    const gpr polygon = MEM_W(GroundProbe::triangle, probe);
    if (polygon == 0) return;
    wdc_require_guest_range(polygon, 2, 2);
    const gpr section = MEM_W(GroundProbe::section, probe);
    wdc_require_guest_range(section, shared_places + 4, 4);
    const gpr vertex = ADD32(MEM_W(vertices, section), MEM_HU(GroundTriangle::vertices, polygon) * vertex_bytes);
    wdc_require_guest_range(vertex, vertex_bytes, 2);
    int number = MEM_HU(vertex_place + place_piece, vertex), start = MEM_HU(vertex_place + place_segment, vertex);
    if (number == shared) {
        const gpr place = ADD32(MEM_W(shared_places, section), start * 4);
        wdc_require_guest_range(place, 4, 2);
        number = MEM_HU(place_piece, place);
        start = MEM_HU(place_segment, place);
    }
    const gpr line = frame.local(0x34), segment = frame.local(0x48), along = frame.local(0x30), nearest = frame.local(0x38);
    AT_W(segment) = start;
    const gpr pieces = MEM_W(road + entries, globals::track(rdram));
    frame.call(driving_line_search, ADD32(probe, GroundProbe::ground), int32_t(MEM_W(number * 4, pieces)), start, line, segment, along, nearest);
    ctx->r2 = AT_W(line) != 0;
    if (AT_W(line) == 0) return;
    AT_W(out_line) = AT_W(line);
    AT_W(out_segment) = AT_W(segment);
    store(rdram, out_along, load_float(rdram, along));
    frame.call(vec3_copy, out_nearest, nearest);
    ctx->r2 = 1;
}

// cubic_curve_point(curve, out, float32 part): a point on the curve.
extern "C" void cubic_curve_point(uint8_t* rdram, recomp_context* ctx) {
    const gpr curve = ctx->r4, out = ctx->r5;
    const float t = std::bit_cast<float>(uint32_t(ctx->r6)), square = t * t, cube = square * t;
    const Frame frame(rdram, ctx, 0x40);
    frame.call(vec3_scale, out, curve, 2.0f * cube - 3.0f * square + 1.0f);
    frame.call(vec3_add_scaled_in_place, out, ADD32(curve, Curve::end), -2.0f * cube + 3.0f * square);
    frame.call(vec3_add_scaled_in_place, out, ADD32(curve, Curve::start_slope), cube - 2.0f * square + t);
    frame.call(vec3_add_scaled_in_place, out, ADD32(curve, Curve::end_slope), cube - square);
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
            frame.call(vec3_copy, out, ADD32(curve, Curve::start_slope));
            return;
        }
        before = 0.0f;
        after = 2.0f * part;
    } else if (last_reach < part) {
        if (!(part < at_end)) {
            frame.call(vec3_copy, out, ADD32(curve, Curve::end_slope));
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
// is a CameraPath. Only segments from `first` to
// before `end` (-1: all) shape the curve; the ends of a path that closes to
// 0.01 m join. Nothing calls it.
extern "C" void path_place_at(uint8_t* rdram, recomp_context* ctx) {
    constexpr float same_point = 0.0001f; // squared
    const gpr place = ctx->r4, path = ctx->r5;
    const int32_t segment = ctx->r6, first = argument(rdram, ctx, 5), limit = argument(rdram, ctx, 6);
    const float part = std::bit_cast<float>(uint32_t(ctx->r7));
    wdc_require_guest_range(place, Place::bytes, 4);
    wdc_require_guest_range(path, CameraPath::points, 4);
    const Frame frame(rdram, ctx, 0x98);
    const auto point = [&](int32_t index) { return ADD32(path, uint32_t(CameraPath::points) + uint32_t(index) * CameraPath::point_bytes); };
    const int32_t end_segment = limit == -1 ? int32_t(MEM_W(CameraPath::segments, path)) : limit;
    const gpr start = point(segment), end = point(segment + 1);
    wdc_require_guest_range(start, CameraPath::point_bytes, 4);

    gpr after = segment + 1 < end_segment ? end : start;
    gpr before = first < segment ? point(segment - 1) : start;
    if (before == start && frame.call_float(vec3_distance_squared, point(MEM_W(CameraPath::segments, path)), start) < same_point)
        before = point(int32_t(MEM_W(CameraPath::segments, path)) - 1);
    if (after == start && frame.call_float(vec3_distance_squared, point(0), end) < same_point) after = point(0);

    const CurveLocals locals{.points = 0x5C, .after = 0x50, .middle = 0x44, .direction = 0x38};
    const gpr curve = frame.local(locals.points), start_slope = ADD32(curve, Curve::start_slope), end_slope = ADD32(curve, Curve::end_slope);
    const gpr after_slope = frame.local(locals.after);
    frame.call(vec3_subtract, start_slope, ADD32(before, CameraPath::point_bytes), before);
    frame.call(vec3_subtract, end_slope, end, start);
    frame.call(vec3_subtract, after_slope, ADD32(after, CameraPath::point_bytes), after);
    for (gpr slope : {start_slope, end_slope, after_slope}) frame.call(vec3_normalize_in_place, slope);
    if (before != start) frame.call(vec3_midpoint, start_slope, start_slope, end_slope);
    if (after != start) frame.call(vec3_midpoint, end_slope, end_slope, after_slope);
    for (gpr slope : {start_slope, end_slope}) {
        // Makes the slope as long as the segment. The ROM measures it twice.
        const float length = frame.call_float(wdc_length3, slope);
        const float again = frame.call_float(wdc_length3, slope);
        frame.call(vec3_scale_in_place, slope, load_float(rdram, start, CameraPath::point_length) / (again * length));
    }
    frame.call(vec3_copy, curve, start);
    frame.call(vec3_copy, ADD32(curve, Curve::end), end);
    set_place(rdram, frame, locals, place, path, segment, part);
}

// driving_line_place_at(out place, line, segment, float32 part): a place on a smooth
// curve along the driving line, 0 to 1 along one segment.
extern "C" void driving_line_place_at(uint8_t* rdram, recomp_context* ctx) {
    const gpr place = ctx->r4, line = checked(ctx->r5);
    const int32_t segment = ctx->r6;
    const float part = std::bit_cast<float>(uint32_t(ctx->r7));
    wdc_require_guest_range(place, Place::bytes, 4);
    const Frame frame(rdram, ctx, 0x90);
    const gpr start = checked_node(line, segment), end = ADD32(start, node_bytes);
    const gpr after = segment + 1 < int32_t(MEM_W(segment_count, line)) ? end : node(MEM_W(next, line), 0);
    const gpr before = segment > 0 ? ADD32(start, -node_bytes) : last_node_before(rdram, line);

    const CurveLocals locals{.points = 0x54, .after = 0x48, .middle = 0x3C, .direction = 0x30};
    const gpr curve = frame.local(locals.points), start_slope = ADD32(curve, Curve::start_slope), end_slope = ADD32(curve, Curve::end_slope);
    const gpr after_slope = frame.local(locals.after);
    frame.call(vec3_subtract, start_slope, ADD32(before, node_bytes), before);
    frame.call(vec3_subtract, end_slope, end, start);
    frame.call(vec3_subtract, after_slope, ADD32(after, node_bytes), after);
    if (before != start) frame.call(vec3_midpoint, start_slope, start_slope, end_slope);
    if (after != start) frame.call(vec3_midpoint, end_slope, end_slope, after_slope);
    for (gpr slope : {start_slope, end_slope}) frame.call(vec3_normalize_in_place, slope);
    for (gpr slope : {start_slope, end_slope}) frame.call(vec3_scale_in_place, slope, int32_t(MEM_W(node_length, start)));
    frame.call(vec3_copy, curve, start);
    frame.call(vec3_copy, ADD32(curve, Curve::end), end);
    set_place(rdram, frame, locals, place, line, segment, part);
}

// driving_line_move_along(place, float32 metres): moves a place along the driving
// line, back for a negative distance.
extern "C" void driving_line_move_along(uint8_t* rdram, recomp_context* ctx) {
    const gpr place = ctx->r4;
    wdc_require_guest_range(place, Place::bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    gpr line = checked(MEM_W(Place::line, place));
    int32_t segment = MEM_W(Place::segment, place);
    const auto length_of = [&](int32_t index) { return load_float(rdram, checked_node(line, index), node_length); };
    float length = length_of(segment);
    float along = std::bit_cast<float>(uint32_t(ctx->r5)) + length * load_float(rdram, place, Place::part);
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
    if (MEM_W(drawn_section_count, line) != 0) frame.call(relocate_pointer, ADD32(line, drawn_sections), base);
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
