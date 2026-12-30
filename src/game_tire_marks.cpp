#include "car_dynamics.h"
#include "game_car.h"
#include "guest_memory.h"

// Tire marks on the road and the smoke or dust above them. Game thread, once
// per simulation sample. Strengths are s32, 0..255.
extern "C" {
void tire_mark_end_or_keep(uint8_t*, recomp_context*); // edges, strip: end it or keep it; returns the strip
void tire_marks_add(uint8_t*, recomp_context*); // edges, strip, strength, old strength, surface: add a piece
void tire_marks_lengthen(uint8_t*, recomp_context*); // the same, lengthening the newest piece instead
void smoke_add_puff(uint8_t*, recomp_context*); // smoke, position, strength, velocity, dirt, colour: add a puff
void vec3_negate(uint8_t*, recomp_context*); // out, vector: negate
void vec3_add_scaled_in_place(uint8_t*, recomp_context*); // a += b * factor
void vec3_add_scaled(uint8_t*, recomp_context*); // out, a, b, factor: a + b * factor
void vec3_midpoint(uint8_t*, recomp_context*); // out, a, b: middle
void vec3_distance_squared(uint8_t*, recomp_context*); // a, b: distance squared, f0
void vec3_direction_between(uint8_t*, recomp_context*); // out, from, to: unit direction
void tire_mark_update_wheel(uint8_t*, recomp_context*);
void wdc_length3(uint8_t*, recomp_context*);   // vector: f0
}

namespace {
using namespace wdc::dynamics;
using wdc::guest::Frame;
constexpr gpr course = address(0x8007DF5C);      // s32
constexpr gpr puff_spread = address(0x8007E540); // float32[7], 1.1 to 1.8
constexpr int spreads = 7;

// Car record fields.
constexpr int car_forward = 0x14, car_left = 0x24, car_position = 0x44;
constexpr int wheel_records = 0x94, wheel_bytes = 0x84;
constexpr int ground_polygon = 0x2F4, below_normal = 0x360, drawn_wheel_radius = 0x380;
constexpr int speed = 0x3A4, world_velocity = 0x3A8, forward_speed = 0x3B4;
constexpr int light_colour = 0x9C0, road_order = 0xA34, race_time = 0xAC0, computer_drives = 0xAC8;
constexpr int next_spread = 0xB74, smoke = 0xB78;

// Wheel record fields.
constexpr int wheel_position = 0x30;
constexpr int old_edges = 0x40;                  // [2][3]
constexpr int right_edge = 0x58, left_edge = 0x64; // of the mark, float32[3]
constexpr int slide_strength = 0x70;             // how hard it slides now
constexpr int mark_strength = 0x74;              // of the mark so far; 0 none
constexpr int lengthen_left = 0x78;              // samples until the mark needs a new piece
constexpr int wheel_car = 0x7C, mark_strip = 0x80; // u32

// Smoke, one object per car: a ring of puffs around a moving origin.
constexpr int puffs = 0x00;                      // u32: {s16[3] positions, s32 capacity, ..., +0x10 looks}
constexpr int origin = 0x04;                     // s32[3], 16.16
constexpr int velocities = 0x10;                 // u32: s16[3] each, quarter position units per sample
constexpr int next_puff = 0x14, puff_count = 0x18; // s32
constexpr int smoke_bytes = 0x1C, puffs_bytes = 0x14;
constexpr int look_bytes = 8, look_size = 0, look_age = 3; // s16; u8: samples, plus 32 for dirt

}

