#include "game_career_object.h"
#include "game_drivers.h"
#include "game_netplay.h"
#include "guest_globals.h"

extern "C" {
void driver_is_car_beside(uint8_t*, recomp_context*); // side, way to a car: whether that car is beside, in v0
void vec2_subtract(uint8_t*, recomp_context*); // out, a, b: 2D difference
void vec2_dot(uint8_t*, recomp_context*); // a, b: 2D dot product, f0
void vec2_normalize_in_place(uint8_t*, recomp_context*); // 2D vector: normalize
void vec2_normalize(uint8_t*, recomp_context*); // out, 2D vector: normalized
void vec2_length_squared(uint8_t*, recomp_context*); // 2D vector: length squared, f0
void vec2_turn_left(uint8_t*, recomp_context*); // out, 2D vector: turn left
void wdc_length2(uint8_t*, recomp_context*);   // 2D vector: length, f0
}

// What a computer driver does about the cars around it: brake behind one,
// overtake it, and stay clear of the cars beside. Game thread, called from
// src/game_drivers.cpp once per simulation sample.
namespace {
using namespace wdc::driver;
using wdc::guest::Frame;

// What driver_react_to_car_ahead answers. 1 and 3 do not occur.
enum Traffic : int32_t { LiftOff = 0, BrakeNow = 2, PassIt = 4, Clear = 5 };

constexpr float slowest = 0.0005f; // keeps divisions finite

void turn_around(uint8_t* rdram, gpr vector) {
    for (int axis = 0; axis < point_bytes; axis += 4) store_float(rdram, vector, axis, -load_float(rdram, vector, axis));
}
bool is_human(uint8_t* rdram, int32_t number) {
    if (wdc::netrace::race.active) return wdc::netrace::person(number);
    return number < int32_t(MEM_W(wdc::career::RaceSetup::humans, globals::next_race));
}

struct Observer {
    uint8_t* rdram;
    const Frame& frame;
    gpr car;
    gpr other_direction, side, other_heading, way, near_way, heading; // [2] each

    float real(gpr of_car, int field) const { return load_float(rdram, of_car, field); }
    void look_at(gpr out, gpr other) const {
        frame.call(vec2_subtract, out, ADD32(other, Car::position), ADD32(car, Car::position));
    }
    bool beside() const { return frame.call(driver_is_car_beside, side, way) != 0; }
    void steer_from(float to_left) const { store_float(rdram, car, steering, to_left > 0.0f ? 1.0f : -1.0f); }

    // The number of the nearest car within 60 degrees of straight ahead that
    // is slower and on the same level, or its own number.
    int32_t find_ahead() const {
        int32_t ahead = MEM_W(car_number, car);
        float shortest = 1e10f; // squared
        frame.call(vec2_normalize, heading, ADD32(car, Car::forward));
        for (int32_t i = 0; i < int32_t(globals::race_car_count(rdram)); ++i) {
            const gpr other = wdc::car::object(i);
            if (other == car || !(real(other, Car::speed) + 0.1f < real(car, Car::speed))) continue;
            if (!(absolute(real(other, Car::position + Vec3::z) - real(car, Car::position + Vec3::z)) < 3.0f)) continue;
            look_at(way, other);
            frame.call(vec2_normalize_in_place, way);
            frame.call(vec2_normalize, heading, ADD32(car, Car::forward));
            if (!(frame.call_float(vec2_dot, heading, way) > 0.5f)) continue;
            look_at(near_way, other);
            const float squared = frame.call_float(vec2_length_squared, near_way);
            if (squared < shortest) {
                shortest = squared;
                ahead = MEM_W(car_number, other);
            }
        }
        return ahead;
    }

    // Goes to the side of the car ahead that it is on already. When a car is
    // beside there it tries the other side, and gives up when both are taken.
    Traffic choose_side(int32_t ahead, bool ahead_is_left) const {
        MEM_W(swerve, car) = ahead_is_left ? 1 : -1;
        if (ahead_is_left) turn_around(rdram, side);
        for (int32_t i = 0; i < int32_t(globals::race_car_count(rdram)); ++i) {
            const gpr other = wdc::car::object(i);
            if (MEM_W(car_number, other) == ahead || other == car) continue;
            look_at(way, other);
            if (!beside()) continue;
            turn_around(rdram, side);
            MEM_W(swerve, car) = MEM_W(swerve, car) == 1 ? -1 : 1;
            if (beside()) {
                MEM_W(swerve, car) = 0;
                return is_human(rdram, ahead) ? BrakeNow : LiftOff;
            }
        }
        return PassIt;
    }

