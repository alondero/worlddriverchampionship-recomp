#include "game_framerate.h"
#include "guest_call.h"
#include "guest_memory.h"

extern "C" {
void func_80013998(uint8_t*, recomp_context*); // matrix, parent matrix
void func_80013B78(uint8_t*, recomp_context*); // matrix, yaw, spin, steer (radians)
void func_80019D98(uint8_t*, recomp_context*); // out, vector, matrix: rotate
void func_8001A000(uint8_t*, recomp_context*); // vector copy: destination, source
}

namespace {
using wdc::guest::load_float;
using wdc::guest::store_float;
constexpr float pi = 3.1415927f, turn = 6.2831855f;
constexpr float step = 1.0f / 60.0f;       // spin integration step, seconds
constexpr float slow_wheel = 10.0f;        // radians/second
constexpr float inverse_radius = 3.3333333f;
constexpr float lowest_travel = -0.11f;
}

// USA func_80017164(car): spins the four wheels and builds their matrices.
// The simulation state starts at car+0xBA4; wheel matrices are at car+0x94,
// stride 0x84, with their translation at +0x30. Game thread. Keep the ROM's
// float evaluation order; this file is compiled without contraction.
extern "C" void func_80017164(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    wdc_require_guest_range(car, 0xE00, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0xC8);
    const gpr state = ADD32(car, 0xBA4);
    const gpr body_velocity = frame.local(0xA8);
    const float seconds = step * wdc::framerate::animation_scale();
    for (int wheel = 0; wheel < 4; ++wheel) {
        const gpr wheel_state = ADD32(state, wheel * 4);
        const gpr matrix = ADD32(car, 0x94 + wheel * 0x84);
        const float yaw = wheel & 1 ? pi : 0.0f; // right-hand wheels face outwards
        const float steer = wheel < 2 ? load_float(rdram, state, 0x228) : 0.0f;
        frame.call(func_80019D98, body_velocity, ADD32(state, 0x18), ADD32(state, 0x188));

        // Below this speed the integrated wheel speed is unstable: roll with
        // the body instead.
        const float speed = load_float(rdram, wheel_state, 0x30);
        const float rate = speed < slow_wheel ? load_float(rdram, body_velocity) * inverse_radius : speed;
        float spin = load_float(rdram, wheel_state, 0x50) + rate * seconds;
        while (turn < spin) spin -= turn;
        while (spin < 0.0f) spin += turn;
        store_float(rdram, wheel_state, 0x50, spin);
        frame.call(func_80013B78, matrix, yaw, spin, steer);

        frame.call(func_8001A000, ADD32(matrix, 0x30), ADD32(state, 0x98 + wheel * 12));
        const float travel = load_float(rdram, wheel_state, 0xF8);
        const float height = (lowest_travel < travel ? travel : lowest_travel) +
            load_float(rdram, wheel_state, 0x1D8);
        store_float(rdram, matrix, 0x38, load_float(rdram, matrix, 0x38) + height);
        frame.call(func_80013998, matrix, ADD32(car, 0x14));
    }
}
