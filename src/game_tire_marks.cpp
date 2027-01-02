#include "car_dynamics.h"
#include "game_car.h"
#include "game_netplay.h"
#include "game_vfx.h"
#include "guest_memory.h"
#include "guest_globals.h"
#include "guest_layouts.h"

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
using layout::Car, layout::PuffLook, layout::Puffs, layout::Smoke, layout::Vec3, layout::Wheel;
constexpr int spreads = 7;
constexpr int point_bytes = 6;                   // s16[3], of a puff's place and velocity
constexpr int forward_speed = Car::car_velocity + Vec3::x;
}

// tire_smoke_move(smoke, position): ages a car's puffs by one sample. They
// slow down, grow, drift up, and vanish after 32 samples or when they are too
// far from the origin, which follows the car.
extern "C" void tire_smoke_move(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Smoke::bytes, 4);
    wdc_require_guest_range(ctx->r5, Vec3::bytes, 4);
    const gpr smoke = ctx->r4, position = ctx->r5;
    int32_t shift[3];
    for (int axis = 0; axis < 3; ++axis) {
        const int32_t now = TRUNC_W_S(load_float(rdram, position, axis * 4) * 65536.0f) & -0x200;
        shift[axis] = int32_t(uint32_t(MEM_W(Smoke::origin + axis * 4, smoke)) - uint32_t(now)) >> 9;
        MEM_W(Smoke::origin + axis * 4, smoke) = now;
    }
    if (MEM_W(Smoke::puff_count, smoke) == 0) return;
    const gpr buffer = MEM_W(Smoke::puffs, smoke), velocity = MEM_W(Smoke::velocities, smoke);
    wdc_require_guest_range(buffer, Puffs::bytes, 4);
    const gpr points = MEM_W(Puffs::points, buffer), looks = MEM_W(Puffs::looks, buffer);
    const int32_t capacity = MEM_W(Puffs::capacity, buffer);
    if (capacity > 0) {
        wdc_require_guest_array(points, capacity, point_bytes, 2);
        wdc_require_guest_array(velocity, capacity, point_bytes, 2);
        wdc_require_guest_array(looks, capacity, PuffLook::bytes, 2);
    }
    for (int32_t i = 0; i < capacity; ++i) {
        const gpr point = ADD32(points, i * point_bytes), motion = ADD32(velocity, i * point_bytes), look = ADD32(looks, i * PuffLook::bytes);
        if (MEM_H(PuffLook::size, look) == 0) continue;
        const auto advance = [&] {
            const uint8_t age = MEM_BU(PuffLook::age, look) + 1;
            MEM_B(PuffLook::age, look) = age;
            if ((age & 0x1F) == 0) return false;
            for (int axis = 0; axis < 3; ++axis) {
                const int32_t moved = (MEM_H(axis * 2, motion) >> 2) + MEM_H(axis * 2, point) + shift[axis];
                if (axis < 2 && (moved >= 0x4000 || moved < -0x4000)) return false;
                MEM_H(axis * 2, point) = moved;
            }
            return true;
        };
        if (!advance()) {
            MEM_H(PuffLook::size, look) = 0;
            MEM_W(Smoke::puff_count, smoke) = MEM_W(Smoke::puff_count, smoke) - 1;
            continue;
        }
        MEM_H(PuffLook::size, look) = MEM_H(PuffLook::size, look) + (MEM_BU(PuffLook::age, look) < 0x20 ? 4 : 3);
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
    wdc_require_guest_range(ctx->r4, Wheel::bytes, 4);
    wdc_require_guest_range(MEM_W(Wheel::car, ctx->r4), wdc::car::car_bytes, 4);
    const gpr wheel = ctx->r4, car = MEM_W(Wheel::car, wheel);
    const Reals body(rdram, car);
    const Frame frame(rdram, ctx, 0x70);
    if (MEM_W(Car::ground, car) == 0) return;
    const int number = int32_t(uint32_t(wheel) - uint32_t(car) - Car::wheels) / Wheel::bytes;
    const int ground = surface(rdram, ADD32(car, in_car_record), number);
    int32_t strength = MEM_W(Wheel::slide_strength, wheel);
    if (ground == 1 && globals::race_track_number(rdram) == 0) {
        // On this surface of the first course every moving wheel leaves a trace.
        strength >>= 2;
        if (0.05f < (body[forward_speed] < 0.0f ? -body[forward_speed] : float(body[forward_speed]))) strength += 8;
    } else if (ground == 4) {
        strength = 0;
    }

    const gpr left = ADD32(wheel, Wheel::left_edge), right = ADD32(wheel, Wheel::right_edge), before = ADD32(wheel, Wheel::old_edges);
    if (strength == 0 && MEM_W(Wheel::mark_strength, wheel) == 0) {
        if (MEM_W(Wheel::mark_strip, wheel) != 0)
            MEM_W(Wheel::mark_strip, wheel) = frame.call(tire_mark_end_or_keep, right, int32_t(MEM_W(Wheel::mark_strip, wheel)));
        MEM_W(Wheel::lengthen_left, wheel) = 0;
        MEM_W(Wheel::mark_strength, wheel) = strength;
        return;
    }

    const gpr contact = frame.local(0x58), across = frame.local(0x4C), along = frame.local(0x40);
    frame.call(vec3_add_scaled, contact, ADD32(wheel, Wheel::position), body.at(Car::ground_normal), -float(body[Car::drawn_wheel_radius]));
    if (MEM_W(Wheel::mark_strength, wheel) != 0) {
        frame.call(vec3_midpoint, along, right, left);
        frame.call(subtract, along, contact, along);
    } else {
        frame.call(body[forward_speed] < 0.0f ? vec3_negate : copy, along, body.at(Car::forward));
    }
    frame.call(cross, across, body.at(Car::ground_normal), along);
    const float length = frame.call_float(wdc_length3, across);
    if (length > 0.000009953976f) frame.call(scale_by, across, 0.11f / length);
    else frame.call(scale, across, body.at(Car::left), 0.11f);
    frame.call(copy, before, right);
    frame.call(copy, ADD32(before, Vec3::bytes), left);
    frame.call(subtract, right, contact, across);
    frame.call(add, left, contact, across);

    const int32_t old_strength = MEM_W(Wheel::mark_strength, wheel);
    if (old_strength == 0) {
        strength = (strength >> 2) + 1; // fades in
    } else {
        const bool lengthen = MEM_W(Wheel::lengthen_left, wheel) != 0;
#ifndef WDC_ORACLE
        if (auto* effects = wdc::vfx::listening()) effects->marked(rdram, wheel, lengthen, strength, old_strength, ground);
#endif
        MEM_W(Wheel::mark_strip, wheel) = frame.call(lengthen ? tire_marks_lengthen : tire_marks_add, before,
            int32_t(MEM_W(Wheel::mark_strip, wheel)), strength, old_strength, ground);
        MEM_W(Wheel::lengthen_left, wheel) = lengthen ? MEM_W(Wheel::lengthen_left, wheel) - 1 : 5;
    }
    MEM_W(Wheel::mark_strength, wheel) = strength;
}

