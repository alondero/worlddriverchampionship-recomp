#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

// The driving aids and the handling of cars that a person drives. The settings
// choose a Tuning; a race takes it over when it loads (src/race_rules.h), so a
// recording of the pads always plays back with the one it was made with. With
// the stock Tuning no hook does anything, and the physics are the ROM's.
//
// SI units and radians. The functions below are pure: they take what the caller
// read from the car and return a value. None of them keeps or writes guest memory.
namespace wdc::assists {
enum class Level : uint8_t { Off, Low, High };
enum class Handling : uint8_t {
    Authentic, // the ROM's
    Balanced,  // a sliding tyre keeps some of its hold to the side
};

struct Tuning {
    Level abs = Level::Off, traction = Level::Off, stability = Level::Off;
    Handling handling = Handling::Authentic;
    float linearity = 1.0f;         // 1 to 2.5: power of the steering, 1 as the ROM
    float speed_sensitivity = 1.0f; // 0.7 to 1.3: power of the lock's loss with speed
    bool operator==(const Tuning&) const = default;
    bool stock() const { return *this == Tuning{}; }
};
inline constexpr float least_linearity = 1.0f, most_linearity = 2.5f;
inline constexpr float least_sensitivity = 0.7f, most_sensitivity = 1.3f;

inline Tuning normalize(Tuning t) {
    const auto level = [](Level value) { return value > Level::High ? Level::Off : value; };
    const auto real = [](float value, float low, float high) { return std::isfinite(value) ? std::clamp(value, low, high) : 1.0f; };
    t.abs = level(t.abs);
    t.traction = level(t.traction);
    t.stability = level(t.stability);
    if (t.handling > Handling::Balanced) t.handling = Handling::Authentic;
    t.linearity = real(t.linearity, least_linearity, most_linearity);
    t.speed_sensitivity = real(t.speed_sensitivity, least_sensitivity, most_sensitivity);
    return t;
}

// The steering that a person asks for, -1 to 1, after the dead zone. 0, 1 and
// -1 stay. Rounded, so that every system's powf gives a replay the same value.
inline float steer(const Tuning& t, float steering) {
    if (t.linearity == 1.0f || !std::isfinite(steering)) return steering;
    const float size = std::min(std::fabs(steering), 1.0f);
    return std::copysign(std::round(std::pow(size, t.linearity) * 4096.0f) / 4096.0f, steering);
}

// The steering lock at a speed. `most` is the lock at rest.
inline float lock(const Tuning& t, float value, float most) {
    if (t.speed_sensitivity == 1.0f || !(value > 0.0f) || !(value < most)) return value;
    return most * (std::round(std::pow(value / most, t.speed_sensitivity) * 4096.0f) / 4096.0f);
}

// How much of the slide's angle the front wheels may follow when the driver
// steers into it. Half in the ROM.
inline float countersteer(const Tuning& t) {
    return t.stability == Level::High ? 0.8f : t.stability == Level::Low ? 0.65f : 0.5f;
}

// The slip ratio that ABS holds a braked wheel to. The ROM's tyre brakes harder
// the more it slips, up to a locked wheel, so holding it alone would only make
// the way to a stop longer. A braked tyre with ABS therefore reaches the ROM's
// force of a locked wheel at this slip (brake_grip), never more. Towards
// walking pace both fade out, and the brakes may hold the wheels.
inline float brake_slip(Level level, float ground_speed) {
    const float held = level == Level::High ? 0.12f : level == Level::Low ? 0.22f : 1.0f;
    constexpr float none = 2.0f, full = 8.0f; // m/s
    const float faded = std::clamp((full - std::fabs(ground_speed)) / (full - none), 0.0f, 1.0f);
    return held + (1.0f - held) * faded;
}
// The slip that decides how hard a braked tyre works.
inline float brake_grip(const Tuning& t, float slip, float ground_speed) {
    if (t.abs == Level::Off || !(slip < 0.0f) || slip <= -1.0f) return slip;
    return std::max(slip / brake_slip(t.abs, ground_speed), -1.0f);
}
// The slip that decides how that force divides between braking and holding the
// car to the side. The ROM divides it by the slip itself, so a locked wheel
// cannot steer. One held by ABS steers better, but keeps most of its force for the
// brakes: with its true slip it would turn the car in so hard that it spins.
inline float brake_direction(float slip, float worked) { return worked < 0.0f ? std::min(slip, worked * 0.8f) : slip; }

// The longitudinal demand on a driven tyre, in the terms of tire_force (3 is
// all that it can give), that traction control allows. A tyre that also holds
// the car to the side gets less, so a straight start loses next to nothing.
inline float drive_demand(Level level, float side_demand) {
    const bool high = level == Level::High;
    return (high ? 1.0f : 1.4f) / (1.0f + std::fabs(side_demand) * (high ? 1.5f : 0.8f));
}

inline constexpr float slowest_traction = 4.0f;  // m/s; the least speed that slip is measured against
inline constexpr float correction_seconds = 1.0f / 40.0f; // several of the integrator's steps, so it settles

struct Wheel {
    float ground_speed;  // along the wheel, m/s
    float wheel_speed;   // radians/second
    float radius;
    float drive, brake;  // what the engine and the brake pedal add to the acceleration, radians/second^2
    float slip_per_demand; // slip ratio at which the tyre's longitudinal demand is 1
    float side_demand;
    bool rear = false;
};
struct Trim {
    float acceleration;
    bool abs, traction;
};
// A wheel's acceleration with the brakes or the engine held back. An aid only
// takes away what the driver's pedal adds: it cannot turn a wheel by itself.
inline Trim trim(const Tuning& t, const Wheel& wheel, float acceleration) {
    Trim result{acceleration, false, false};
    if (!(wheel.radius > 0.0f) || !std::isfinite(acceleration)) return result;
    const float forward = wheel.ground_speed < 0.0f ? -1.0f : 1.0f; // everything along the way it rolls
    const float ground = wheel.ground_speed * forward, turning = wheel.wheel_speed * forward;
    if (t.abs != Level::Off && wheel.brake * forward < 0.0f && brake_slip(t.abs, ground) < 1.0f) {
        // The rear wheels, light under braking, are held to half of it, about
        // where the ROM's brakes leave them. More would bring the tail round.
        const float held = ground / wheel.radius * (1.0f - brake_slip(t.abs, ground) * (wheel.rear ? 0.5f : 1.0f));
        const float least = (held - turning) / correction_seconds, now = acceleration * forward;
        if (now < least) {
            const float released = std::min(least, now - wheel.brake * forward);
            result.abs = released > now;
            result.acceleration = released * forward;
        }
    }
    if (t.traction != Level::Off && wheel.drive * forward > 0.0f) {
        const float base = std::max(ground, slowest_traction);
        const float held = base / wheel.radius * (1.0f + wheel.slip_per_demand * drive_demand(t.traction, wheel.side_demand));
        const float most = (held - turning) / correction_seconds, now = result.acceleration * forward;
        if (now > most) {
            const float cut = std::max(most, now - wheel.drive * forward);
            result.traction = cut < now;
            result.acceleration = cut * forward;
        }
    }
    return result;
}

// The moment about the car's upright axis, N m, that holds a car whose tail
// comes round: it slows the turn and brings the nose back towards the way the
// car moves. Nothing until the car slides more than its tyres do at their best.
struct Slide {
    float along, across; // m/s, the car's own axes, across to its left
    float yaw_rate;      // radians/second, to the left
    float yaw_inertia;   // kg m^2
    float weight;        // N
};
inline float yaw_moment(const Tuning& t, const Slide& s) {
    if (t.stability == Level::Off || !(s.along > 5.0f)) return 0.0f;
    const bool high = t.stability == Level::High;
    const float angle = s.across / s.along;                      // where it moves, to the left of the nose
    const float free = high ? 0.10f : 0.17f, past = std::fabs(angle) - free;
    if (!(past > 0.0f)) return 0.0f;
    const float share = std::min(past / free, 1.0f), side = angle < 0.0f ? -1.0f : 1.0f;
    float turn = side * std::min(past, 0.5f) * (high ? 10.0f : 4.0f);
    if (s.yaw_rate * angle < 0.0f) turn -= s.yaw_rate * share * (high ? 6.0f : 3.0f); // it still turns away
    const float limit = s.weight * (high ? 0.7f : 0.4f);         // about what its tyres could do, one metre out
    return std::clamp(turn * s.yaw_inertia, -limit, limit);
}

// The share of the available force that a tyre uses for a demand, -1 to 1 with
// the demand's sign. The ROM's reaches 1 at a demand of 3; this one starts
// alike and reaches it at 4. No force for a demand that is not a number.
inline float balanced_force(float demand) {
    const float size = std::fabs(demand);
    if (std::isnan(demand)) return 0.0f;
    if (size >= 4.0f) return std::copysign(1.0f, demand);
    const float left = 1.0f - size * 0.25f, squared = left * left;
    return std::copysign(1.0f - squared * squared, demand);
}
// The slip ratio that decides which way a sliding tyre pushes. A locked or
// spinning wheel gives up nearly all of its hold to the side in the ROM.
inline float balanced_slip(float slip) {
    constexpr float most = 0.35f;
    return std::clamp(slip, -most, most);
}
}
