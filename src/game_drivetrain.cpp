#include "car_dynamics.h"
#include "game_car.h"
#include "game_driving.h"
#include "game_netplay.h"
#include "guest_memory.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "race_rules.h"

extern "C" {
void stick_dead_zone_and_curve(uint8_t*, recomp_context*); // record, steering: smoothed steering
void gearbox_select_gear(uint8_t*, recomp_context*); // drive, record: gear selection
void steering_update_angle(uint8_t*, recomp_context*); // drive, steering, brake action
void engine_update_speed_and_torque(uint8_t*, recomp_context*); // f12 wheel speed, drive, gear, throttle: torque
}

// drivetrain_apply_human_input(unused, record, car): a human car's steering, engine torque
// and brakes for one simulation sample. `drive` is the car's sub-object of
// src/car_dynamics.h; wheel arrays run front pair, then rear pair. Guest
// simulation thread.
namespace {
using namespace wdc::dynamics;
using layout::Car, layout::PadRecord;

constexpr int right = 4, rear = 2 * 4; // from a left wheel in an array to the right one, and from a front wheel to the rear one

constexpr int32_t action_throttle = 0x10000, action_reverse = 0x20000, action_brake = 0x40000;
constexpr int32_t action_boost = 0x100000;

void set_pair(uint8_t* rdram, gpr drive, int offset, float value) {
    store_float(rdram, drive, offset, value);
    store_float(rdram, drive, offset + right, value);
}
}

extern "C" void drivetrain_apply_human_input(uint8_t* rdram, recomp_context* ctx) {
    const gpr record = ctx->r5, car = ctx->r6, drive = ADD32(car, in_car_record);
    wdc_require_guest_range(record, PadRecord::bytes, 4);
    wdc_require_guest_range(car, wdc::car::car_bytes, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0x20);
    const auto actions = [&] { return int32_t(MEM_W(PadRecord::actions, record)); };
    const auto current_gear = [&] { return int32_t(MEM_W(gear, drive)); };
    const auto rear_speed = [&] { return (load_float(rdram, drive, wheel_speed + rear + right) + load_float(rdram, drive, wheel_speed + rear)) * 0.5f; };
    const auto torque = [&](float throttle) {
        return frame.call_float(engine_update_speed_and_torque, rear_speed(), drive, current_gear(), throttle);
    };

    frame.call(gearbox_select_gear, drive, record);
    store_float(rdram, drive, wall_impact, 0.0f);
    float steering = frame.call_float(stick_dead_zone_and_curve, record, int32_t(MEM_W(PadRecord::steering, record)));
    if (const auto* tuning = wdc::race_rules::tuning(rdram, drive)) steering = wdc::assists::steer(*tuning, steering);
    if (car == wdc::car::object(wdc::netrace::race.own)) {
        wdc::race_rules::abs_active.store(false, std::memory_order_relaxed);
        wdc::race_rules::traction_active.store(false, std::memory_order_relaxed);
    }
    const int32_t braking = actions() & action_brake;
    store_float(rdram, record, PadRecord::steering, steering);
    frame.call(steering_update_angle, drive, steering, braking);
    set_pair(rdram, drive, drive_torque, 0.0f);

    // Holding reverse in a forward gear cuts the engine until gear 0.
    if ((actions() & action_throttle) && (current_gear() == 0 || !(actions() & action_reverse))) {
        float engine_torque = torque(wdc::driving::throttle(rdram, record, 1.0f));
        const gpr first = wdc::car::object(0), second = wdc::car::object(1);
        if (globals::boost_enabled(rdram) != 0 && car == first && !(MEM_BU(gearbox_flags, drive) & 1) && (actions() & action_boost))
            engine_torque *= 1.5f;
        if (globals::next_race_kind(rdram) == 4 && globals::next_race_catch_up(rdram) != 0) {
            const gpr other = car == first ? second : first;
            if (25.0f < load_float(rdram, other, Car::distance) - load_float(rdram, car, Car::distance))
                engine_torque *= globals::catch_up_torque(rdram);
        }
        if ((actions() & action_reverse) && current_gear() == 0) engine_torque = -engine_torque;
        set_pair(rdram, drive, drive_torque + rear, engine_torque * 0.5f);
    } else {
        torque(0.0f);
        set_pair(rdram, drive, drive_torque + rear, 0.0f);
    }

    if (actions() & action_brake) {
        const auto larger = [&](int one, int other) {
            const float a = load_float(rdram, drive, one), b = load_float(rdram, drive, other);
            return a < b ? b : a;
        };
        float front_torque = larger(grip_force + right, grip_force) * load_float(rdram, drive, front_brake);
        float rear_torque = larger(grip_force + rear + right, grip_force + rear) * load_float(rdram, drive, rear_brake);
        wdc::driving::scale_brakes(rdram, record, front_torque, rear_torque);
        set_pair(rdram, drive, brake_torque, front_torque);
        set_pair(rdram, drive, brake_torque + rear, rear_torque);
        return;
    }
    set_pair(rdram, drive, brake_torque, 20.0f); // rolling resistance
    float drag_torque = 0.0f;
    if (load_float(rdram, drive, drive_torque + rear) == 0.0f) {
        const float axle_ratio = load_float(rdram, drive, final_ratio);
        const float box_ratio = load_float(rdram, ADD32(drive, current_gear() * 4), gear_ratio);
        const float revolutions = box_ratio * (rear_speed() * axle_ratio);
        drag_torque = (0.0f < revolutions ? revolutions : -revolutions) * globals::engine_braking(rdram);
        drag_torque *= axle_ratio * box_ratio;
    }
    set_pair(rdram, drive, brake_torque + rear, drag_torque);
}
