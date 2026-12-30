#include "game_drivers.h"
#include "guest_globals.h"
#include <initializer_list>

extern "C" {
void driver_path_evaluate_curve(uint8_t*, recomp_context*); // path: works out its curve from its control points
void vec2_copy(uint8_t*, recomp_context*); // out, source: copies x and y
void vec2_subtract(uint8_t*, recomp_context*); // out, a, b: 2D difference
void vec2_dot(uint8_t*, recomp_context*); // a, b: 2D dot product, f0
void vec2_normalize_in_place(uint8_t*, recomp_context*); // 2D vector: normalize
void vec2_length_squared(uint8_t*, recomp_context*); // 2D vector: length squared, f0
}

// How a computer driver follows a racing line. The line is a ring of
// stretches, each a list of points with one speed. A driver smooths the points
// ahead of it with a Catmull-Rom curve and drives from one curve point to the
// next (src/game_drivers.cpp). Everything is seen from above.
namespace {
using namespace wdc::driver;
using wdc::guest::Frame;

// What each control point adds to each curve point: float32[5][4].
constexpr int control_points = 4, weight_bytes = control_points * 4;
constexpr float curve_step = 0.25f;

gpr curve_weight(int position, int control) {
    return address(globals::driver_curve_weights.address + position * weight_bytes + control * 4);
}

// Writes a direction's right-hand normal.
void store_right_of(uint8_t* rdram, gpr out, gpr direction) {
    store_float(rdram, out, Vec3::x, load_float(rdram, direction, Vec3::y));
    store_float(rdram, out, Vec3::y, -load_float(rdram, direction, Vec3::x));
}
void store_difference(uint8_t* rdram, gpr out, gpr a, gpr b) {
    for (int axis = 0; axis < point_bytes; axis += 4)
        store_float(rdram, out, axis, load_float(rdram, a, axis) - load_float(rdram, b, axis));
}
}

// driver_path_fill_curve_weights(): fills the curve weights, once at boot. The curve runs
// from the second control point to the third.
extern "C" void driver_path_fill_curve_weights(uint8_t* rdram, recomp_context*) {
    constexpr float tension = 0.0f, slope = (1.0f - tension) * 0.5f;
    float t = 0.0f;
    for (int position = 0; position < curve_points; ++position) {
        const float square = t * t, cube = square * t;
        const float weights[control_points] = {
            -slope * cube + 2.0f * slope * square - slope * t,
            (2.0f - slope) * cube + (slope - 3.0f) * square + 1.0f,
            (slope - 2.0f) * cube + (3.0f - 2.0f * slope) * square + slope * t,
            slope * cube - slope * square,
        };
        for (int control = 0; control < control_points; ++control)
            AT_W(curve_weight(position, control)) = wdc::guest::word(weights[control]);
        t += curve_step;
    }
}

// driver_path_find_nearest_point(car, stretch): the stretch's point nearest to the car, in
// v0. The first one when all are over 100 km away.
extern "C" void driver_path_find_nearest_point(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4, line = ctx->r5;
    wdc_require_guest_range(car, wdc::car::car_bytes, 4);
    wdc_require_guest_range(line, points, 4);
    const Frame frame(rdram, ctx, 0x38);
    const gpr to_point = frame.local(0x28);
    float shortest = 1e10f; // squared
    int32_t nearest = 0;
    for (int32_t i = 0; i < int32_t(MEM_W(point_count, line)); ++i) {
        frame.call(vec2_subtract, to_point, point(line, i), ADD32(car, Car::position));
        const float squared = frame.call_float(vec2_length_squared, to_point);
        if (squared < shortest) {
            shortest = squared;
            nearest = i;
        }
    }
    ctx->r2 = nearest;
}

// driver_path_distance_to_line(position, a, b): the distance to the endless line through
// `a` and `b`, in f0. Nothing calls it.
extern "C" void driver_path_distance_to_line(uint8_t* rdram, recomp_context* ctx) {
    const gpr position = ctx->r4, a = ctx->r5, b = ctx->r6;
    for (gpr given : {position, a, b}) wdc_require_guest_range(given, 8, 4);
    const Frame frame(rdram, ctx, 0x38);
    const gpr to_line = frame.local(0x1C), normal = frame.local(0x24), direction = frame.local(0x2C);
    store_difference(rdram, direction, b, a);
    store_right_of(rdram, normal, direction);
    frame.call(vec2_normalize_in_place, normal);
    store_difference(rdram, to_line, a, position);
    if (frame.call_float(vec2_dot, to_line, normal) < 0.0f)
        ctx->f0.fl = -frame.call_float(vec2_dot, to_line, normal);
    else
        frame.call(vec2_dot, to_line, normal);
}

