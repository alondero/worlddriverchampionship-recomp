#include "car_dynamics.h"
#include "guest_memory.h"
#include "guest_globals.h"
#include "race_rules.h"
#include <initializer_list>

extern "C" {
void random_next(uint8_t*, recomp_context*); // next pseudo-random number, 27 bits
void math_small_angle_sine(uint8_t*, recomp_context*);
void math_small_angle_cosine(uint8_t*, recomp_context*);
void suspension_damper_force(uint8_t*, recomp_context*);
void suspension_spring_force(uint8_t*, recomp_context*);
void tire_force_and_moment(uint8_t*, recomp_context*); // src/game_tires.cpp
void car_find_wheel_contacts(uint8_t*, recomp_context*);
void wheel_angular_acceleration(uint8_t*, recomp_context*); // src/game_tires.cpp
void tire_contact_velocity(uint8_t*, recomp_context*); // src/game_tires.cpp
void tire_force(uint8_t*, recomp_context*); // src/game_tires.cpp
void car_side_drag(uint8_t*, recomp_context*);
void car_downforce(uint8_t*, recomp_context*);
void car_drag(uint8_t*, recomp_context*);
void car_attitude_sines(uint8_t*, recomp_context*);
void car_rotation_matrix(uint8_t*, recomp_context*);
void ground_probe_cast(uint8_t*, recomp_context*); // src/game_ground_contact.cpp
}

// Forces on a car and the rate of change of its state. `current` is the car;
// a state passed separately is the integrator's trial. Force and moment are
// six floats in car axes. Game thread.
namespace {
using namespace wdc::dynamics;
constexpr float gravity = 9.81f, air_density = 1.2256f;
// Fields of car_attitude, float32.
constexpr int cos_pitch = 0x00, sin_pitch = 0x04, cos_roll = 0x08, sin_roll = 0x0C, cos_yaw = 0x10, sin_yaw = 0x14;
bool balanced(uint8_t* rdram, gpr car) {
    const auto* tuning = wdc::race_rules::tuning(rdram, car);
    return tuning && tuning->handling == wdc::assists::Handling::Balanced;
}
// A float32 by surface number.
float by_surface(uint8_t* rdram, gpr table, int surface) { return load_float(rdram, table, surface * 4); }
}

// math_small_angle_sine(f12) and math_small_angle_cosine(f12): sine and cosine for small
// angles, from their series.
extern "C" void math_small_angle_sine(uint8_t*, recomp_context* ctx) {
    const float x = ctx->f12.fl;
    ctx->f0.fl = x - x * x * x * 0.16666667f;
}
extern "C" void math_small_angle_cosine(uint8_t*, recomp_context* ctx) {
    const float square = ctx->f12.fl * ctx->f12.fl;
    ctx->f0.fl = 1.0f - square * 0.5f + square * square * 0.041666668f;
}

// car_attitude_sines(state): sines and cosines of its Euler angles.
extern "C" void car_attitude_sines(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, state_bytes, 4);
    const Reals state(rdram, ctx->r4), out(rdram, globals::car_attitude);
    const wdc::guest::Frame frame(rdram, ctx, 0x20);
    const auto fill = [&](int angle, int sine_at, recomp_func_t* sine_of, int cosine_at, recomp_func_t* cosine_of) {
        out[sine_at] = frame.call_float(sine_of, float(state[angle]));
        out[cosine_at] = frame.call_float(cosine_of, float(state[angle]));
    };
    fill(pitch, sin_pitch, math_small_angle_sine, cos_pitch, math_small_angle_cosine);
    fill(roll, sin_roll, math_small_angle_sine, cos_roll, math_small_angle_cosine);
    fill(yaw, sin_yaw, sine, cos_yaw, cosine);
}

