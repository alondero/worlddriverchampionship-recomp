#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_memory.h"

#include <utility>

extern "C" {
void triangle_blend_values(uint8_t*, recomp_context*); // point, three corners, three values, out: blend
void matrix_look_at_point(uint8_t*, recomp_context*); // out matrix, up, target, position: look at a point
void vec3_rotate(uint8_t*, recomp_context*); // out, vector, matrix: rotate
void vec3_negate_in_place(uint8_t*, recomp_context*); // vector: negate
void vec3_dot(uint8_t*, recomp_context*); // vector, vector: dot product in f0
void vec3_subtract(uint8_t*, recomp_context*); // out, a, b: a - b
void vec3_divide_in_place(uint8_t*, recomp_context*); // vector, divisor: divide
void vec3_cross(uint8_t*, recomp_context*); // out, a, b: cross product
void vec3_blend(uint8_t*, recomp_context*); // out, a, b, factor: from b at 0 to a at 1
void vec3_direction_between(uint8_t*, recomp_context*); // out, from, to: direction
void vec2_subtract(uint8_t*, recomp_context*); // out, a, b: a - b, x and y
void vec2_cross(uint8_t*, recomp_context*); // a, b: cross product of x and y in f0
void math_table_sine(uint8_t*, recomp_context*); // f12 radians: sine in f0
void rotation_transpose(uint8_t*, recomp_context*); // out, matrix: transpose the rotation, copy the rest
void sdk_sqrtf(uint8_t*, recomp_context*); // f12: square root in f0
void wdc_length3(uint8_t*, recomp_context*);   // vector: length in f0
}

// Small geometry shared by the whole game: matrices from directions, angles,
// points in triangles and crossing segments. World axes have z up, and "flat"
// means x and y only. A matrix is float32[4][4] with rows forward, left, up and
// position. Every other argument is a guest pointer to a float32[3] unless
// said otherwise. Any guest thread, except the random seed (game thread).
namespace {
using wdc::guest::address, wdc::guest::load_float, wdc::guest::store_float;
using wdc::guest::argument;
using wdc::guest::Frame;

using layout::Vec3, layout::Matrix;

constexpr float half_turn = 3.14159274f, quarter_turn = 1.57079637f, eighth_turn = 0.785398185f;

struct Flat { float x, y; };
Flat flat(uint8_t* rdram, gpr at) { return {load_float(rdram, at, Vec3::x), load_float(rdram, at, Vec3::y)}; }

float lower(float a, float b) { return a < b ? a : b; }
float higher(float a, float b) { return a < b ? b : a; }

// Whether two spans of one axis have a value in common. Touching counts.
bool overlap(float a, float b, float c, float d) {
    return !(higher(b, a) < lower(c, d)) && !(higher(d, c) < lower(a, b));
}
// Which side of the line from a to b a point is on: positive right, negative
// left, zero on the line.
float side(Flat point, Flat a, Flat b) {
    return (point.x - a.x) * (b.y - a.y) - (b.x - a.x) * (point.y - a.y);
}
bool same_side(float one, float other) { return one != 0.0f && other != 0.0f && one * other > 0.0f; }

enum Crossing { Apart = 0, Cross = 1, Along = 2 }; // Along: they overlap on one line
struct Segments {
    Crossing kind;
    float start, end; // sides of the first segment that the second one's ends are on
};
Segments intersect(Flat a, Flat b, Flat c, Flat d) {
    if (!overlap(a.x, b.x, c.x, d.x) || !overlap(a.y, b.y, c.y, d.y)) return {Apart, 0.0f, 0.0f};
    const float start = side(c, a, b), end = side(d, a, b);
    if (same_side(start, end) || same_side(side(a, c, d), side(b, c, d))) return {Apart, start, end};
    return {start == end ? Along : Cross, start, end};
}

// Stack offsets of the vectors a triangle test lends its callees.
struct EdgeLocals { int edge_ab, edge_bc, edge_ca, from_a, from_b; };

// Whether a point is left of all three edges of triangle a, b, c. `is_left`
// takes an edge and the vector from its corner to the point.
template <typename IsLeft>
bool inside(const Frame& frame, recomp_func_t* subtract, const EdgeLocals& locals,
            gpr point, gpr a, gpr b, gpr c, IsLeft is_left) {
    const auto difference = [&](int offset, gpr to, gpr from) {
        const gpr out = frame.local(offset);
        frame.call(subtract, out, to, from);
        return out;
    };
    const gpr edge_ab = difference(locals.edge_ab, b, a), from_b = difference(locals.from_b, point, b);
    if (!is_left(edge_ab, from_b)) return false;
    if (!is_left(difference(locals.edge_bc, c, b), from_b)) return false;
    const gpr edge_ca = difference(locals.edge_ca, a, c), from_a = difference(locals.from_a, point, a);
    return is_left(edge_ca, from_a);
}

// The test against a triangle in space. `normal` tells which side is seen;
// `tolerance` is in square metres, negative to let points just outside in.
bool inside_in_space(uint8_t* rdram, recomp_context* ctx, float tolerance) {
    const gpr point = ctx->r4, a = ctx->r5, b = ctx->r6, c = ctx->r7, normal = argument(rdram, ctx, 5);
    const Frame frame(rdram, ctx, 0x60);
    return inside(frame, vec3_subtract, {.edge_ab = 0x3C, .edge_bc = 0x30, .edge_ca = 0x24, .from_a = 0x54, .from_b = 0x48},
        point, a, b, c, [&](gpr edge, gpr from) {
            const gpr product = frame.local(0x18);
            frame.call(vec3_cross, product, edge, from);
            return !(frame.call_float(vec3_dot, product, normal) < tolerance);
        });
}
float sixth_argument(uint8_t* rdram, recomp_context* ctx) { return std::bit_cast<float>(argument(rdram, ctx, 6)); }
}