// driver_path_start(path, car, stretch, index): starts a path at the car and
// takes it over the three line points after `index`, across a stretch's end if
// need be. When they all fit in the stretch the last one is noted as point 3
// whatever the index. The callers only pass a stretch's first or last point.
extern "C" void driver_path_start(uint8_t* rdram, recomp_context* ctx) {
    const gpr record = ctx->r4, car = ctx->r5;
    const int32_t index = ctx->r7;
    wdc_require_guest_range(record, path_bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(stretch, record) = ctx->r6;
    if (MEM_W(stretch, record) == 0) return;
    const auto put = [&](int control, gpr from) { frame.call(vec2_copy, ADD32(record, controls + control * point_bytes), from); };
    const auto line = [&] { return stretch_at(rdram, record, stretch); };

    put(0, ADD32(car, Car::position));
    const int32_t count = MEM_W(point_count, line());
    if (index < count) {
        int32_t last = index;
        bool crossed = false;
        for (int control = 1; control < control_points; ++control) {
            if (++last == count && !crossed) {
                MEM_W(stretch, record) = MEM_W(next_stretch, line());
                last = 0;
                crossed = true;
            }
            put(control, point(line(), last));
        }
        MEM_W(stretch_point, record) = crossed ? last : 3;
    }
    frame.call(driver_path_evaluate_curve, record);
    store_float(rdram, record, path_speed, mph(load_float(rdram, line(), stretch_mph)));
}

// driver_path_evaluate_curve(path): works out the curve from the control points.
extern "C" void driver_path_evaluate_curve(uint8_t* rdram, recomp_context* ctx) {
    const gpr record = ctx->r4;
    wdc_require_guest_range(record, path_bytes, 4);
    for (int position = 0; position < curve_points; ++position) {
        for (int axis = 0; axis < point_bytes; axis += 4) {
            const auto part = [&](int control) {
                return load_float(rdram, curve_weight(position, control)) *
                    load_float(rdram, record, controls + control * point_bytes + axis);
            };
            store_float(rdram, record, curve + position * point_bytes + axis, part(0) + part(1) + part(2) + part(3));
        }
    }
}

// driver_path_advance_point(path): moves on by one line point. v0 is 1 when that point
// is the first of a stretch, whose speed then applies.
extern "C" void driver_path_advance_point(uint8_t* rdram, recomp_context* ctx) {
    const gpr record = ctx->r4;
    wdc_require_guest_range(record, path_bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    if (MEM_W(stretch, record) == 0) {
        ctx->r2 = 0;
        return;
    }
    bool entered = false;
    MEM_W(stretch_point, record) = MEM_W(stretch_point, record) + 1;
    const gpr line = stretch_at(rdram, record, stretch);
    if (MEM_W(stretch_point, record) == MEM_W(point_count, line)) {
        MEM_W(stretch, record) = MEM_W(next_stretch, line);
        MEM_W(stretch_point, record) = 0;
        store_float(rdram, record, path_speed, mph(load_float(rdram, stretch_at(rdram, record, stretch), stretch_mph)));
        entered = true;
    }
    for (int control = 0; control < control_points - 1; ++control) {
        const gpr at = ADD32(record, controls + control * point_bytes);
        frame.call(vec2_copy, at, ADD32(at, point_bytes));
    }
    frame.call(vec2_copy, ADD32(record, controls + (control_points - 1) * point_bytes),
        point(stretch_at(rdram, record, stretch), MEM_W(stretch_point, record)));
    frame.call(driver_path_evaluate_curve, record);
    ctx->r2 = entered;
}

// driver_path_measure_offset(car, stretch, index): how far the car is to the right of
// the line between point `index` and the next, in f0. Left is negative.
extern "C" void driver_path_measure_offset(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4, line = ctx->r5;
    const int32_t index = ctx->r6;
    wdc_require_guest_range(car, wdc::car::car_bytes, 4);
    wdc_require_guest_range(line, points, 4);
    const Frame frame(rdram, ctx, 0x48);
    const gpr to_car = frame.local(0x1C), next = frame.local(0x24), here = frame.local(0x2C);
    const gpr right = frame.local(0x34), direction = frame.local(0x3C);
    frame.call(vec2_copy, here, point(line, index));
    const bool last = index + 1 >= int32_t(MEM_W(point_count, line));
    frame.call(vec2_copy, next, last ? point(MEM_W(next_stretch, line), 0) : point(line, index + 1));
    frame.call(vec2_subtract, direction, next, here);
    frame.call(vec2_normalize_in_place, direction);
    store_right_of(rdram, right, direction);
    frame.call(vec2_subtract, to_car, ADD32(car, Car::position), next);
    frame.call(vec2_dot, to_car, right);
}