// tire_update_marks_and_smoke(car): the marks of its wheels, and a puff from each that
// slides hard. Speed thins the smoke. A computer's car never marks the road
// with its front wheels, nor, once under way, with its rear wheels unless it is
// within 160 m and two places on the road of the first car, or online of the
// player's own.
extern "C" void tire_update_marks_and_smoke(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    const gpr record = ctx->r4;
    const Reals car(rdram, record);
    const Frame frame(rdram, ctx, 0xB0);
    const auto wheel = [&](int index) { return car.at(Car::wheels + index * Wheel::bytes); };
    if (MEM_W(Car::computer_drives, record) != 0) {
        MEM_W(Wheel::slide_strength, wheel(0)) = 0;
        MEM_W(Wheel::slide_strength, wheel(1)) = 0;
        const auto far = [&] {
            const gpr first = wdc::car::object(wdc::netrace::race.own);
            const int32_t ahead = MEM_W(Car::road_order, first) - MEM_W(Car::road_order, record);
            return ahead >= 3 || ahead < -1 ||
                frame.call_float(vec3_distance_squared, car.at(Car::position), ADD32(first, Car::position)) > 25600.0f;
        };
        if (car[Car::race_time] > 6.0f && far()) {
            MEM_W(Wheel::slide_strength, wheel(2)) = 0;
            MEM_W(Wheel::slide_strength, wheel(3)) = 0;
        }
    }
    if (MEM_W(Car::smoke, record) != 0) {
        const int32_t thinned = car[Car::speed] > 1.0f ? TRUNC_W_S(2.0f * (car[Car::speed] - 1.0f)) : 0;
        const gpr velocity = frame.local(0x84), point = frame.local(0x90), left = car.at(Car::left);
        for (int i = 0; i < wheels; ++i) {
            const int ground = surface(rdram, car.at(in_car_record), i);
            if (ground == 1) continue;
            const int32_t strength = MEM_W(Wheel::slide_strength, wheel(i)) - thinned;
            if (strength < 0x31) continue;
            const gpr hub = ADD32(wheel(i), Wheel::position);
            wdc_require_guest_index(int32_t(MEM_W(Car::next_spread, record)), spreads);
            const auto spread = [&] { return load_float(rdram, globals::tire_mark_puff_spread, int32_t(MEM_W(Car::next_spread, record)) * 4); };
            frame.call(vec3_direction_between, velocity, car.at(Car::position), hub);
            frame.call(copy, point, hub);
            const float side = frame.call_float(dot, left, velocity);
            frame.call(vec3_add_scaled_in_place, point, left, std::bit_cast<int32_t>(side * (-0.75f * (spread() - 0.9f))));
            frame.call(scale_by, velocity, spread());
            const int32_t used = MEM_W(Car::next_spread, record);
            MEM_W(Car::next_spread, record) = used < spreads - 1 ? used + 1 : 0;
            frame.call(vec3_add_scaled_in_place, velocity, car.at(Car::world_velocity), 0.5f);
            store_float(rdram, point, Vec3::z, load_float(rdram, point, Vec3::z) - 0.2f);
            frame.call(smoke_add_puff, int32_t(MEM_W(Car::smoke, record)), point, strength, velocity, int(ground == 0),
                int32_t(MEM_W(Car::light, record)));
        }
    }
    for (int i = 0; i < wheels; ++i) frame.call(tire_mark_update_wheel, wheel(i));
}
