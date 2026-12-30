#include "car_dynamics.h"
#include "guest_layouts.h"
#include "guest_memory.h"

extern "C" {
void input_take_press(uint8_t*, recomp_context*); // pad, buttons: takes a press, 0 when there is none
void engine_limit_revs(uint8_t*, recomp_context*);
}

// Engine and gearbox. Speeds are radians/second; the driven wheels are the
// rear pair.
namespace {
using namespace wdc::dynamics;
constexpr float idle = 83.7758f, launch = 628.31854f, limiter = 1256.6371f; // 800, 6000 and 12000 rpm
constexpr int rear_right_speed = wheel_speed + 3 * 4, rear_left_speed = wheel_speed + 2 * 4;
constexpr int32_t button_reverse = 0x20000, button_shift_up = 0x100000, button_shift_down = 0x200000;

float driven_speed(const Reals& car) { return (car[rear_right_speed] + car[rear_left_speed]) * 0.5f; }

// Coefficients of the engine's torque by its speed.
constexpr int torque_at_rest = torque_curve, torque_slope = torque_curve + 4, torque_bend = torque_curve + 8;
// Torque at full throttle: a parabola through the car's peak power.
float full_torque(const Reals& car, float speed) {
    return car[torque_bend] * speed * speed + (car[torque_at_rest] + car[torque_slope] * speed);
}
}

// engine_limit_revs(car): holds the driven wheels at the rev limiter.
extern "C" void engine_limit_revs(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, object_bytes, 4);
    const Reals car(rdram, ctx->r4);
    const float final_drive = car[final_ratio], speed = driven_speed(car);
    const int32_t selected = MEM_W(gear, ctx->r4);
    wdc_require_guest_index(int64_t(selected) + 1, gear_slots);
    const float ratio = car[gear_ratio + selected * 4];
    if (!(limiter < magnitude(ratio * (speed * final_drive)))) return;
    const float limited = limiter / (ratio * final_drive);
    const float held = sign(speed) * (limited < 0.0f ? -limited : limited);
    car[rear_right_speed] = held;
    car[rear_left_speed] = held;
}

// gearbox_select_gear(car, pad): shifts by button or by speed. `pad` is a
// PadRecord, 0 for a computer driver. Neutral, and first gear while
// reverse is held, are left alone.
extern "C" void gearbox_select_gear(uint8_t* rdram, recomp_context* ctx) {
    const gpr at = ctx->r4, pad = ctx->r5;
    wdc_require_guest_range(at, object_bytes, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0x18);
    if (pad != 0) wdc_require_guest_range(pad, 4, 4);
    wdc_require_guest_index(int64_t(int32_t(MEM_W(gear, at))) + 1, gear_slots);
    const Reals car(rdram, at);
    const auto selected = [&] { return int32_t(MEM_W(gear, at)); };
    const auto highest = [&] { return car[gear_count] - 1.0f; };

    car[scrape] = 0.0f;
    if (selected() == -1) return;
    if (pad != 0 && (MEM_W(layout::PadRecord::actions, pad) & button_reverse) && selected() == 0) return;
    if (MEM_BU(gearbox_flags, at) & 1) {
        if (frame.call(input_take_press, pad, button_shift_up) != 0 && float(selected()) < highest())
            MEM_W(gear, at) = selected() + 1;
        if (frame.call(input_take_press, pad, button_shift_down) != 0 && selected() > 0)
            MEM_W(gear, at) = selected() - 1;
    } else {
        const float speed = driven_speed(car);
        if (float(selected()) < highest() && car[shift_speed + selected() * 4] * 1.05f < speed)
            MEM_W(gear, at) = selected() + 1;
        if (selected() > 0 && speed < car[shift_speed + (selected() - 1) * 4] * 0.8f)
            MEM_W(gear, at) = selected() - 1;
    }
    frame.call(engine_limit_revs, at);
}

// engine_update_speed_and_torque(f12 wheel speed, car, gear, throttle 0..1): advances the
// engine speed and returns the torque at the driven wheels.
extern "C" void engine_update_speed_and_torque(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r5, object_bytes, 4);
    const Reals car(rdram, ctx->r5);
    const float wheel = ctx->f12.fl;
    const int32_t selected = int32_t(ctx->r6);
    const float throttle = std::bit_cast<float>(int32_t(ctx->r7));

    if (selected == -1) { // neutral: the engine revs against its own friction
        float speed = car[engine_speed];
        if (speed < idle) speed = idle;
        speed += (throttle * full_torque(car, speed) - 120.0f) / 7.5f;
        if (speed < idle) speed = idle;
        if (limiter < speed) speed = limiter;
        car[engine_speed] = speed;
        ctx->f0.fl = 0.0f;
        return;
    }

    wdc_require_guest_index(selected, gear_slots - 1);
    const float ratio = car[gear_ratio + selected * 4];
    float speed = magnitude(ratio * (wheel * car[final_ratio]));
    if (speed < idle) { // the clutch slips: revs follow the throttle, torque as at 6000 rpm
        float slip = idle / car[engine_speed] * 1.03f;
        if (1.1f < slip) slip = 1.0f;
        speed = idle / slip * throttle;
        if (limiter < speed) speed = limiter;
        if (speed < idle) speed = idle;
        car[engine_speed] = speed;
        if (speed < launch) speed = launch;
    } else {
        car[engine_speed] = speed;
    }
    ctx->f0.fl = throttle * (full_torque(car, speed) * (car[final_ratio] * ratio));
}
