#include "car_dynamics.h"
#include "guest_memory.h"
#include <initializer_list>

extern "C" {
void func_80015118(uint8_t*, recomp_context*); // next pseudo-random number, 27 bits
void func_80017770(uint8_t*, recomp_context*);
void func_80017794(uint8_t*, recomp_context*);
void func_80017ECC(uint8_t*, recomp_context*);
void func_80017F80(uint8_t*, recomp_context*);
void func_80018080(uint8_t*, recomp_context*); // src/game_tires.cpp
void func_80018228(uint8_t*, recomp_context*);
void func_80018438(uint8_t*, recomp_context*); // src/game_tires.cpp
void func_80018650(uint8_t*, recomp_context*); // src/game_tires.cpp
void func_800187FC(uint8_t*, recomp_context*); // src/game_tires.cpp
void func_80018C28(uint8_t*, recomp_context*);
void func_80018C94(uint8_t*, recomp_context*);
void func_80018D54(uint8_t*, recomp_context*);
void func_80018EF0(uint8_t*, recomp_context*);
void func_80019BC4(uint8_t*, recomp_context*);
void func_8001BB7C(uint8_t*, recomp_context*); // src/game_ground_contact.cpp
}

// Forces on a car and the rate of change of its state. `current` is the car;
// a state passed separately is the integrator's trial. Force and moment are
// six floats in car axes. Game thread.
namespace {
using namespace wdc::dynamics;
constexpr float gravity = 9.81f, air_density = 1.2256f;
constexpr gpr attitude = address(0x800B1AF0);
constexpr int cos_pitch = 0x00, sin_pitch = 0x04, cos_roll = 0x08, sin_roll = 0x0C, cos_yaw = 0x10, sin_yaw = 0x14;
constexpr gpr longitudinal_speed = address(0x800B1AD0), lateral_speed = address(0x800B1AE0); // float32[4]
// float32 by surface number.
constexpr gpr surface_bumps = address(0x8007E770), surface_drag = address(0x8007E788), surface_grip = address(0x8007E7A0);
float by_surface(uint8_t* rdram, gpr table, int surface) { return load_float(rdram, table, surface * 4); }
}

// USA func_80017770(f12) and func_80017794(f12): sine and cosine for small
// angles, from their series.
extern "C" void func_80017770(uint8_t*, recomp_context* ctx) {
    const float x = ctx->f12.fl;
    ctx->f0.fl = x - x * x * x * 0.16666667f;
}
extern "C" void func_80017794(uint8_t*, recomp_context* ctx) {
    const float square = ctx->f12.fl * ctx->f12.fl;
    ctx->f0.fl = 1.0f - square * 0.5f + square * square * 0.041666668f;
}

// USA func_80018EF0(state): sines and cosines of its Euler angles.
extern "C" void func_80018EF0(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, state_bytes, 4);
    const Reals state(rdram, ctx->r4), out(rdram, attitude);
    const wdc::guest::Frame frame(rdram, ctx, 0x20);
    const auto fill = [&](int angle, int sine_at, recomp_func_t* sine_of, int cosine_at, recomp_func_t* cosine_of) {
        out[sine_at] = frame.call_float(sine_of, float(state[angle]));
        out[cosine_at] = frame.call_float(cosine_of, float(state[angle]));
    };
    fill(pitch, sin_pitch, func_80017770, cos_pitch, func_80017794);
    fill(roll, sin_roll, func_80017770, cos_roll, func_80017794);
    fill(yaw, sin_yaw, sine, cos_yaw, cosine);
}

// USA func_80019BC4(matrix, state): the car's axes and position as rows, from
// the attitude func_80018EF0 left.
extern "C" void func_80019BC4(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, 0x40, 4);
    wdc_require_guest_range(ctx->r5, state_bytes, 4);
    const Reals matrix(rdram, ctx->r4), state(rdram, ctx->r5), angle(rdram, attitude);
    const float sp = angle[sin_pitch], cp = angle[cos_pitch], sr = angle[sin_roll], cr = angle[cos_roll];
    const float sy = angle[sin_yaw], cy = angle[cos_yaw];
    const float axes[3][4] = {
        {cy * cp, sy * cp, -sp, 0.0f},
        {sr * cy * sp - cr * sy, sy * sp * sr + cy * cr, sr * cp, 0.0f},
        {cy * cr * sp + sr * sy, sy * sp * cr - sr * cy, cr * cp, 0.0f},
    };
    for (int i = 0; i < 12; ++i) matrix[i * 4] = axes[i / 4][i % 4];
    for (int axis = 0; axis < 12; axis += 4) matrix[0x30 + axis] = state[position + axis];
    matrix[0x3C] = 1.0f;
}

