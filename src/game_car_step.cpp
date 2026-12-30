#include "car_dynamics.h"
#include "game_car.h"
#include "guest_memory.h"
#include "guest_entries.h"
#include "guest_globals.h"
#include "guest_texts.h"

extern "C" {
void wheels_spin_and_pose(uint8_t*, recomp_context*); // car record: wheel matrices, src/game_wheels.cpp
void integrator_select(uint8_t*, recomp_context*); // src/game_integrator.cpp
void car_attitude_sines(uint8_t*, recomp_context*); // src/game_car_forces.cpp
void car_state_derivative(uint8_t*, recomp_context*); // src/game_car_forces.cpp
void car_recover_if_stuck(uint8_t*, recomp_context*);
void car_integrate_and_hit_walls(uint8_t*, recomp_context*);
void car_rotation_matrix(uint8_t*, recomp_context*); // src/game_car_forces.cpp
void wall_test_car_separation(uint8_t*, recomp_context*); // src/game_wall_contact.cpp
void wall_hit_response(uint8_t*, recomp_context*); // src/game_wall_contact.cpp
void ground_probe_cast(uint8_t*, recomp_context*); // src/game_ground_contact.cpp
void wall_find_touched(uint8_t*, recomp_context*); // src/game_wall_contact.cpp
void suspension_hit_bottom(uint8_t*, recomp_context*); // src/game_ground_contact.cpp
}

// One simulation sample of one car. race_simulate_sample runs the step up to four
// times per sample, then car_store_sample_results once. Game thread.
namespace {
using namespace wdc::dynamics;
using wdc::guest::Frame;

constexpr gpr derivative = address(entry::car_state_derivative);
constexpr float shortest_step = 0.004f, finest_step = 0.005f; // seconds

// Car record fields outside the dynamics.
constexpr int body_matrix = 0x14;
constexpr int skid_strength = 0x104, wheel_bytes = 0x84;      // s32 0..255 in each wheel's draw record
constexpr int car_polygon = 0x2F4, car_section = 0x2F8;
constexpr int track_centre = 0x3D0;                           // float32[3], nearest point of the racing line
constexpr int below_distance = 0x35C, below_normal = 0x360, below_point = 0x36C; // float32, [3], [3]

void place(const Frame& frame, uint8_t* rdram, gpr car, gpr state) {
    frame.call(car_attitude_sines, state);
    frame.call(car_rotation_matrix, ADD32(globals::car_integrated(rdram), rotation), state);
}

// Stops an angle at the limit, along with any speed that would take it further.
bool limit_angle(const Reals& state, int angle, int speed) {
    constexpr float limit = 0.3926991f; // 22.5 degrees
    if (limit < state[angle]) {
        state[angle] = limit;
        if (state[speed] > 0.0f) state[speed] = 0.0f;
        return true;
    }
    if (state[angle] < -limit) {
        state[angle] = -limit;
        if (state[speed] < 0.0f) state[speed] = 0.0f;
        return true;
    }
    return false;
}

void limit_speeds(const Reals& state, int at, float limit) {
    for (int axis = 0; axis < 12; axis += 4)
        if (magnitude(state[at + axis]) > limit) state[at + axis] = sign(state[at + axis]) * limit;
}
}

// car_simulate_step(car record): one step.
extern "C" void car_simulate_step(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(car_integrate_and_hit_walls, gpr(int32_t(ctx->r4)));
}

// car_recover_if_stuck(car record): moves a stuck car towards the middle of the
// track, a tenth of a metre at a time, until it touches nothing.
extern "C" void car_recover_if_stuck(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    const gpr record = ctx->r4, car = ADD32(record, in_car_record);
    const Frame frame(rdram, ctx, 0x48);
    const gpr inwards = frame.local(0x34);
    frame.call(car_attitude_sines, car);
    frame.call(subtract, inwards, ADD32(record, track_centre), car);
    frame.call(normalize, inwards);
    frame.call(scale_by, inwards, 0.1f);
    do {
        frame.call(add_to, car, inwards);
        frame.call(car_rotation_matrix, ADD32(car, rotation), car);
    } while (int32_t(frame.call(wall_find_touched, car, car)) != 0);
}