// tire_smoke_move(smoke, position): ages a car's puffs by one sample. They
// slow down, grow, drift up, and vanish after 32 samples or when they are too
// far from the origin, which follows the car.
extern "C" void tire_smoke_move(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, smoke_bytes, 4);
    wdc_require_guest_range(ctx->r5, 12, 4);
    const gpr smoke = ctx->r4, position = ctx->r5;
    int32_t shift[3];
    for (int axis = 0; axis < 3; ++axis) {
        const int32_t now = TRUNC_W_S(load_float(rdram, position, axis * 4) * 65536.0f) & -0x200;
        shift[axis] = int32_t(uint32_t(MEM_W(origin + axis * 4, smoke)) - uint32_t(now)) >> 9;
        MEM_W(origin + axis * 4, smoke) = now;
    }
    if (MEM_W(puff_count, smoke) == 0) return;
    const gpr buffer = MEM_W(puffs, smoke), velocity = MEM_W(velocities, smoke);
    wdc_require_guest_range(buffer, puffs_bytes, 4);
    const gpr points = MEM_W(0, buffer), looks = MEM_W(0x10, buffer);
    const int32_t capacity = MEM_W(4, buffer);
    if (capacity > 0) {
        wdc_require_guest_array(points, capacity, 6, 2);
        wdc_require_guest_array(velocity, capacity, 6, 2);
        wdc_require_guest_array(looks, capacity, look_bytes, 2);
    }
    for (int32_t i = 0; i < capacity; ++i) {
        const gpr point = ADD32(points, i * 6), motion = ADD32(velocity, i * 6), look = ADD32(looks, i * look_bytes);
        if (MEM_H(look_size, look) == 0) continue;
        const auto advance = [&] {
            const uint8_t age = MEM_BU(look_age, look) + 1;
            MEM_B(look_age, look) = age;
            if ((age & 0x1F) == 0) return false;
            for (int axis = 0; axis < 3; ++axis) {
                const int32_t moved = (MEM_H(axis * 2, motion) >> 2) + MEM_H(axis * 2, point) + shift[axis];
                if (axis < 2 && (moved >= 0x4000 || moved < -0x4000)) return false;
                MEM_H(axis * 2, point) = moved;
            }
            return true;
        };
        if (!advance()) {
            MEM_H(look_size, look) = 0;
            MEM_W(puff_count, smoke) = MEM_W(puff_count, smoke) - 1;
            continue;
        }
        MEM_H(look_size, look) = MEM_H(look_size, look) + (MEM_BU(look_age, look) < 0x20 ? 4 : 3);
        for (int axis = 0; axis < 3; ++axis) {
            const int32_t rate = MEM_H(axis * 2, motion);
            if (axis < 2) MEM_H(axis * 2, motion) = rate > 0 ? rate - 1 : rate < 0 ? rate + 1 : 0;
            else MEM_H(axis * 2, motion) = rate >= 10 ? rate - 1 : rate < 9 ? rate + 1 : rate;
        }
    }
}

// tire_mark_update_wheel(wheel): draws its mark. The mark is 0.22 m wide, square to
// the way the wheel went, and starts a new piece every sixth sample.
extern "C" void tire_mark_update_wheel(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wheel_bytes, 4);
    wdc_require_guest_range(MEM_W(wheel_car, ctx->r4), wdc::car::car_bytes, 4);
    const gpr wheel = ctx->r4, car = MEM_W(wheel_car, wheel);
    const Reals body(rdram, car);
    const Frame frame(rdram, ctx, 0x70);
    if (MEM_W(ground_polygon, car) == 0) return;
    const int number = int32_t(uint32_t(wheel) - uint32_t(car) - wheel_records) / wheel_bytes;
    const int ground = surface(rdram, ADD32(car, in_car_record), number);
    int32_t strength = MEM_W(slide_strength, wheel);
    if (ground == 1 && MEM_W(0, course) == 0) {
        // On this surface of the first course every moving wheel leaves a trace.
        strength >>= 2;
        if (0.05f < (body[forward_speed] < 0.0f ? -body[forward_speed] : float(body[forward_speed]))) strength += 8;
    } else if (ground == 4) {
        strength = 0;
    }

    const gpr left = ADD32(wheel, left_edge), right = ADD32(wheel, right_edge), before = ADD32(wheel, old_edges);
    if (strength == 0 && MEM_W(mark_strength, wheel) == 0) {
        if (MEM_W(mark_strip, wheel) != 0)
            MEM_W(mark_strip, wheel) = frame.call(tire_mark_end_or_keep, right, int32_t(MEM_W(mark_strip, wheel)));
        MEM_W(lengthen_left, wheel) = 0;
        MEM_W(mark_strength, wheel) = strength;
        return;
    }

    const gpr contact = frame.local(0x58), across = frame.local(0x4C), along = frame.local(0x40);
    frame.call(vec3_add_scaled, contact, ADD32(wheel, wheel_position), body.at(below_normal), -float(body[drawn_wheel_radius]));
    if (MEM_W(mark_strength, wheel) != 0) {
        frame.call(vec3_midpoint, along, right, left);
        frame.call(subtract, along, contact, along);
    } else {
        frame.call(body[forward_speed] < 0.0f ? vec3_negate : copy, along, body.at(car_forward));
    }
    frame.call(cross, across, body.at(below_normal), along);
    const float length = frame.call_float(wdc_length3, across);
    if (length > 0.000009953976f) frame.call(scale_by, across, 0.11f / length);
    else frame.call(scale, across, body.at(car_left), 0.11f);
    frame.call(copy, before, right);
    frame.call(copy, ADD32(before, 12), left);
    frame.call(subtract, right, contact, across);
    frame.call(add, left, contact, across);

    const int32_t old_strength = MEM_W(mark_strength, wheel);
    if (old_strength == 0) {
        strength = (strength >> 2) + 1; // fades in
    } else {
        const bool lengthen = MEM_W(lengthen_left, wheel) != 0;
        MEM_W(mark_strip, wheel) = frame.call(lengthen ? tire_marks_lengthen : tire_marks_add, before,
            int32_t(MEM_W(mark_strip, wheel)), strength, old_strength, ground);
        MEM_W(lengthen_left, wheel) = lengthen ? MEM_W(lengthen_left, wheel) - 1 : 5;
    }
    MEM_W(mark_strength, wheel) = strength;
}