// USA func_80017ECC(state, force, wheel): adds the damper and returns it.
extern "C" void func_80017ECC(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, state_bytes, 4);
    wdc_require_guest_range(ctx->r5, force_bytes, 4);
    wdc_require_guest_index(ctx->r6, wheels);
    const Reals state(rdram, ctx->r4), force(rdram, ctx->r5), car = current_car(rdram);
    const int wheel = int32_t(ctx->r6);
    ctx->f0.fl = 0.0f;
    if (MEM_BU(grounded + wheel, car.at(0)) == 0) return;
    const Reals arm(rdram, car.at(wheel_offset + wheel * 12)), turning(rdram, state.at(angular_velocity));
    const float rising = load_float(rdram, body_velocity, 8) + turning[0] * arm[4] - turning[4] * arm[0];
    const float push = -car[damping + wheel * 4] * rising;
    force[8] += push;
    force[12] += arm[4] * push;
    force[16] += -arm[0] * push;
    ctx->f0.fl = push;
}

// USA func_80017F80(force, wheel): adds the spring, over a quarter of the
// weight, and returns it. A wheel it cannot press down leaves the ground.
extern "C" void func_80017F80(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, force_bytes, 4);
    wdc_require_guest_index(ctx->r5, wheels);
    const Reals force(rdram, ctx->r4), car = current_car(rdram);
    const int wheel = int32_t(ctx->r5);
    ctx->f0.fl = 1.0f;
    if (MEM_BU(grounded + wheel, car.at(0)) == 0) return;
    float travel = car[compression + wheel * 4];
    if (travel > 0.5f) travel = 0.5f;
    float push = car[spring_rate + wheel * 4] * travel + 0.25f * car[mass] * gravity;
    if (push < 1.0f) {
        push = 1.0f;
        MEM_B(grounded + wheel, car.at(0)) = 0;
    }
    const Reals arm(rdram, car.at(wheel_offset + wheel * 12));
    force[8] += push;
    force[12] += arm[4] * push;
    force[16] += -arm[0] * push;
    ctx->f0.fl = push;
}

// USA func_80018228(state): finds the ground under each wheel. Rough surfaces
// shake the suspension, fully from 5.5 m/s.
extern "C" void func_80018228(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, state_bytes, 4);
    const gpr state = ctx->r4;
    const wdc::guest::Frame frame(rdram, ctx, 0xA8);
    const gpr wheel_at = frame.local(0x98), upwards = current_car(rdram).at(up);
    const Reals body(rdram, body_velocity);
    const auto car = [&] { return current_car(rdram); };
    for (int wheel = 0; wheel < wheels; ++wheel) {
        const int vector = wheel * 12, scalar = wheel * 4;
        frame.call(to_world, wheel_at, car().at(wheel_offset + vector), car().at(rotation));
        frame.call(add, wheel_at, wheel_at, state);
        frame.call(func_8001BB7C, car().at(0), wheel, wheel_at, upwards,
            car().at(contact_point + vector), car().at(compression + scalar));
        frame.call(copy, car().at(ground_normal + vector), car().at(probe_plane + wheel * 16));
        const float bumps = by_surface(rdram, surface_bumps, surface(rdram, car().at(0), wheel));
        if (bumps != 0.0f) {
            const int32_t random = frame.call(func_80015118);
            const float speed_squared = body[4] * body[4] + body[0] * body[0];
            car()[compression + scalar] += float(random) * bumps * ((speed_squared < 30.0f ? speed_squared : 30.0f) / 30.0f);
        }
        MEM_B(grounded + wheel, car().at(0)) = 1;
    }
}

// USA func_80018C28(state, rate): side drag, acting two metres behind the
// centre of mass, so it also straightens the car.
extern "C" void func_80018C28(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, state_bytes, 4);
    wdc_require_guest_range(ctx->r5, state_bytes, 4);
    const Reals state(rdram, ctx->r4), force(rdram, ADD32(ctx->r5, velocity));
    const float speed = 2.0f * state[angular_velocity + 8] + load_float(rdram, body_velocity, 4);
    const float push = current_car(rdram)[side_drag] * (magnitude(speed) * speed);
    force[4] -= push;
    force[20] -= 2.0f * push;
}

// USA func_80018C94(rate): downforce two metres ahead of and behind the centre
// of mass. Sideways speed counts less.
extern "C" void func_80018C94(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, state_bytes, 4);
    const Reals force(rdram, ADD32(ctx->r4, velocity)), body(rdram, body_velocity), car = current_car(rdram);
    const float speed_squared = body[4] * body[4] * 0.71f + body[0] * body[0];
    const float front = 2.0f * (car[front_downforce] * speed_squared * 0.5f) * air_density;
    const float rear = 2.0f * (car[rear_downforce] * speed_squared * 0.5f) * air_density;
    force[8] -= front + rear;
    force[16] += 2.0f * front + -2.0f * rear;
}

// USA func_80018D54(rate): air and surface drag on each axis, plus a constant
// rolling resistance. The resistance ignores the sign of the speed, so it
// pushes a reversing car along.
extern "C" void func_80018D54(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, state_bytes, 4);
    const Reals force(rdram, ADD32(ctx->r4, velocity)), body(rdram, body_velocity), car = current_car(rdram);
    float ground = 0.0f;
    for (int wheel = 0; wheel < wheels; ++wheel)
        ground += by_surface(rdram, surface_drag, surface(rdram, car.at(0), wheel));
    ground *= 0.25f;
    for (int axis = 0; axis < 12; axis += 4)
        force[axis] -= body[axis] * magnitude(body[axis]) * car[drag] * ground;
    if (magnitude(body[0]) > 1.0f) force[0] -= 120.0f;
}