// car_rotation_matrix(matrix, state): the car's axes and position as rows, from
// the attitude car_attitude_sines left.
extern "C" void car_rotation_matrix(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Matrix::bytes, 4);
    wdc_require_guest_range(ctx->r5, state_bytes, 4);
    const Reals matrix(rdram, ctx->r4), state(rdram, ctx->r5), angle(rdram, globals::car_attitude);
    const float sp = angle[sin_pitch], cp = angle[cos_pitch], sr = angle[sin_roll], cr = angle[cos_roll];
    const float sy = angle[sin_yaw], cy = angle[cos_yaw];
    const float axes[3][4] = {
        {cy * cp, sy * cp, -sp, 0.0f},
        {sr * cy * sp - cr * sy, sy * sp * sr + cy * cr, sr * cp, 0.0f},
        {cy * cr * sp + sr * sy, sy * sp * cr - sr * cy, cr * cp, 0.0f},
    };
    for (int i = 0; i < 12; ++i) matrix[i * 4] = axes[i / 4][i % 4];
    for (int axis = 0; axis < Vec3::bytes; axis += 4) matrix[Matrix::position + axis] = state[position + axis];
    matrix[Matrix::position + Matrix::w] = 1.0f;
}

// suspension_damper_force(state, force, wheel): adds the damper and returns it.
extern "C" void suspension_damper_force(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, state_bytes, 4);
    wdc_require_guest_range(ctx->r5, force_bytes, 4);
    wdc_require_guest_index(ctx->r6, wheels);
    const Reals state(rdram, ctx->r4), force(rdram, ctx->r5), car = current_car(rdram);
    const int wheel = int32_t(ctx->r6);
    ctx->f0.fl = 0.0f;
    if (MEM_BU(grounded + wheel, car.at(0)) == 0) return;
    const Reals arm(rdram, car.at(wheel_offset + wheel * Vec3::bytes)), turning(rdram, state.at(angular_velocity));
    const float rising = load_float(rdram, globals::car_body_velocity, Vec3::z) + turning[Vec3::x] * arm[Vec3::y] - turning[Vec3::y] * arm[Vec3::x];
    const float push = -car[damping + wheel * 4] * rising;
    force[Vec3::z] += push;
    force[moment + Vec3::x] += arm[Vec3::y] * push;
    force[moment + Vec3::y] += -arm[Vec3::x] * push;
    ctx->f0.fl = push;
}

// suspension_spring_force(force, wheel): adds the spring, over a quarter of the
// weight, and returns it. A wheel it cannot press down leaves the ground.
extern "C" void suspension_spring_force(uint8_t* rdram, recomp_context* ctx) {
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
    const Reals arm(rdram, car.at(wheel_offset + wheel * Vec3::bytes));
    force[Vec3::z] += push;
    force[moment + Vec3::x] += arm[Vec3::y] * push;
    force[moment + Vec3::y] += -arm[Vec3::x] * push;
    ctx->f0.fl = push;
}

// car_find_wheel_contacts(state): finds the ground under each wheel. Rough surfaces
// shake the suspension, fully from 5.5 m/s.
extern "C" void car_find_wheel_contacts(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, state_bytes, 4);
    const gpr state = ctx->r4;
    const wdc::guest::Frame frame(rdram, ctx, 0xA8);
    const gpr wheel_at = frame.local(0x98), upwards = current_car(rdram).at(up);
    const Reals body(rdram, globals::car_body_velocity);
    const auto car = [&] { return current_car(rdram); };
    for (int wheel = 0; wheel < wheels; ++wheel) {
        const int vector = wheel * Vec3::bytes, scalar = wheel * 4;
        frame.call(to_world, wheel_at, car().at(wheel_offset + vector), car().at(rotation));
        frame.call(add, wheel_at, wheel_at, state);
        frame.call(ground_probe_cast, car().at(0), wheel, wheel_at, upwards,
            car().at(contact_point + vector), car().at(compression + scalar));
        frame.call(copy, car().at(ground_normal + vector), car().at(probe_plane + wheel * plane_bytes));
        const float bumps = by_surface(rdram, globals::surface_bumps, surface(rdram, car().at(0), wheel));
        if (bumps != 0.0f) {
            const int32_t random = frame.call(random_next);
            const float speed_squared = body[Vec3::y] * body[Vec3::y] + body[Vec3::x] * body[Vec3::x];
            car()[compression + scalar] += float(random) * bumps * ((speed_squared < 30.0f ? speed_squared : 30.0f) / 30.0f);
        }
        MEM_B(grounded + wheel, car().at(0)) = 1;
    }
}

