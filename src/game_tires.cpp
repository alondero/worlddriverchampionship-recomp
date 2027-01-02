#include "car_dynamics.h"
#include "game_car.h"
#include "game_netplay.h"
#include "guest_memory.h"
#include "guest_globals.h"
#include "race_rules.h"
#include "wheel_ffb.h"
#include <algorithm>

extern "C" {
void tire_cornering_stiffness(uint8_t*, recomp_context*);
void tire_slip_ratio(uint8_t*, recomp_context*);
}

// Tires. Longitudinal is along the wheel's rolling direction and lateral to
// its left. `current` is the car. Game thread, called by the derivative.
namespace {
using namespace wdc::dynamics;
constexpr float small = 1e-4f;                          // keeps divisors away from zero
float at_least(float value, float floor) { return value < floor ? floor : value; }
bool steered(int wheel) { return wheel < 2; }
// The brake pedal works on every wheel; rolling resistance alone is 20 N m on
// the front ones, and the engine only brakes the rear ones.
float cornering_stiffness(float load) { return 25.0f * std::min(at_least(load, 1.0f), 1000.0f); }
// The load that tire_force last had for each wheel, N. The derivative works out
// all four forces of a car before it asks for a wheel's acceleration.
float newest_load[wheels];
bool pedal_braking(uint8_t* rdram) { return current_car(rdram)[brake_torque] > 20.0f; }
}

// tire_cornering_stiffness(f12 load, N): cornering stiffness, N per unit of side slip.
extern "C" void tire_cornering_stiffness(uint8_t*, recomp_context* ctx) {
    ctx->f0.fl = cornering_stiffness(ctx->f12.fl);
}

// tire_force_and_moment(force and moment, longitudinal, lateral, wheel): adds a
// tire's force, acting where the wheel meets the ground, in car axes.
extern "C" void tire_force_and_moment(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, force_bytes, 4);
    wdc_require_guest_index(ctx->r7, wheels);
    const Reals total(rdram, ctx->r4);
    const float longitudinal = std::bit_cast<float>(int32_t(ctx->r5));
    const float lateral = std::bit_cast<float>(int32_t(ctx->r6));
    const int wheel = int32_t(ctx->r7);
    const wdc::guest::Frame frame(rdram, ctx, 0x30);
    const Reals car = current_car(rdram);
    if (MEM_BU(grounded + wheel, car.at(0)) == 0) return;
    const Reals arm(rdram, car.at(wheel_offset + wheel * 12));
    const float height = arm[8] - car[compression + wheel * 4];
    float x = longitudinal, y = lateral;
    if (steered(wheel)) {
        const float c = frame.call_float(table_cosine, float(current_car(rdram)[steer_angle]));
        const float s = frame.call_float(table_sine, float(current_car(rdram)[steer_angle]));
        x = longitudinal * c - lateral * s;
        y = longitudinal * s + lateral * c;
    }
    total[0] += x;
    total[4] += y;
    total[12] += -y * height;
    total[16] += x * height;
    total[20] += -x * arm[4] + y * arm[0];
}