// rigid_invert(out matrix, matrix): inverts a rotation with a position.
extern "C" void rigid_invert(uint8_t* rdram, recomp_context* ctx) {
    const gpr out = ctx->r4, matrix = ctx->r5, moved = ADD32(out, Matrix::position);
    const Frame frame(rdram, ctx, 0x20);
    frame.call(rotation_transpose, out, matrix);
    frame.call(vec3_negate_in_place, moved);
    frame.call(vec3_rotate, moved, moved, out);
}

// rotation_facing_direction(out matrix, up, direction): the rotation that faces a
// direction, at the origin.
extern "C" void rotation_facing_direction(uint8_t* rdram, recomp_context* ctx) {
    const gpr out = ctx->r4, upward = ctx->r5, direction = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(matrix_look_at_point, out, upward, direction, globals::world_origin);
}

// matrix_look_at_point(out matrix, up, target, position): stands at the position
// and faces the target, turned about `up`, which the up row keeps exactly. When
// the target is straight along `up`, a world axis stands in for its direction.
extern "C" void matrix_look_at_point(uint8_t* rdram, recomp_context* ctx) {
    const gpr matrix = ctx->r4, upward = ctx->r5, target = ctx->r6, from = ctx->r7;
    wdc_require_guest_range(matrix, Matrix::bytes, 4);
    wdc_require_guest_range(upward, Vec3::bytes, 4);
    wdc_require_guest_range(from, Vec3::bytes, 4);
    const Frame frame(rdram, ctx, 0x38);
    const auto set_row = [&](int row, gpr source, float last) {
        for (int i = 0; i < Vec3::bytes; i += 4) store_float(rdram, matrix, row + i, load_float(rdram, source, i));
        store_float(rdram, matrix, row + Matrix::w, last);
    };
    store_float(rdram, matrix, Matrix::forward + Matrix::w, 0.0f);
    store_float(rdram, matrix, Matrix::left + Matrix::w, 0.0f);
    set_row(Matrix::up, upward, 0.0f);
    set_row(Matrix::position, from, 1.0f);
    frame.call(vec3_direction_between, matrix, from, target);

    const gpr left_row = ADD32(matrix, Matrix::left), up_row = ADD32(matrix, Matrix::up);
    const auto find_left = [&] {
        frame.call(vec3_cross, left_row, up_row, matrix);
        return frame.call_float(wdc_length3, left_row);
    };
    float length = find_left();
    if (length == 0.0f) {
        for (int i = 0; i < Vec3::bytes; i += 4) store_float(rdram, matrix, i, 0.0f);
        const int axis = load_float(rdram, matrix, Matrix::up) < 0.5f ? Vec3::x : load_float(rdram, matrix, Matrix::up + Vec3::y) < 0.5f ? Vec3::y : Vec3::z;
        store_float(rdram, matrix, axis, 1.0f);
        length = find_left();
    }
    if (length != 0.0f) frame.call(vec3_divide_in_place, left_row, length);
    frame.call(vec3_cross, matrix, left_row, up_row);
}