// tire_update_marks_and_smoke(car): the marks of its wheels, and a puff from each that
// slides hard. Speed thins the smoke. A computer's car never marks the road
// with its front wheels, nor, once under way, with its rear wheels unless it is
// within 160 m and two places on the road of the first car.
extern "C" void tire_update_marks_and_smoke(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    const gpr record = ctx->r4;
    const Reals car(rdram, record);
    const Frame frame(rdram, ctx, 0xB0);
    const auto wheel = [&](int index) { return car.at(wheel_records + index * wheel_bytes); };
    if (MEM_W(computer_drives, record) != 0) {
        MEM_W(slide_strength, wheel(0)) = 0;
        MEM_W(slide_strength, wheel(1)) = 0;
        const auto far = [&] {
            const gpr first = wdc::car::object(0);
            const int32_t ahead = MEM_W(road_order, first) - MEM_W(road_order, record);
            return ahead >= 3 || ahead < -1 ||
                frame.call_float(vec3_distance_squared, car.at(car_position), ADD32(first, car_position)) > 25600.0f;
        };
        if (car[race_time] > 6.0f && far()) {
            MEM_W(slide_strength, wheel(2)) = 0;
            MEM_W(slide_strength, wheel(3)) = 0;
        }
    }
    if (MEM_W(smoke, record) != 0) {
        const int32_t thinned = car[speed] > 1.0f ? TRUNC_W_S(2.0f * (car[speed] - 1.0f)) : 0;
        const gpr velocity = frame.local(0x84), point = frame.local(0x90), left = car.at(car_left);
        for (int i = 0; i < wheels; ++i) {
            const int ground = surface(rdram, car.at(in_car_record), i);
            if (ground == 1) continue;
            const int32_t strength = MEM_W(slide_strength, wheel(i)) - thinned;
            if (strength < 0x31) continue;
            const gpr hub = ADD32(wheel(i), wheel_position);
            wdc_require_guest_index(int32_t(MEM_W(next_spread, record)), spreads);
            const auto spread = [&] { return load_float(rdram, puff_spread, int32_t(MEM_W(next_spread, record)) * 4); };
            frame.call(vec3_direction_between, velocity, car.at(car_position), hub);
            frame.call(copy, point, hub);
            const float side = frame.call_float(dot, left, velocity);
            frame.call(vec3_add_scaled_in_place, point, left, std::bit_cast<int32_t>(side * (-0.75f * (spread() - 0.9f))));
            frame.call(scale_by, velocity, spread());
            const int32_t used = MEM_W(next_spread, record);
            MEM_W(next_spread, record) = used < spreads - 1 ? used + 1 : 0;
            frame.call(vec3_add_scaled_in_place, velocity, car.at(world_velocity), 0.5f);
            store_float(rdram, point, 8, load_float(rdram, point, 8) - 0.2f);
            frame.call(smoke_add_puff, int32_t(MEM_W(smoke, record)), point, strength, velocity, int(ground == 0),
                int32_t(MEM_W(light_colour, record)));
        }
    }
    for (int i = 0; i < wheels; ++i) frame.call(tire_mark_update_wheel, wheel(i));
}