    Traffic run() const {
        const int32_t ahead = find_ahead();
        const auto clear = [&] {
            MEM_W(swerve, car) = 0;
            return Clear;
        };
        if (MEM_W(car_number, car) == ahead) return clear();
        wdc_require_guest_index(ahead, cars);
        const gpr other = wdc::car::object(ahead);
        look_at(way, other);
        frame.call(vec2_turn_left, side, ADD32(car, Car::world_velocity));
        frame.call(vec2_normalize_in_place, side);
        const float to_left = frame.call_float(vec2_dot, side, way);
        frame.call(vec2_normalize, other_heading, ADD32(other, Car::forward));
        const float alignment = frame.call_float(vec2_dot, heading, other_heading);
        // A car across the road is wider than one that goes the same way.
        const float in_the_way = 4.5f - absolute(alignment) * 1.5f;
        if (beside() && real(car, Car::speed) - real(other, Car::speed) < 0.0f) {
            steer_from(to_left);
            return LiftOff;
        }
        if (!(absolute(to_left) < in_the_way)) return clear();

        frame.call(vec2_normalize, other_direction, way);
        const float apart = frame.call_float(wdc_length2, way);
        // It is careful behind a person.
        if (is_human(rdram, ahead) && apart < 13.0f && absolute(to_left) < 3.0f) {
            if (beside()) steer_from(to_left);
            else store_float(rdram, car, steering, 0.0f);
            return apart > 9.0f ? LiftOff : BrakeNow;
        }
        if (!(apart < 11.5f)) {
            const float closing = absolute(real(car, Car::speed) - real(other, Car::speed));
            const float seconds = apart / (closing < slowest ? slowest : closing);
            if (!(seconds < 2.5f)) return clear();
        }
        return choose_side(ahead, to_left > 0.0f);
    }
};
}

// driver_react_to_car_ahead(car): how the driver deals with the slower car ahead, in
// v0: 0 lift off, 2 brake, 4 pass it on the side now in `swerve`, 5 nobody is
// in the way. The steering set here never takes effect: the caller always
// replaces it.
extern "C" void driver_react_to_car_ahead(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    wdc_require_guest_range(car, wdc::car::car_bytes, 4);
    const Frame frame(rdram, ctx, 0x90);
    ctx->r2 = Observer{rdram, frame, car, frame.local(0x3C), frame.local(0x50), frame.local(0x48),
        frame.local(0x64), frame.local(0x6C), frame.local(0x74)}.run();
}

// driver_check_way_to_line(car): whether no car is beside it on the way back to the
// racing line, in v0.
extern "C" void driver_check_way_to_line(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    wdc_require_guest_range(car, wdc::car::car_bytes, 4);
    const Frame frame(rdram, ctx, 0x38);
    const gpr way = frame.local(0x24), side = frame.local(0x2C);
    frame.call(vec2_normalize, side, ADD32(car, Car::left));
    if (load_float(rdram, car, offset) < 0.0f) turn_around(rdram, side);
    for (int32_t i = 0; i < int32_t(globals::race_car_count(rdram)); ++i) {
        const gpr other = wdc::car::object(i);
        if (other == car) continue;
        frame.call(vec2_subtract, way, ADD32(other, Car::position), ADD32(car, Car::position));
        if (frame.call(driver_is_car_beside, side, way) != 0) {
            ctx->r2 = 0;
            return;
        }
    }
    ctx->r2 = 1;
}

// driver_is_car_beside(side, way): whether something `way` metres off is beside,
// in v0: less than 11 m away, within 63 degrees of the unit vector `side`, and
// less than 3.5 m out to that side.
extern "C" void driver_is_car_beside(uint8_t* rdram, recomp_context* ctx) {
    const gpr side = ctx->r4, way = ctx->r5;
    wdc_require_guest_range(side, 8, 4);
    wdc_require_guest_range(way, 8, 4);
    const Frame frame(rdram, ctx, 0x38);
    const gpr direction = frame.local(0x24);
    const float apart = frame.call_float(wdc_length2, way);
    frame.call(vec2_normalize, direction, way);
    const float alignment = frame.call_float(vec2_dot, side, direction);
    ctx->r2 = apart < 11.0f && 0.4472f < alignment && apart < 3.5f / alignment;
}
