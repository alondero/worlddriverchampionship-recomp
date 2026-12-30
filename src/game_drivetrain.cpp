#include "game_car.h"
#include "game_driving.h"
#include "guest_memory.h"

extern "C" {
void stick_dead_zone_and_curve(uint8_t*, recomp_context*); // record, steering: smoothed steering
void gearbox_select_gear(uint8_t*, recomp_context*); // drive, record: gear selection
void steering_update_angle(uint8_t*, recomp_context*); // drive, steering, brake action
void engine_update_speed_and_torque(uint8_t*, recomp_context*); // f12 wheel speed, drive, gear, throttle: torque
}

// drivetrain_apply_human_input(unused, record, car): a human car's steering, engine torque
// and brakes for one simulation sample. `drive` is the car's sub-object at
// +0xBA4; wheel arrays run front pair, then rear pair. All floats are ROM
// units. Guest simulation thread.
namespace {
using wdc::guest::address, wdc::guest::load_float, wdc::guest::store_float;

constexpr int32_t action_throttle = 0x10000, action_reverse = 0x20000, action_brake = 0x40000;
constexpr int32_t action_boost = 0x100000;
constexpr gpr boost_enabled = address(0x80092350); // u32
constexpr gpr race_mode = address(0x800923E4), catch_up = address(0x800923FC); // u32
constexpr gpr catch_up_torque = address(0x8009A6CC); // float32 constants
constexpr gpr engine_braking = address(0x8009A6D0);

void set_pair(uint8_t* rdram, gpr drive, int offset, float value) {
    store_float(rdram, drive, offset, value);
    store_float(rdram, drive, offset + 4, value);
}
}

extern "C" void drivetrain_apply_human_input(uint8_t* rdram, recomp_context* ctx) {
    const gpr record = ctx->r5, car = ctx->r6, drive = ADD32(car, 0xBA4);
    wdc_require_guest_range(record, 0x7C, 4);
    wdc_require_guest_range(car, wdc::car::car_bytes, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0x20);
    const auto actions = [&] { return int32_t(MEM_W(0, record)); };
    const auto gear = [&] { return int32_t(MEM_W(0x240, drive)); };
    const auto rear_speed = [&] { return (load_float(rdram, drive, 0x3C) + load_float(rdram, drive, 0x38)) * 0.5f; };
    const auto torque = [&](float throttle) {
        return frame.call_float(engine_update_speed_and_torque, rear_speed(), drive, gear(), throttle);
    };

    frame.call(gearbox_select_gear, drive, record);
    store_float(rdram, drive, 0x36C, 0.0f);
    const float steering = frame.call_float(stick_dead_zone_and_curve, record, int32_t(MEM_W(0x20, record)));
    const int32_t braking = actions() & action_brake;
    store_float(rdram, record, 0x20, steering);
    frame.call(steering_update_angle, drive, steering, braking);
    set_pair(rdram, drive, 0x214, 0.0f);

    // Holding reverse in a forward gear cuts the engine until gear 0.
    if ((actions() & action_throttle) && (gear() == 0 || !(actions() & action_reverse))) {
        float drive_torque = torque(wdc::driving::throttle(rdram, record, 1.0f));
        const gpr first = wdc::car::object(0), second = wdc::car::object(1);
        if (MEM_W(0, boost_enabled) != 0 && car == first && !(MEM_BU(0xCF8, drive) & 1) && (actions() & action_boost))
            drive_torque *= 1.5f;
        if (MEM_W(0, race_mode) == 4 && MEM_W(0, catch_up) != 0) {
            const gpr other = car == first ? second : first;
            if (25.0f < load_float(rdram, other, 0xA28) - load_float(rdram, car, 0xA28))
                drive_torque *= load_float(rdram, catch_up_torque);
        }
        if ((actions() & action_reverse) && gear() == 0) drive_torque = -drive_torque;
        set_pair(rdram, drive, 0x21C, drive_torque * 0.5f);
    } else {
        torque(0.0f);
        set_pair(rdram, drive, 0x21C, 0.0f);
    }

    if (actions() & action_brake) {
        const auto larger = [&](int left, int right) {
            const float a = load_float(rdram, drive, left), b = load_float(rdram, drive, right);
            return a < b ? b : a;
        };
        float front = larger(0x360, 0x35C) * load_float(rdram, drive, 0x34C);
        float rear = larger(0x368, 0x364) * load_float(rdram, drive, 0x350);
        wdc::driving::scale_brakes(rdram, record, front, rear);
        set_pair(rdram, drive, 0x204, front);
        set_pair(rdram, drive, 0x20C, rear);
        return;
    }
    set_pair(rdram, drive, 0x204, 20.0f); // rolling resistance
    float drag = 0.0f;
    if (load_float(rdram, drive, 0x21C) == 0.0f) {
        const float final_ratio = load_float(rdram, drive, 0x264);
        const float gear_ratio = load_float(rdram, ADD32(drive, gear() * 4), 0x248);
        const float engine_speed = gear_ratio * (rear_speed() * final_ratio);
        drag = (0.0f < engine_speed ? engine_speed : -engine_speed) * load_float(rdram, engine_braking);
        drag *= final_ratio * gear_ratio;
    }
    set_pair(rdram, drive, 0x20C, drag);
}