// car_integrate_and_hit_walls(car record): integrates for car_step_seconds. A step that
// ends inside a wall is halved until the last free moment is known to 5 ms,
// the car bounces there, and the rest of the time is integrated from it.
extern "C" void car_integrate_and_hit_walls(uint8_t* rdram, recomp_context* ctx) {
    const gpr record = ctx->r4, car = ADD32(record, in_car_record);
    wdc_require_guest_range(record, 0x18A0, 4);
    const Frame frame(rdram, ctx, 0x170);
    const gpr rate = frame.local(0xAC), free_state = frame.local(0xEC);
    const Reals trial(rdram, frame.local(0x12C));
    globals::car_touching_wall(rdram) = load_float(rdram, car, scrape) != 0.0f;
    globals::car_integrated(rdram) = car;

    // Integrates into `trial` and returns the wall contact it runs into, or 0.
    const auto attempt = [&](float seconds) -> gpr {
        frame.call(integrator_select, car, rate, 0.0f, seconds, trial.at(0), derivative);
        place(frame, rdram, car, trial.at(0));
        return int32_t(frame.call(wall_find_touched, car, trial.at(0)));
    };
    const auto unstick = [&](gpr before, gpr after) {
        frame.call(print, before);
        frame.call(car_recover_if_stuck, record);
        frame.call(print, after);
        frame.call(car_rotation_matrix, ADD32(car, rotation), car);
    };

    int hits = 0;
    float remaining = globals::car_step_seconds(rdram);
    while (shortest_step < remaining) {
        frame.call(car_state_derivative, 0.0f, car, rate);
        float covered = remaining;
        if (gpr contact = attempt(remaining); contact != 0) {
            globals::car_touching_wall(rdram) = 1;
            float half = remaining * 0.5f, seconds = half;
            covered = 0.0f;
            frame.call(copy_bytes, free_state, car, state_bytes);
            while (finest_step < half) {
                half *= 0.5f;
                if (const gpr hit = attempt(seconds); hit != 0) {
                    contact = hit;
                    seconds -= half;
                } else {
                    frame.call(copy_bytes, free_state, trial.at(0), state_bytes);
                    covered = seconds;
                    seconds += half;
                }
            }
            place(frame, rdram, car, free_state);
            if (MEM_W(0x28, contact) == 0) frame.call(wall_test_car_separation, contact, car, free_state);
            frame.call(wall_hit_response, contact, car, free_state);
            frame.call(copy_bytes, car, free_state, state_bytes);
            frame.call(copy_bytes, trial.at(0), free_state, state_bytes);
            ++hits;
        }
        if (hits >= 11) {
            unstick(rom_text::resolving_a_potential_lock, rom_text::corrected_position);
            frame.call(copy_bytes, trial.at(0), car, state_bytes);
        }
        remaining -= covered;
    }

    constexpr float turn = 6.2831855f;
    if (turn < trial[yaw]) trial[yaw] = trial[yaw] - turn;
    else if (trial[yaw] < 0.0f) trial[yaw] = trial[yaw] + turn;
    const bool rolled = limit_angle(trial, roll, angular_velocity);
    const bool pitched = limit_angle(trial, pitch, angular_velocity + 4);
    limit_speeds(trial, velocity, 150.0f);
    limit_speeds(trial, angular_velocity, 30.0f);
    if ((rolled || pitched) && int32_t(frame.call(wall_find_touched, car, car)) != 0)
        unstick(rom_text::correcting_invalid_position, rom_text::corrected_invalid_position);
    frame.call(copy_bytes, car, trial.at(0), state_bytes);
    frame.call(suspension_hit_bottom, car);
}

// car_store_sample_results(car record): publishes what drawing and sound need after
// the steps of a sample.
extern "C" void car_store_sample_results(uint8_t* rdram, recomp_context* ctx) {
    const gpr record = ctx->r4, car = ADD32(record, in_car_record);
    wdc_require_guest_range(record, 0x18A0, 4);
    const Frame frame(rdram, ctx, 0x30);
    const Reals physics(rdram, car);
    frame.call(copy_bytes, ADD32(record, body_matrix), ADD32(car, rotation), 0x40);
    frame.call(wheels_spin_and_pose, record);
    for (int axle = 0; axle < 2; ++axle) {
        const int wheel = axle * 2;
        const float slide = magnitude(physics[wheel_speed + wheel * 4]) < 10.0f ? 0.0f : physics[axle_slide + axle * 4];
        const float excess = slide * 0.5f - 0.65f;
        int32_t strength = 0;
        // The second test means the right-hand wheel but looks at wheel 0
        // again, and past the array, where the mass begins, for the rear.
        if (excess > 0.0f && MEM_BU(grounded + wheel, car) != 0 && MEM_BU(grounded + axle * 4, car) != 0) {
            strength = int32_t(excess * 728.5714f);
            if (strength >= 0x100) strength = 0xFF;
        }
        for (int side = 0; side < 2; ++side)
            MEM_W(skid_strength + (wheel + side) * wheel_bytes, record) = strength;
    }
    // The ground under the car itself: its shadow and its place on the track.
    frame.call(ground_probe_cast, car, wheels, car, globals::straight_down, ADD32(record, below_point), ADD32(record, below_distance));
    frame.call(copy, ADD32(record, below_normal), ADD32(car, probe_plane + wheels * 16));
    MEM_W(car_polygon, record) = MEM_W(probe_polygon + wheels * 4, car);
    MEM_W(car_section, record) = MEM_W(probe_section + wheels * 4, car);
}
