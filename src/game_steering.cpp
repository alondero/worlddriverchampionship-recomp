#include "car_dynamics.h"
#include "guest_memory.h"
#include "guest_globals.h"
#include "race_rules.h"

extern "C" void math_arc_cosine(uint8_t*, recomp_context*);

namespace {
using namespace wdc::dynamics;
constexpr float miles_per_hour = 2.236936f;
constexpr float most_lock = 0.5f;
}

// math_arc_cosine(f12 cosine): the angle in radians, one binary digit of
// angle/pi at a time. cos 2a = 2 cos^2 a - 1 doubles the angle, and its sign
// says whether the next digit is set.
extern "C" void math_arc_cosine(uint8_t*, recomp_context* ctx) {
    constexpr float pi = 3.1415927f;
    float value = ctx->f12.fl;
    if (magnitude(value) < 1e-5f) { ctx->f0.fl = 1.5707963f; return; }
    if (value == 1.0f) { ctx->f0.fl = 0.0f; return; }
    if (value == -1.0f) { ctx->f0.fl = pi; return; }
    float turns = 0.0f, digit = 1.0f;
    for (int i = 0; i < 26; ++i) {
        digit *= 0.5f;
        if (value < 0.0f) {
            turns += digit;
            value = 1.0f - 2.0f * (value * value);
        } else {
            value = 2.0f * (value * value) - 1.0f;
        }
    }
    ctx->f0.fl = pi * turns;
}

// steering_update_angle(car, steering -1..1, braking): the front wheels' angle.
// The available lock falls with speed and grows by half under braking. Turning
// into a slide may use half the slide angle instead when that is more.
extern "C" void steering_update_angle(uint8_t* rdram, recomp_context* ctx) {
    const gpr at = ctx->r4;
    const float steering = std::bit_cast<float>(int32_t(ctx->r5));
    const bool braking = int32_t(ctx->r6) != 0;
    wdc_require_guest_range(at, object_bytes, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0x58);
    const Reals car(rdram, at), moving(rdram, frame.local(0x44)), heading(rdram, frame.local(0x38));
    frame.call(to_car, moving.at(0), car.at(velocity), car.at(rotation));
    frame.call(normalized, heading.at(0), moving.at(0));

    const float speed = moving[0] * miles_per_hour;
    float lock;
    if (speed < 0.0f) lock = most_lock;
    else if (speed >= 140.0f) lock = 0.045f;
    else {
        // NaN fails every comparison and has no integer value. It takes the first
        // row, and the result is NaN whatever the row.
        const int32_t row = speed > 0.0f ? int32_t(speed * 0.1f) : 0;
        const Reals table(rdram, ADD32(globals::steering_lock_by_speed, row * 4));
        const float low = table[0];
        lock = (table[4] - low) * ((speed - float(row) * 10.0f) * 0.1f) + low;
    }
    const auto* tuning = wdc::race_rules::tuning(rdram, at);
    if (tuning) lock = wdc::assists::lock(*tuning, lock, most_lock);
    lock *= car[steering_lock];
    if (braking) lock *= 1.5f;

    float slide = frame.call_float(math_arc_cosine, float(heading[0]));
    if (moving[4] < 0.0f) slide = -slide;
    const bool rightwards = steering > 0.0f;
    float angle = rightwards ? -lock : lock;
    const float into_slide = slide * (tuning ? wdc::assists::countersteer(*tuning) : 0.5f);
    if (slide > 0.0f && !rightwards) {
        if (lock < into_slide) angle = into_slide;
        if (!(angle < most_lock)) angle = most_lock;
    } else if (!(slide > 0.0f) && rightwards) {
        if (into_slide < -lock) angle = into_slide;
        if (!(angle > -most_lock)) angle = -most_lock;
    }
    car[steer_angle] = angle * magnitude(steering);
}