// USA func_80018F74(f12 time, unused; state; rate out): everything that acts
// on the current car in the trial state. The rate's velocity and angular
// velocity slots hold force and moment until the end.
extern "C" void func_80018F74(uint8_t* rdram, recomp_context* ctx) {
    const Reals state(rdram, ctx->r5), rate(rdram, ctx->r6);
    wdc_require_guest_range(state.at(0), state_bytes, 4);
    wdc_require_guest_range(rate.at(0), state_bytes, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0xF0);
    const auto car = [&] { return current_car(rdram); };
    const gpr force = rate.at(velocity), moment = rate.at(angular_velocity);

    frame.call(func_80018EF0, state.at(0));
    frame.call(func_80019BC4, car().at(rotation), state.at(0));
    for (int axis = 0; axis < 12; axis += 4) rate[position + axis] = state[velocity + axis];
    frame.call(to_car, body_velocity, state.at(velocity), car().at(rotation));

    // Euler angle rates. The exact forms divide by sin^2 + cos^2 of the roll
    // and scale the yaw rate by its cosine; the original leaves out both.
    const Reals angle(rdram, attitude), turning(rdram, state.at(angular_velocity));
    const float sp = angle[sin_pitch], cp = angle[cos_pitch], sr = angle[sin_roll], cr = angle[cos_roll];
    const float inverse = 1.0f / ((sr * sr + cr) * cp);
    rate[roll] = turning[0] + sp * (turning[8] + sr * turning[4]) * inverse;
    rate[pitch] = (cp * cr * turning[4] - turning[8] * (sr * cp)) * inverse;
    rate[yaw] = (turning[4] * sr + turning[8]) * inverse;

    frame.call(func_80018228, state.at(0));
    for (int i = 0; i < 24; i += 4) rate[velocity + i] = 0.0f;
    float loads[wheels];
    for (int wheel = 0; wheel < wheels; ++wheel) {
        const float spring = frame.call_float(func_80017F80, force, wheel);
        loads[wheel] = spring + frame.call_float(func_80017ECC, state.at(0), force, wheel);
    }
    frame.call(func_80018C94, rate.at(0));
    frame.call(func_80018C28, state.at(0), rate.at(0));
    frame.call(func_80018D54, rate.at(0));

    const Reals longitudinal(rdram, frame.local(0xBC)), lateral(rdram, frame.local(0xAC));
    for (int wheel = 0; wheel < wheels; ++wheel) {
        const int at = wheel * 4;
        frame.call(func_80018650, ADD32(longitudinal_speed, at), ADD32(lateral_speed, at), state.at(0), wheel);
        const float grip = car()[wheel < 2 ? front_grip : rear_grip] *
            by_surface(rdram, surface_grip, surface(rdram, car().at(0), wheel));
        frame.call(func_800187FC, longitudinal.at(at), lateral.at(at), 0, wheel, loads[wheel], state.at(0), grip);
        frame.call(func_80018080, force, float(longitudinal[at]), float(lateral[at]), wheel);
    }
    for (int wheel = 0; wheel < wheels; ++wheel)
        rate[wheel_speed + wheel * 4] =
            frame.call_float(func_80018438, state.at(0), wheel, float(longitudinal[wheel * 4]));

    // Force to world acceleration.
    const Reals turned(rdram, frame.local(0xDC));
    frame.call(scale_by, force, float(car()[inverse_mass]));
    frame.call(to_world, turned.at(0), force, car().at(rotation));
    rate[velocity] = turned[0];
    rate[velocity + 4] = turned[4];
    rate[velocity + 8] = turned[8] + -gravity;

    // A car at rest that is not being driven or pushed keeps its place across
    // a slope: drop what would move it sideways or turn it.
    const Reals moving(rdram, state.at(velocity));
    const float speeds = moving[8] * moving[8] + (moving[0] * moving[0] + moving[4] * moving[4]) +
        (turning[0] * turning[0] + turning[4] * turning[4] + turning[8] * turning[8]);
    if (speeds < 1.0f && MEM_W(0, touching) == 0 && car()[drive_torque] < 10.0f) {
        const gpr sideways = frame.local(0x7C);
        for (const gpr vector : {rate.at(position), force}) {
            const float amount = frame.call_float(dot, car().at(left), vector);
            frame.call(scale, sideways, car().at(left), amount);
            frame.call(subtract_from, vector, sideways);
        }
        rate[angular_velocity + 8] = 0.0f;
        rate[yaw] = 0.0f;
    }

    // Moment to angular acceleration.
    frame.call(to_world, turned.at(0), moment, car().at(inverse_inertia));
    for (int axis = 0; axis < 12; axis += 4) rate[angular_velocity + axis] = turned[axis];
}
