#include "car_dynamics.h"
#include "game_car.h"
#include "guest_memory.h"

extern "C" {
void func_80017164(uint8_t*, recomp_context*); // car record: wheel matrices, src/game_wheels.cpp
void func_80017DEC(uint8_t*, recomp_context*); // src/game_integrator.cpp
void func_80018EF0(uint8_t*, recomp_context*); // src/game_car_forces.cpp
void func_80018F74(uint8_t*, recomp_context*); // src/game_car_forces.cpp
void func_80019450(uint8_t*, recomp_context*);
void func_800194F0(uint8_t*, recomp_context*);
void func_80019BC4(uint8_t*, recomp_context*); // src/game_car_forces.cpp
void func_8001ADA0(uint8_t*, recomp_context*); // src/game_wall_contact.cpp
void func_8001B5D0(uint8_t*, recomp_context*); // src/game_wall_contact.cpp
void func_8001BB7C(uint8_t*, recomp_context*); // src/game_ground_contact.cpp
void func_8001BF84(uint8_t*, recomp_context*); // src/game_wall_contact.cpp
void func_8001E1EC(uint8_t*, recomp_context*); // src/game_ground_contact.cpp
}

// One simulation sample of one car. func_8000A5A0 runs the step up to four
// times per sample, then func_800173A8 once. Game thread.
namespace {
using namespace wdc::dynamics;
using wdc::guest::Frame;

constexpr gpr derivative = address(0x80018F74);
constexpr gpr freeing_text = address(0x8009A720), freed_text = address(0x8009A73C);
constexpr gpr correcting_text = address(0x8009A750), corrected_text = address(0x8009A770);
constexpr gpr straight_down = address(0x8007E754);  // float32[3]
constexpr float shortest_step = 0.004f, finest_step = 0.005f; // seconds

// Car record fields outside the dynamics.
constexpr int body_matrix = 0x14;
constexpr int skid_strength = 0x104, wheel_bytes = 0x84;      // s32 0..255 in each wheel's draw record
constexpr int car_polygon = 0x2F4, car_section = 0x2F8;
constexpr int track_centre = 0x3D0;                           // float32[3], nearest point of the racing line
constexpr int below_distance = 0x35C, below_normal = 0x360, below_point = 0x36C; // float32, [3], [3]

void place(const Frame& frame, uint8_t* rdram, gpr car, gpr state) {
    frame.call(func_80018EF0, state);
    frame.call(func_80019BC4, ADD32(MEM_W(0, current), rotation), state);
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

// USA func_80017144(car record): one step.
extern "C" void func_80017144(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_800194F0, gpr(int32_t(ctx->r4)));
}

// USA func_80019450(car record): moves a stuck car towards the middle of the
// track, a tenth of a metre at a time, until it touches nothing.
extern "C" void func_80019450(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    const gpr record = ctx->r4, car = ADD32(record, in_car_record);
    const Frame frame(rdram, ctx, 0x48);
    const gpr inwards = frame.local(0x34);
    frame.call(func_80018EF0, car);
    frame.call(subtract, inwards, ADD32(record, track_centre), car);
    frame.call(normalize, inwards);
    frame.call(scale_by, inwards, 0.1f);
    do {
        frame.call(add_to, car, inwards);
        frame.call(func_80019BC4, ADD32(car, rotation), car);
    } while (int32_t(frame.call(func_8001BF84, car, car)) != 0);
}

// USA func_800194F0(car record): integrates for `step_seconds`. A step that
// ends inside a wall is halved until the last free moment is known to 5 ms,
// the car bounces there, and the rest of the time is integrated from it.
extern "C" void func_800194F0(uint8_t* rdram, recomp_context* ctx) {
    const gpr record = ctx->r4, car = ADD32(record, in_car_record);
    wdc_require_guest_range(record, 0x18A0, 4);
    const Frame frame(rdram, ctx, 0x170);
    const gpr rate = frame.local(0xAC), free_state = frame.local(0xEC);
    const Reals trial(rdram, frame.local(0x12C));
    MEM_W(0, touching) = load_float(rdram, car, scrape) != 0.0f;
    MEM_W(0, current) = car;

    // Integrates into `trial` and returns the wall contact it runs into, or 0.
    const auto attempt = [&](float seconds) -> gpr {
        frame.call(func_80017DEC, car, rate, 0.0f, seconds, trial.at(0), derivative);
        place(frame, rdram, car, trial.at(0));
        return int32_t(frame.call(func_8001BF84, car, trial.at(0)));
    };
    const auto unstick = [&](gpr before, gpr after) {
        frame.call(print, before);
        frame.call(func_80019450, record);
        frame.call(print, after);
        frame.call(func_80019BC4, ADD32(car, rotation), car);
    };

    int hits = 0;
    float remaining = load_float(rdram, step_seconds);
    while (shortest_step < remaining) {
        frame.call(func_80018F74, 0.0f, car, rate);
        float covered = remaining;
        if (gpr contact = attempt(remaining); contact != 0) {
            MEM_W(0, touching) = 1;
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
            if (MEM_W(0x28, contact) == 0) frame.call(func_8001ADA0, contact, car, free_state);
            frame.call(func_8001B5D0, contact, car, free_state);
            frame.call(copy_bytes, car, free_state, state_bytes);
            frame.call(copy_bytes, trial.at(0), free_state, state_bytes);
            ++hits;
        }
        if (hits >= 11) {
            unstick(freeing_text, freed_text);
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
    if ((rolled || pitched) && int32_t(frame.call(func_8001BF84, car, car)) != 0)
        unstick(correcting_text, corrected_text);
    frame.call(copy_bytes, car, trial.at(0), state_bytes);
    frame.call(func_8001E1EC, car);
}

// USA func_800173A8(car record): publishes what drawing and sound need after
// the steps of a sample.
extern "C" void func_800173A8(uint8_t* rdram, recomp_context* ctx) {
    const gpr record = ctx->r4, car = ADD32(record, in_car_record);
    wdc_require_guest_range(record, 0x18A0, 4);
    const Frame frame(rdram, ctx, 0x30);
    const Reals physics(rdram, car);
    frame.call(copy_bytes, ADD32(record, body_matrix), ADD32(car, rotation), 0x40);
    frame.call(func_80017164, record);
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
    frame.call(func_8001BB7C, car, wheels, car, straight_down, ADD32(record, below_point), ADD32(record, below_distance));
    frame.call(copy, ADD32(record, below_normal), ADD32(car, probe_plane + wheels * 16));
    MEM_W(car_polygon, record) = MEM_W(probe_polygon + wheels * 4, car);
    MEM_W(car_section, record) = MEM_W(probe_section + wheels * 4, car);
}
