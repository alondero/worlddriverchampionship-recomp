#undef NDEBUG
#include "game_framerate.h"
#include "recomp.h"
#include <array>
#include <bit>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <vector>

namespace {
bool pending = false, swapped = false, delay_landing = false;
unsigned ticks = 0, sends = 0;
unsigned swap_calls = 0;
uint32_t current_buffer = 0, next_buffer = 0;
recomp_context context() {
    recomp_context ctx{};
    ctx.r29 = int32_t(0x807FF000);
    return ctx;
}
// What the port does when the game starts an input worker; test_startup_rom checks the
// ROM's own stores.
void start(bool faster, bool race = true) {
    wdc::framerate::configure(faster);
    wdc::framerate::start_worker(race ? 0x8000C0D0 : 0, race ? 1 : 0);
}
}
extern "C" {
uint32_t wdc_framerate_preswap();
void wdc_render_swap_wait(uint8_t*, recomp_context*);
void framebuffer_swap(uint8_t*, recomp_context*);
void input_brake_light_callback(uint8_t*, recomp_context*);
void replay_count_down_brake_lights(uint8_t*, recomp_context*);
void wheels_spin_and_pose(uint8_t*, recomp_context*);
void integrator_select(uint8_t*, recomp_context*);
// A controlled decaying force isolates the ROM integrators from collision,
// track and vehicle setup. It proves timestep handling, not driving fidelity.
void derivative(uint8_t* rdram, recomp_context* ctx) {
    for (int i = 0; i < 16; ++i) {
        const float value = std::bit_cast<float>(uint32_t(MEM_W(i * 4, int32_t(ctx->r5))));
        MEM_W(i * 4, int32_t(ctx->r6)) = std::bit_cast<uint32_t>(-2.0f * value);
    }
}
recomp_func_t* get_function(int32_t address) {
    assert(uint32_t(address) == 0x80018F74);
    return derivative;
}
void osSendMesg_recomp(uint8_t*, recomp_context* ctx) {
    assert(uint32_t(ctx->r4) == 0x800AAA28);
    assert(ctx->r5 == 0 && ctx->r6 == 0);
    ++sends;
    ctx->r2 = pending ? -1 : 0;
    pending = true;
    // The generated hook must isolate ALL caller-clobbered registers.
    ctx->r4 = ctx->r5 = ctx->r6 = int32_t(0xDEADBEEF);
}
void osRecvMesg_recomp(uint8_t*, recomp_context* ctx) {
    assert(uint32_t(ctx->r4) == 0x800AAA28);
    assert(ctx->r5 == 0 && ctx->r6 == 1);
    if (!pending) {
        ++ticks;
        // Mirrors events.cpp: next framebuffer becomes current before the
        // VI message. Delayed landing also exercises the ROM's extra wait.
        if (!delay_landing) current_buffer = next_buffer;
        if (swapped) delay_landing = false;
    }
    pending = false;
    ctx->r2 = 0;
}
void osViSwapBuffer_recomp(uint8_t*, recomp_context* ctx) {
    ++swap_calls;
    assert(!pending);
    next_buffer = uint32_t(ctx->r4);
    swapped = true;
}
void osViGetCurrentFramebuffer_recomp(uint8_t*, recomp_context* ctx) {
    assert(swapped);
    ctx->r2 = int32_t(current_buffer);
}
void vec3_rotate_back(uint8_t* rdram, recomp_context* ctx) {
    // Geometry does not affect the wheel-speed >=10 branch being checked.
    MEM_W(0, int32_t(ctx->r4)) = 0;
}
#define NOOP(name) void name(uint8_t*, recomp_context*) {}
NOOP(profiler_start_span) NOOP(rdp_wait) NOOP(sound_stop_all)
NOOP(memory_fill) NOOP(display_unblank) NOOP(profiler_end_frame)
NOOP(sdk_rmonPrintf_empty) NOOP(sdk_osWritebackDCacheAll) NOOP(osViBlack_recomp)
NOOP(osViSetMode_recomp) NOOP(osViSetSpecialFeatures_recomp)
NOOP(rotation_from_angles) NOOP(vec3_add_in_place) NOOP(affine_multiply_in_place)
#undef NOOP
}
int main(int argc, char** argv) {
    assert(argc == 2);
    std::vector<uint8_t> storage(8 * 1024 * 1024);
    auto* rdram = storage.data();
    std::ifstream rom(argv[1], std::ios::binary);
    rom.seekg(0x1000);
    std::vector<char> data(0x100000);
    rom.read(data.data(), data.size());
    assert(rom);
    for (size_t i = 0; i < data.size(); ++i) MEM_B(i, int32_t(0x80000400)) = data[i];
    MEM_W(0, int32_t(0x800923E4)) = 8; // Playable practice scene.

    for (bool faster : {false, true}) for (bool menu : {false, true})
    for (bool queued_vi : {false, true}) for (bool delayed : {false, true}) {
        start(faster, !menu);
        pending = queued_vi; swapped = false; delay_landing = delayed;
        ticks = sends = 0; current_buffer = next_buffer = 0;
        // Select the steady-state normal swap path; suppress unrelated
        // screenshot/effect callbacks and the worker's message-1 notification.
        MEM_W(0, int32_t(0x8007EDB8)) = 1;
        MEM_W(0, int32_t(0x8007D844)) = 0;
        MEM_W(0, int32_t(0x8007FE10)) = 0;
        MEM_W(0, int32_t(0x8007D764)) = 0;
        MEM_W(0, int32_t(0x8007D760)) = 0;
        MEM_W(0, int32_t(0x8007D750)) = 0x80300000;
        MEM_W(0, int32_t(0x8007D76C)) = 0;
        MEM_W(0, int32_t(0x8007D770)) = 0;
        MEM_W(0, int32_t(0x8007D768)) = 1;
        auto ctx = context();
        // A new setting waits for the next worker.
        wdc::framerate::configure(!faster);
        const bool skips = faster && menu;
        assert(wdc_framerate_preswap() == unsigned(skips));
        framebuffer_swap(rdram, &ctx);
        assert(swapped && current_buffer == next_buffer && !pending);
        assert(sends == unsigned(skips) && swap_calls != 0);
        assert(ticks == (skips ? 1u : queued_vi ? 1u : 2u) + unsigned(delayed));
        assert(ctx.r29 == gpr(int32_t(0x807FF000)));
        start(!faster, !menu);
        assert(wdc_framerate_preswap() == unsigned(!faster && menu));
    }

    constexpr int32_t car = int32_t(0x800BA7F0), snapshot = int32_t(0x800B97E8);
    MEM_W(0, int32_t(0x800ABE30)) = 0;
    MEM_W(4, int32_t(0x800ABE30)) = 1;
    // A race works by the sample, whatever the setting: an action lasts three of them, and
    // a second turns the wheels by the same 30 steps.
    std::array<float, 4> angles{};
    for (bool faster : {false, true}) {
        start(faster);
        assert(wdc::framerate::counts_picture() && wdc::framerate::picture_samples() == 1);
        MEM_W(0, snapshot) = 0x40000;
        MEM_W(0x7C, snapshot) = 0;
        MEM_W(0x2E4, car) = 0;
        auto ctx = context(); ctx.r4 = snapshot;
        input_brake_light_callback(rdram, &ctx);
        for (int i = 3; i > 0; --i) {
            assert(MEM_W(0x2E4, car) == i);
            ctx = context(); replay_count_down_brake_lights(rdram, &ctx);
        }
        assert(MEM_W(0x2E4, car) == 0);

        for (int wheel = 0; wheel < 4; ++wheel) {
            MEM_W(0xBA4 + 0x30 + wheel * 4, car) = std::bit_cast<uint32_t>(12.0f + wheel);
            MEM_W(0xBA4 + 0x50 + wheel * 4, car) = 0;
        }
        for (int step = 0; step < 30; ++step) {
            ctx = context(); ctx.r4 = car;
            wheels_spin_and_pose(rdram, &ctx);
        }
        for (int wheel = 0; wheel < 4; ++wheel) {
            const float angle = std::bit_cast<float>(uint32_t(MEM_W(0xBA4 + 0x50 + wheel * 4, car)));
            assert(std::isfinite(angle) && angle != 0);
            if (!faster) angles[wheel] = angle;
            else assert(angles[wheel] == angle);
        }
    }

    // The menus take 60 samples a second. What the ROM counts once a picture counts 30
    // times at any speed they are drawn at, and the pictures add up to the same time.
    for (bool faster : {false, true}) for (int samples : {1, 2, 3}) {
        start(faster, false);
        int counted = 0;
        double shown = 0;
        for (int taken = 0; taken < 60; taken += samples) {
            wdc::framerate::begin_menu_picture(samples);
            counted += wdc::framerate::counts_picture();
            shown += wdc::framerate::picture_samples();
        }
        if (faster) assert(counted == (samples == 3 ? 20 : 30) && std::abs(shown - 30) < 1e-9);
        else assert(counted == 60 / samples && shown == counted); // the ROM's own count
    }

    // Four physics substeps per sample (record +AC8 == 0). Run the real
    // dispatcher and all three algorithms for one second at 30 and 60 Hz.
    constexpr int32_t state = int32_t(0x80400000), slope = state + 0x40, output = state + 0x80;
    for (int method : {0, 1, 2}) {
        std::array<float, 16> at_30{};
        for (int rate : {30, 60}) {
            const float step = 1.0f / (rate * 4);
            MEM_W(0, int32_t(0x8007E76C)) = method;
            MEM_W(0, int32_t(0x8007E768)) = std::bit_cast<uint32_t>(step);
            for (int i = 0; i < 16; ++i)
                MEM_W(i * 4, state) = std::bit_cast<uint32_t>(1.0f + i / 16.0f);
            for (int sample = 0; sample < rate * 4; ++sample) {
                auto ctx = context(); ctx.r5 = state; ctx.r6 = slope;
                derivative(rdram, &ctx);
                ctx.r4 = state; ctx.r5 = slope;
                ctx.r6 = std::bit_cast<uint32_t>(sample * step);
                ctx.r7 = std::bit_cast<uint32_t>(step);
                MEM_W(0x10, int32_t(ctx.r29)) = output;
                MEM_W(0x14, int32_t(ctx.r29)) = int32_t(0x80018F74);
                integrator_select(rdram, &ctx);
                for (int i = 0; i < 16; ++i) MEM_W(i * 4, state) = MEM_W(i * 4, output);
            }
            for (int i = 0; i < 16; ++i) {
                const float value = std::bit_cast<float>(uint32_t(MEM_W(i * 4, state)));
                const float expected = (1.0f + i / 16.0f) * std::exp(-2.0f);
                assert(std::isfinite(value) && std::abs(value / expected - 1.0f) < 0.02f);
                if (rate == 30) at_30[i] = value;
                else assert(std::abs(value / at_30[i] - 1.0f) < 0.01f);
            }
        }
    }
}