// wheel_angular_acceleration(state, wheel, longitudinal tire force): the wheel's angular
// acceleration. The rear wheels turn the gearbox and, through the gears, the
// engine; each carries half of that.
extern "C" void wheel_angular_acceleration(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, state_bytes, 4);
    wdc_require_guest_index(ctx->r5, wheels);
    const Reals state(rdram, ctx->r4), car = current_car(rdram);
    const int wheel = int32_t(ctx->r5);
    const float force = std::bit_cast<float>(int32_t(ctx->r6));
    const float final_drive = car[final_ratio];
    wdc_require_guest_index(int32_t(MEM_W(gear, car.at(0))) + 1, gear_slots);
    const float ratio = car[gear_ratio + int32_t(MEM_W(gear, car.at(0))) * 4];
    const float final_squared = final_drive * final_drive, wheel_only = car[wheel_inertia];
    const float driven = (car[engine_inertia] * final_squared * (ratio * ratio) + 2.0f * wheel_only +
        car[gearbox_inertia] * final_squared) * 0.5f;
    const float inertia = steered(wheel) ? wheel_only : driven;

    const float speed = state[wheel_speed + wheel * 4];
    const float drive = car[drive_torque + wheel * 4], brake = car[brake_torque + wheel * 4];
    const float reaction = force * car[wheel_radius + wheel * 4];
    float acceleration = drive / driven - magnitude(brake) * sign(speed) / inertia - reaction / inertia;
    // Brakes that can hold the wheel bring it to rest instead of past it.
    constexpr float creeping = 0.1f;
    if (magnitude(reaction) < brake && drive <= brake && magnitude(speed) < creeping)
        acceleration *= magnitude(speed) * (1.0f / creeping);
    if (const auto* aids = wdc::race_rules::tuning(rdram, car.at(0))) {
        const float along = load_float(rdram, globals::wheel_longitudinal_speed, wheel * 4), across = load_float(rdram, globals::wheel_lateral_speed, wheel * 4);
        const float available = at_least(car[grip_force + wheel * 4], small);
        const float pedal = pedal_braking(rdram) ? -magnitude(brake) * sign(speed) / inertia : 0.0f;
        const float cornering = cornering_stiffness(newest_load[wheel]);
        const auto held = wdc::assists::trim(*aids, {along, speed, car[wheel_radius + wheel * 4], drive / driven, pedal,
            available / at_least(car[slip_stiffness + wheel * 4], 1.0f), cornering * across / at_least(magnitude(along), 1.0f) / available, !steered(wheel)}, acceleration);
        acceleration = held.acceleration;
        if (car.at(0) == ADD32(wdc::car::object(wdc::netrace::race.own), in_car_record)) {
            if (held.abs) wdc::race_rules::abs_active.store(true, std::memory_order_relaxed);
            if (held.traction) wdc::race_rules::traction_active.store(true, std::memory_order_relaxed);
        }
    }
    constexpr float limit = 30000.0f;
    ctx->f0.fl = limit < magnitude(acceleration) ? sign(acceleration) * limit : acceleration;
}

// tire_contact_velocity(longitudinal out, lateral out, state, wheel): ground speed
// of a wheel's mounting along and across the wheel.
extern "C" void tire_contact_velocity(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, 4, 4);
    wdc_require_guest_range(ctx->r5, 4, 4);
    wdc_require_guest_range(ctx->r6, state_bytes, 4);
    wdc_require_guest_index(ctx->r7, wheels);
    const Reals longitudinal(rdram, ctx->r4), lateral(rdram, ctx->r5);
    const Reals turning(rdram, ADD32(ctx->r6, angular_velocity)), body(rdram, globals::car_body_velocity);
    const int wheel = int32_t(ctx->r7);
    const wdc::guest::Frame frame(rdram, ctx, 0x28);
    const Reals arm(rdram, current_car(rdram).at(wheel_offset + wheel * 12));
    longitudinal[0] = body[0] + turning[4] * arm[8] - arm[4] * turning[8];
    lateral[0] = body[4] + turning[8] * arm[0] - arm[8] * turning[0];
    if (!steered(wheel)) return;
    const float s = frame.call_float(table_sine, float(current_car(rdram)[steer_angle]));
    const float c = frame.call_float(table_cosine, float(current_car(rdram)[steer_angle]));
    const float x = longitudinal[0], y = lateral[0];
    longitudinal[0] = y * s + x * c;
    lateral[0] = y * c + -x * s;
}

// tire_slip_ratio(f12 ground speed, f14 wheel speed, wheel): slip ratio, how
// much faster the wheel turns than one that rolls freely.
extern "C" void tire_slip_ratio(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_index(ctx->r6, wheels);
    float rolling = ctx->f12.fl / current_car(rdram)[wheel_radius + int32_t(ctx->r6) * 4];
    if (magnitude(rolling) < small) rolling = sign(rolling) * small;
    ctx->f0.fl = (ctx->f14.fl - rolling) / rolling;
}

