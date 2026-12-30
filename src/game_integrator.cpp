#include "car_dynamics.h"
#include "guest_memory.h"
#include "guest_globals.h"

extern "C" {
void integrate_euler(uint8_t*, recomp_context*);
void integrate_second_order(uint8_t*, recomp_context*);
void integrate_fourth_order(uint8_t*, recomp_context*);
}

// Explicit integrators over a 16-float state. All take (state, its rate, time,
// step, out, derivative), where derivative is a guest function (f12 time,
// state, rate out). `out` may be the state itself. Game thread.
namespace {
using namespace wdc::dynamics;

struct Step {
    Reals state, rate, out;
    float time, step;
    gpr derivative;
    Step(uint8_t* rdram, recomp_context* ctx)
        : state(rdram, ctx->r4), rate(rdram, ctx->r5), out(rdram, wdc::guest::argument(rdram, ctx, 5)),
          time(std::bit_cast<float>(int32_t(ctx->r6))), step(std::bit_cast<float>(int32_t(ctx->r7))),
          derivative(wdc::guest::argument(rdram, ctx, 6)) {
        wdc_require_guest_range(state.at(0), state_bytes, 4);
        wdc_require_guest_range(rate.at(0), state_bytes, 4);
        wdc_require_guest_range(out.at(0), state_bytes, 4);
    }
};

// out = state + rate * step
void advance(const Reals& out, const Reals& state, const Reals& rate, float step) {
    for (int i = 0; i < state_bytes; i += 4) out[i] = rate[i] * step + state[i];
}
}

// integrate_euler: Euler.
extern "C" void integrate_euler(uint8_t* rdram, recomp_context* ctx) {
    const Step s(rdram, ctx);
    advance(s.out, s.state, s.rate, s.step);
}

// integrate_second_order: Ralston's second-order method, a second sample three
// quarters through the step weighted two to one.
extern "C" void integrate_second_order(uint8_t* rdram, recomp_context* ctx) {
    const Step s(rdram, ctx);
    const wdc::guest::Frame frame(rdram, ctx, 0xF8);
    const Reals middle(rdram, frame.local(0x28)), later(rdram, frame.local(0x68));
    const float part = 0.75f * s.step;
    advance(middle, s.state, s.rate, part);
    frame.call(LOOKUP_FUNC(s.derivative), s.time + part, middle.at(0), later.at(0));
    for (int i = 0; i < state_bytes; i += 4)
        s.out[i] = s.state[i] + (0.6666667f * later[i] + 0.3333333f * s.rate[i]) * s.step;
}

// integrate_fourth_order: classic fourth-order Runge-Kutta.
extern "C" void integrate_fourth_order(uint8_t* rdram, recomp_context* ctx) {
    const Step s(rdram, ctx);
    const wdc::guest::Frame frame(rdram, ctx, 0x100);
    const Reals trial(rdram, frame.local(0x30)), second(rdram, frame.local(0x70)), third(rdram, frame.local(0xB0));
    const float half = 0.5f * s.step, sixth = s.step * 0.16666667f;
    const auto derive = [&](float time, const Reals& out) {
        frame.call(LOOKUP_FUNC(s.derivative), time, trial.at(0), out.at(0));
    };
    advance(trial, s.state, s.rate, half);
    derive(s.time + half, second);
    advance(trial, s.state, second, half);
    derive(s.time + half, third);
    advance(trial, s.state, third, s.step);
    for (int i = 0; i < state_bytes; i += 4) third[i] += second[i]; // both middle samples
    const Reals& fourth = second;
    derive(s.time + s.step, fourth);
    for (int i = 0; i < state_bytes; i += 4)
        s.out[i] = (2.0f * third[i] + (s.rate[i] + fourth[i])) * sixth + s.state[i];
}

// integrator_select: the selected method. Automatic takes the fourth-order one
// while samples are shorter than 20 ms.
extern "C" void integrator_select(uint8_t* rdram, recomp_context* ctx) {
    const Step s(rdram, ctx);
    const wdc::guest::Frame frame(rdram, ctx, 0x20);
    const int32_t choice = globals::car_integrator(rdram);
    const bool fourth_order = choice == 0 && globals::car_step_seconds(rdram) < 0.02f;
    frame.call(choice == 1 ? integrate_euler : fourth_order ? integrate_fourth_order : integrate_second_order,
               s.state.at(0), s.rate.at(0), s.time, s.step, s.out.at(0), s.derivative);
}