// car_side_drag(state, rate): side drag, acting two metres behind the
// centre of mass, so it also straightens the car.
extern "C" void car_side_drag(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, state_bytes, 4);
    wdc_require_guest_range(ctx->r5, state_bytes, 4);
    const Reals state(rdram, ctx->r4), force(rdram, ADD32(ctx->r5, velocity));
    const float speed = 2.0f * state[angular_velocity + Vec3::z] + load_float(rdram, globals::car_body_velocity, Vec3::y);
    const float push = current_car(rdram)[side_drag] * (magnitude(speed) * speed);
    force[Vec3::y] -= push;
    force[moment + Vec3::z] -= 2.0f * push;
}

// car_downforce(rate): downforce two metres ahead of and behind the centre
// of mass. Sideways speed counts less.
extern "C" void car_downforce(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, state_bytes, 4);
    const Reals force(rdram, ADD32(ctx->r4, velocity)), body(rdram, globals::car_body_velocity), car = current_car(rdram);
    const float speed_squared = body[Vec3::y] * body[Vec3::y] * 0.71f + body[Vec3::x] * body[Vec3::x];
    const float front = 2.0f * (car[front_downforce] * speed_squared * 0.5f) * air_density;
    const float rear = 2.0f * (car[rear_downforce] * speed_squared * 0.5f) * air_density;
    force[Vec3::z] -= front + rear;
    force[moment + Vec3::y] += 2.0f * front + -2.0f * rear;
}

// car_drag(rate): air and surface drag on each axis, plus a constant
// rolling resistance. The resistance ignores the sign of the speed, so it
// pushes a reversing car along; the balanced handling mends that.
extern "C" void car_drag(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, state_bytes, 4);
    const Reals force(rdram, ADD32(ctx->r4, velocity)), body(rdram, globals::car_body_velocity), car = current_car(rdram);
    float ground = 0.0f;
    for (int wheel = 0; wheel < wheels; ++wheel)
        ground += by_surface(rdram, globals::surface_drag, surface(rdram, car.at(0), wheel));
    ground *= 0.25f;
    for (int axis = 0; axis < Vec3::bytes; axis += 4)
        force[axis] -= body[axis] * magnitude(body[axis]) * car[drag] * ground;
    if (wdc::race_rules::wet(car.at(0))) force[Vec3::x] -= body[Vec3::x] * magnitude(body[Vec3::x]) * wdc::race_rules::water_drag;
    if (magnitude(body[Vec3::x]) > 1.0f) force[Vec3::x] -= balanced(rdram, car.at(0)) && body[Vec3::x] < 0.0f ? -120.0f : 120.0f;
}

