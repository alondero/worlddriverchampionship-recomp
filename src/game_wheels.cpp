#include "car_dynamics.h"
#include "guest_layouts.h"
#include "guest_memory.h"

extern "C" {
void affine_multiply_in_place(uint8_t*, recomp_context*); // matrix, parent matrix
void rotation_from_angles(uint8_t*, recomp_context*); // matrix, yaw, spin, steer (radians)
}

namespace {
using namespace wdc::dynamics;
using layout::Car, layout::Wheel;

constexpr float pi = 3.1415927f, turn = 6.2831855f;
constexpr float step = 1.0f / 60.0f;       // spin integration step, seconds
constexpr float slow_wheel = 10.0f;        // radians/second
constexpr float inverse_radius = 3.3333333f;
constexpr float lowest_travel = -0.11f;
}

// wheels_spin_and_pose(car): spins the four wheels and builds their matrices.
// Game thread. Keep the ROM's float evaluation order; this file is compiled
// without contraction.
extern "C" void wheels_spin_and_pose(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    wdc_require_guest_range(car, 0xE00, 4); // not an offset: past the last field used, the steer_angle
    const wdc::guest::Frame frame(rdram, ctx, 0xC8);
    const gpr state = ADD32(car, in_car_record);
    const gpr body_velocity = frame.local(0xA8);
    for (int wheel = 0; wheel < wheels; ++wheel) {
        const gpr wheel_state = ADD32(state, wheel * 4);
        const gpr matrix = ADD32(car, Car::wheels + wheel * Wheel::bytes);
        const float yaw = wheel & 1 ? pi : 0.0f; // right-hand wheels face outwards
        const float steer = wheel < 2 ? load_float(rdram, state, steer_angle) : 0.0f;
        frame.call(to_car, body_velocity, ADD32(state, velocity), ADD32(state, rotation));

        // Below this speed the integrated wheel speed is unstable: roll with
        // the body instead.
        const float speed = load_float(rdram, wheel_state, wheel_speed);
        const float rate = speed < slow_wheel ? load_float(rdram, body_velocity, Vec3::x) * inverse_radius : speed;
        float spin = load_float(rdram, wheel_state, wheel_angle) + rate * step;
        while (turn < spin) spin -= turn;
        while (spin < 0.0f) spin += turn;
        store_float(rdram, wheel_state, wheel_angle, spin);
        frame.call(rotation_from_angles, matrix, yaw, spin, steer);

        frame.call(add_to, ADD32(matrix, Wheel::position), ADD32(state, wheel_offset + wheel * Vec3::bytes));
        const float travel = load_float(rdram, wheel_state, compression);
        const float height = (lowest_travel < travel ? travel : lowest_travel) +
            load_float(rdram, wheel_state, wheel_radius);
        store_float(rdram, matrix, Wheel::position + Vec3::z, load_float(rdram, matrix, Wheel::position + Vec3::z) + height);
        frame.call(affine_multiply_in_place, matrix, ADD32(car, Car::forward));
    }
}