// vec2_angle(f12 x, f14 y): the angle of a flat direction in f0, 0 to a
// whole turn from the x axis towards the y axis; 0 for no direction. Turns the
// direction into the first eighth of the circle and searches the sine table
// there, until the sine is right to 0.0025 or 16 steps are done.
extern "C" void vec2_angle(uint8_t* rdram, recomp_context* ctx) {
    constexpr float close_enough = 0.0025f;
    constexpr int most_steps = 16;
    float x = ctx->f12.fl, y = ctx->f14.fl, turned = 0.0f;
    const Frame frame(rdram, ctx, 0x70);
    if (y < 0.0f) {
        x = -x;
        y = -y;
        turned += half_turn;
    }
    if (x < 0.0f) {
        x = std::exchange(y, -x);
        turned += quarter_turn;
    }
    const bool mirrored = x < y;
    if (mirrored) {
        std::swap(x, y);
        turned += eighth_turn;
    }
    const float length = frame.call_float(sdk_sqrtf, y * y + x * x);
    if (length == 0.0f) {
        ctx->f0.fl = 0.0f;
        return;
    }
    const float wanted = y / length;
    float angle = eighth_turn * 0.5f, step = angle * 0.5f;
    for (int i = 0; i < most_steps; ++i) {
        const float sine = frame.call_float(math_table_sine, angle);
        if (sine < wanted && !(wanted - sine < close_enough)) angle += step;
        else if (wanted < sine && !(sine - wanted < close_enough)) angle -= step;
        else break;
        step *= 0.5f;
    }
    ctx->f0.fl = mirrored ? eighth_turn - angle + turned : turned + angle;
}

// triangle_contains_point_3d(point, a, b, c, normal): whether a point is within a
// triangle in space, or beside it along the normal. Corners run anticlockwise
// seen from where the normal points. Nothing calls it.
extern "C" void triangle_contains_point_3d(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = inside_in_space(rdram, ctx, 0.0f);
}

// triangle_contains_point_with_tolerance(point, a, b, c, normal, float32 tolerance): the same with a
// tolerance for each edge. Nothing calls it.
extern "C" void triangle_contains_point_with_tolerance(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = inside_in_space(rdram, ctx, sixth_argument(rdram, ctx));
}

// triangle_contains_point_from_above(point, a, b, c): whether a point is within a triangle seen
// from above. Corners run anticlockwise; the edges belong to it.
extern "C" void triangle_contains_point_from_above(uint8_t* rdram, recomp_context* ctx) {
    const gpr point = ctx->r4, a = ctx->r5, b = ctx->r6, c = ctx->r7;
    const Frame frame(rdram, ctx, 0x40);
    ctx->r2 = inside(frame, vec2_subtract, {.edge_ab = 0x28, .edge_bc = 0x20, .edge_ca = 0x18, .from_a = 0x38, .from_b = 0x30},
        point, a, b, c, [&](gpr edge, gpr from) { return !(frame.call_float(vec2_cross, edge, from) < 0.0f); });
}

// triangle_contains_point_with_tolerance_copy(point, a, b, c, normal, float32 tolerance): a second copy
// of triangle_contains_point_with_tolerance. Nothing calls it.
extern "C" void triangle_contains_point_with_tolerance_copy(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = inside_in_space(rdram, ctx, sixth_argument(rdram, ctx));
}

// segments_cross(a, b, c, d): whether segment a-b meets segment c-d, seen
// from above. 0 no, 1 they cross or touch, 2 they overlap on one line.
extern "C" void segments_cross(uint8_t* rdram, recomp_context* ctx) {
    for (gpr point : {ctx->r4, ctx->r5, ctx->r6, ctx->r7}) wdc_require_guest_range(point, 8, 4);
    ctx->r2 = intersect(flat(rdram, ctx->r4), flat(rdram, ctx->r5), flat(rdram, ctx->r6), flat(rdram, ctx->r7)).kind;
}