// tire_force(longitudinal out, lateral out, unused, wheel, load, state,
// grip): a tire's force, N. Slip ratio and side slip combine into one demand,
// measured against the grip the load allows; the force follows a cubic up to
// three times that grip and is constant beyond, where the tire slides. While
// it still grips, each direction keeps its own stiffness; sliding fully, the
// force opposes the slip.
extern "C" void tire_force(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, 4, 4);
    wdc_require_guest_range(ctx->r5, 4, 4);
    wdc_require_guest_index(ctx->r7, wheels);
    wdc_require_guest_range(wdc::guest::argument(rdram, ctx, 6), state_bytes, 4);
    const Reals out_longitudinal(rdram, ctx->r4), out_lateral(rdram, ctx->r5);
    const int wheel = int32_t(ctx->r7), axle = wheel >> 1;
    const Reals arguments(rdram, ctx->r29);
    const float load = arguments[0x10], friction = arguments[0x18];
    const Reals state(rdram, wdc::guest::argument(rdram, ctx, 6));
    newest_load[wheel] = load;
    const wdc::guest::Frame frame(rdram, ctx, 0x70);
    const Reals along(rdram, ADD32(globals::wheel_longitudinal_speed, wheel * 4)), across(rdram, ADD32(globals::wheel_lateral_speed, wheel * 4));
    const auto root = [&](float value) { return frame.call_float(square_root, value); };

    const float ground_speed = magnitude(along[0]);
    const float camber = frame.call_float(dot, current_car(rdram).at(left),
        current_car(rdram).at(ground_normal + wheel * 12));
    const float side_slip = across[0] / (small < ground_speed ? ground_speed : small) - camber * 0.8f;
    const float slip = frame.call_float(tire_slip_ratio, float(along[0]), float(state[wheel_speed + wheel * 4]), wheel);
    const float cornering = frame.call_float(tire_cornering_stiffness, load);
    const float driving = current_car(rdram)[slip_stiffness + wheel * 4];

    const auto* tuning = wdc::race_rules::tuning(rdram, current_car(rdram).at(0));
    const float worked = tuning && pedal_braking(rdram) ? wdc::assists::brake_grip(*tuning, slip, along[0]) : slip;
    const float x = driving * worked, y = cornering * side_slip;
    const float combined = root(x * x + y * y);
    const float available = wdc::race_rules::wet(current_car(rdram).at(0)) ? friction * load * wdc::race_rules::wet_grip : friction * load;
    const float demand = combined / at_least(available, small);
    float used = 1.0f; // share of the available force
    if (magnitude(demand) < 3.0f) {
        constexpr float third = 1.0f / 3.0f, ninth = 1.0f / 9.0f;
        used = (1.0f - magnitude(demand) * third + demand * demand * third * ninth) * demand;
    }
    const bool balanced = tuning && tuning->handling == wdc::assists::Handling::Balanced;
    if (balanced) used = wdc::assists::balanced_force(demand);
    const Reals sliding(rdram, current_car(rdram).at(axle_slide + axle * 4));
    if (wheel & 1) sliding[0] += used;
    else sliding[0] = used;
    current_car(rdram)[grip_force + wheel * 4] = available;
    const uint32_t record = uint32_t(current_car(rdram).at(0)) - in_car_record - globals::cars.address, number = record / layout::Car::bytes;
    auto* const front = steered(wheel) && number < wdc::wheel::front_axles.size() ? &wdc::wheel::front_axles[number] : nullptr;

    float lateral_share = 1.0f;
    if (!(6.2831855f < demand)) {
        const float ratio = cornering / at_least(driving, small);
        const float blend = frame.call_float(cosine, demand * 0.5f);
        lateral_share = (1.0f + ratio - blend * (1.0f - ratio)) * 0.5f;
    }
    const float direction = worked != slip ? wdc::assists::brake_direction(slip, worked) : slip;
    const float turned = balanced ? wdc::assists::balanced_slip(direction) : direction;
    const float side = lateral_share * side_slip, squares = turned * turned + side * side;
    // A maximum macro in the original takes the second root.
    const float total_slip = root(squares) < small ? small : root(squares);
    const float per_slip = available / total_slip;
    out_longitudinal[0] = turned * used * per_slip;
    out_longitudinal[0] = out_longitudinal[0] * sign(along[0]);
    out_lateral[0] = -lateral_share * side_slip * used * per_slip;
    if (front) { // for a steering wheel's motor
        front->lateral[wheel] = out_lateral[0];
        front->available[wheel] = available;
        front->demand[wheel] = demand;
    }
}