// car_state_derivative(f12 time, unused; state; rate out): everything that acts
// on the current car in the trial state. The rate's velocity and angular
// velocity slots hold force and moment until the end.
extern "C" void car_state_derivative(uint8_t* rdram, recomp_context* ctx) {
    const Reals state(rdram, ctx->r5), rate(rdram, ctx->r6);
    wdc_require_guest_range(state.at(0), state_bytes, 4);
    wdc_require_guest_range(rate.at(0), state_bytes, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0xF0);
    const auto car = [&] { return current_car(rdram); };
    const gpr force = rate.at(velocity), moment = rate.at(angular_velocity);

    frame.call(car_attitude_sines, state.at(0));
    frame.call(car_rotation_matrix, car().at(rotation), state.at(0));
    for (int axis = 0; axis < Vec3::bytes; axis += 4) rate[position + axis] = state[velocity + axis];
    frame.call(to_car, globals::car_body_velocity, state.at(velocity), car().at(rotation));

    // Euler angle rates. The exact forms divide by sin^2 + cos^2 of the roll
    // and scale the yaw rate by its cosine; the original leaves out both.
    const Reals angle(rdram, globals::car_attitude), turning(rdram, state.at(angular_velocity));
    const float sp = angle[sin_pitch], cp = angle[cos_pitch], sr = angle[sin_roll], cr = angle[cos_roll];
    const float inverse = 1.0f / ((sr * sr + cr) * cp);
    rate[roll] = turning[Vec3::x] + sp * (turning[Vec3::z] + sr * turning[Vec3::y]) * inverse;
    rate[pitch] = (cp * cr * turning[Vec3::y] - turning[Vec3::z] * (sr * cp)) * inverse;
    rate[yaw] = (turning[Vec3::y] * sr + turning[Vec3::z]) * inverse;
    if (balanced(rdram, car().at(0))) {
        const float exact = 1.0f / ((sr * sr + cr * cr) * cp), across = turning[Vec3::z] * cr + sr * turning[Vec3::y];
        rate[roll] = turning[Vec3::x] + sp * across * exact;
        rate[pitch] = (cp * cr * turning[Vec3::y] - turning[Vec3::z] * (sr * cp)) * exact;
        rate[yaw] = across * exact;
    }

    frame.call(car_find_wheel_contacts, state.at(0));
    for (int i = 0; i < force_bytes; i += 4) rate[velocity + i] = 0.0f;
    float loads[wheels];
    for (int wheel = 0; wheel < wheels; ++wheel) {
        const float spring = frame.call_float(suspension_spring_force, force, wheel);
        loads[wheel] = spring + frame.call_float(suspension_damper_force, state.at(0), force, wheel);
    }
    frame.call(car_downforce, rate.at(0));
    frame.call(car_side_drag, state.at(0), rate.at(0));
    frame.call(car_drag, rate.at(0));

    const Reals longitudinal(rdram, frame.local(0xBC)), lateral(rdram, frame.local(0xAC));
    for (int wheel = 0; wheel < wheels; ++wheel) {
        const int at = wheel * 4;
        frame.call(tire_contact_velocity, ADD32(globals::wheel_longitudinal_speed, at), ADD32(globals::wheel_lateral_speed, at), state.at(0), wheel);
        const float grip = car()[wheel < 2 ? front_grip : rear_grip] *
            by_surface(rdram, globals::surface_grip, surface(rdram, car().at(0), wheel));
        frame.call(tire_force, longitudinal.at(at), lateral.at(at), 0, wheel, loads[wheel], state.at(0), grip);
        frame.call(tire_force_and_moment, force, float(longitudinal[at]), float(lateral[at]), wheel);
    }
    if (const auto* tuning = wdc::race_rules::tuning(rdram, car().at(0))) {
        const Reals body(rdram, globals::car_body_velocity);
        const float weight = car()[mass] * gravity, yaw_inertia = 1.0f / car()[inverse_yaw_inertia];
        rate[angular_velocity + Vec3::z] += wdc::assists::yaw_moment(*tuning, {body[Vec3::x], body[Vec3::y], turning[Vec3::z], yaw_inertia, weight});
    }
    for (int wheel = 0; wheel < wheels; ++wheel)
        rate[wheel_speed + wheel * 4] =
            frame.call_float(wheel_angular_acceleration, state.at(0), wheel, float(longitudinal[wheel * 4]));

    // Force to world acceleration.
    const Reals turned(rdram, frame.local(0xDC));
    frame.call(scale_by, force, float(car()[inverse_mass]));
    frame.call(to_world, turned.at(0), force, car().at(rotation));
    rate[velocity] = turned[Vec3::x];
    rate[velocity + Vec3::y] = turned[Vec3::y];
    rate[velocity + Vec3::z] = turned[Vec3::z] + -gravity;

    // A car at rest that is not being driven or pushed keeps its place across
    // a slope: drop what would move it sideways or turn it.
    const Reals moving(rdram, state.at(velocity));
    const float speeds = moving[Vec3::z] * moving[Vec3::z] + (moving[Vec3::x] * moving[Vec3::x] + moving[Vec3::y] * moving[Vec3::y]) +
        (turning[Vec3::x] * turning[Vec3::x] + turning[Vec3::y] * turning[Vec3::y] + turning[Vec3::z] * turning[Vec3::z]);
    if (speeds < 1.0f && globals::car_touching_wall(rdram) == 0 && car()[drive_torque] < 10.0f) {
        const gpr sideways = frame.local(0x7C);
        for (const gpr vector : {rate.at(position), force}) {
            const float amount = frame.call_float(dot, car().at(left), vector);
            frame.call(scale, sideways, car().at(left), amount);
            frame.call(subtract_from, vector, sideways);
        }
        rate[angular_velocity + Vec3::z] = 0.0f;
        rate[yaw] = 0.0f;
    }

    // Moment to angular acceleration.
    frame.call(to_world, turned.at(0), moment, car().at(inverse_inertia));
    for (int axis = 0; axis < Vec3::bytes; axis += 4) rate[angular_velocity + axis] = turned[axis];
}