// segments_crossing_point(a, b, c, d, out float32): the same, and for a crossing how
// far along c-d it is, 0 at c to 1 at d.
extern "C" void segments_crossing_point(uint8_t* rdram, recomp_context* ctx) {
    for (gpr point : {ctx->r4, ctx->r5, ctx->r6, ctx->r7}) wdc_require_guest_range(point, 8, 4);
    const Segments found = intersect(flat(rdram, ctx->r4), flat(rdram, ctx->r5), flat(rdram, ctx->r6), flat(rdram, ctx->r7));
    if (found.kind == Cross) {
        const gpr along = argument(rdram, ctx, 5);
        wdc_require_guest_range(along, 4, 4);
        AT_W(along) = wdc::guest::word(found.start / (found.start - found.end));
    }
    ctx->r2 = found.kind;
}

// random_set_seed(seed): where the pseudo-random numbers continue from.
extern "C" void random_set_seed(uint8_t* rdram, recomp_context* ctx) {
    globals::random_seed(rdram) = ctx->r4;
}

// triangle_blend_values(point, a, b, c, value a, value b, value c, out): blends the
// float32[3] values of a triangle's corners at a point, seen from above. It
// goes along two edges to the point's y, then across between them. An edge
// with no extent (under 0.00001) takes the value at its start.
extern "C" void triangle_blend_values(uint8_t* rdram, recomp_context* ctx) {
    struct Corner { gpr at, value; };
    const gpr point = ctx->r4, out = argument(rdram, ctx, 8);
    Corner tip{ctx->r5, gpr(argument(rdram, ctx, 5))}, middle{ctx->r6, gpr(argument(rdram, ctx, 6))}, far{ctx->r7, gpr(argument(rdram, ctx, 7))};
    for (gpr at : {point, tip.at, middle.at, far.at}) wdc_require_guest_range(at, 8, 4);
    const Frame frame(rdram, ctx, 0x68);
    const auto x = [&](gpr at) { return load_float(rdram, at, Vec3::x); };
    const auto y = [&](gpr at) { return load_float(rdram, at, Vec3::y); };
    const auto ratio = [](float part, float whole) {
        constexpr float least = 0.000009953976f;
        return whole < -least || whole > least ? part / whole : 0.0f;
    };

    // Sorts by y, then takes as the tip the end on the point's side of the middle.
    if (y(middle.at) < y(tip.at)) std::swap(tip, middle);
    if (y(far.at) < y(middle.at)) std::swap(middle, far);
    if (y(middle.at) < y(tip.at)) std::swap(tip, middle);
    if (y(middle.at) <= y(point) && y(middle.at) != y(far.at)) std::swap(tip, far);

    const gpr on_near_edge = frame.local(0x58), on_long_edge = frame.local(0x4C);
    const float height = y(point) - y(tip.at);
    const float near_part = ratio(height, y(middle.at) - y(tip.at));
    frame.call(vec3_blend, on_near_edge, middle.value, tip.value, near_part);
    const float near_x = x(tip.at) + (x(middle.at) - x(tip.at)) * near_part;
    const float long_part = ratio(height, y(far.at) - y(tip.at));
    frame.call(vec3_blend, on_long_edge, far.value, tip.value, long_part);
    const float width = x(tip.at) + (x(far.at) - x(tip.at)) * long_part - near_x;
    frame.call(vec3_blend, out, on_long_edge, on_near_edge, ratio(x(point) - near_x, width));
}

// triangle_blend_colors(point, a, b, c, colour a, colour b, colour c, out): the
// same for u8[3] colours, rounded down. Nothing calls it.
extern "C" void triangle_blend_colors(uint8_t* rdram, recomp_context* ctx) {
    const gpr point = ctx->r4, a = ctx->r5, b = ctx->r6, c = ctx->r7, out = argument(rdram, ctx, 8);
    const gpr colours[] = {gpr(argument(rdram, ctx, 5)), gpr(argument(rdram, ctx, 6)), gpr(argument(rdram, ctx, 7))};
    wdc_require_guest_range(out, 3);
    const Frame frame(rdram, ctx, 0x58);
    const gpr values = frame.local(0x34), blended = frame.local(0x28);
    for (int corner = 0; corner < 3; ++corner) {
        wdc_require_guest_range(colours[corner], 3);
        for (int i = 0; i < 3; ++i)
            store_float(rdram, values, corner * Vec3::bytes + i * 4, float(MEM_BU(i, colours[corner])));
    }
    frame.call(triangle_blend_values, point, a, b, c, values, ADD32(values, Vec3::bytes), ADD32(values, 2 * Vec3::bytes), blended);
    for (int i = 0; i < 3; ++i) MEM_B(i, out) = int8_t(TRUNC_W_S(load_float(rdram, blended, i * 4)));
}
