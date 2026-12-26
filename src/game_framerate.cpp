#include "game_framerate.h"
#include "guest_memory.h"
#include "recomp.h"
#include <atomic>
#include <bit>
#include <cmath>

namespace {
std::atomic<bool> requested{};
std::atomic<bool> racing_60{};
std::atomic<bool> skip_preswap{};
}

void wdc::framerate::configure(bool native_60fps) {
    requested.store(native_60fps, std::memory_order_relaxed);
}

// USA func_8002CB0C entry, game thread, before any worker or ring is started.
// callback is a guest address (u32), divider the VI poll divider (s32).
// Only the two measured callers are accepted: menus (0,0), races
// (8000C0D0,1). All other argument pairs retain the ROM's behavior.
// For an opted-in race, read game-owned scene ID 800923E4 (u32 enum, N64
// big-endian through word-swapped MEM_W, aligned and within 8 MiB RDRAM).
// The game thread sets it before this startup and owns its lifetime. Scenes
// 0x11..0x13 are authored intro/demo modes; 80036ED0..80036EE4 loads 0x11's
// ROM replay. Its input stream has no timestep, so it must retain 30 Hz.
// Keep both limits AND all sample-rate corrections stock for these scenes.
// A missing RDRAM pointer fails closed to stock racing. Off and menus do not
// read guest RAM; no guest pointer or scene copy survives the call. Remove
// this bridge when scene startup exposes a named authored-demo mode/rate.
// The ROM owns and writes 8007FE24 (callback, u32),
// 8007FE1C (divider, s32), and 8007FDF0/4 (u64 ticks, big-endian high/low
// words) from the returned divider before osStartThread. Divider 0 means 781250 ticks = 1/60 second;
// divider 1 means 1562500 ticks = 1/30 second. Changing the argument, rather
// than the stored divider, keeps the fixed step and polling inseparable.
// The latch survives Apply/Discard until the next worker startup; neither
// queued samples nor a running worker's countdown are rewritten.
int32_t wdc::framerate::start_worker(uint8_t* rdram, uint32_t callback, int32_t divider) {
    const bool menu = callback == 0 && divider == 0;
    const bool race = callback == 0x8000C0D0 && divider == 1;
    const bool enabled = requested.load(std::memory_order_relaxed);
    bool eligible = menu;
    if (enabled && race && rdram) {
        wdc_require_guest_range(0x800923E4, 4, 4);
        const uint32_t scene = MEM_W(0, int32_t(0x800923E4));
        eligible = scene < 0x11 || scene > 0x13;
    }
    const bool active = enabled && eligible;
    // Independent policy flags, not publication of other memory. Startup
    // remains the only writer; configure() changes only the requested value.
    skip_preswap.store(active, std::memory_order_relaxed);
    racing_60.store(active && race, std::memory_order_relaxed);
    return active && race ? 0 : divider;
}

// USA func_800013DC (src/game_swap.cpp), game thread. When set, it posts
// message 0 NONBLOCKING to game-owned VI queue 800AAA28 (OSMesgQueue, 24
// bytes; one u32 message slot at 8007D740). Addresses are fixed within 8 MiB
// RDRAM; native osSendMesg handles N64 big-endian/word-swapped fields and
// queue synchronization. A full queue is left intact. The immediately
// following original receive consumes either that VI or our message.
// No message is left to satisfy the post-swap wait. osViSwapBuffer still
// queues a next-VI update; 800015BC and the current-framebuffer check remain
// stock.
// Off is a strict no-op.
extern "C" uint32_t wdc_framerate_preswap() {
    return skip_preswap.load(std::memory_order_relaxed);
}

// USA func_80017164 (src/game_wheels.cpp). This is wheel animation, not the
// integrator: wheel speed * 1/60 advances each angle. Preserve the stock
// angle per second at twice the sample rate.
float wdc::framerate::animation_scale() {
    return racing_60.load(std::memory_order_relaxed) ? 0.5f : 1.0f;
}

// USA input-worker callback func_8000C0D0 (src/game_input.cpp) keeps a held
// action alive for three samples, decremented once per consumed sample. Twice
// as many samples at 60 Hz retain its stock 0.1 seconds.
int wdc::framerate::action_lifetime(int samples) {
    return racing_60.load(std::memory_order_relaxed) ? samples * 2 : samples;
}

// USA func_8000A5A0 (src/game_race_sample.cpp), game thread. Native 60 fps takes two
// steps for each stock race sample, and `step` is timebase::race_steps, which counts
// them from 0 when a race loads. The first of the two does what a stock sample does
// before the physics, the second what it does after, and each takes half of the
// physics steps. At the stock rate every step is both. No guest RAM is accessed.
bool wdc::framerate::starts_stock_sample(int32_t step) {
    return !racing_60.load(std::memory_order_relaxed) || step % 2 == 0;
}
bool wdc::framerate::ends_stock_sample(int32_t step) {
    return !racing_60.load(std::memory_order_relaxed) || step % 2 != 0;
}

// The float32 seconds a stock race sample stands for, given those of one at the
// latched rate. The worker truncates them, so twice a 60 Hz sample is not the same.
float wdc::framerate::stock_sample_seconds(float seconds) {
    return racing_60.load(std::memory_order_relaxed) ? 0x1.11111p-5f : seconds;
}

// USA camera update's own blend call, on the game thread. Two half-steps
// retain the original exponential decay. Return the float32 weight bits for
// a3 without reading guest RAM or coupling policy to the helper's caller.
extern "C" uint32_t wdc_camera_blend_weight() {
    return std::bit_cast<uint32_t>(racing_60.load(std::memory_order_relaxed)
        ? 1.0f - std::sqrt(0.75f) : 0.25f);
}

// USA func_8002E13C (src/game_race_hud.cpp), game thread. `samples` is the
// unsigned age in consumed input samples: 8007E530 minus the scene's saved
// counter. Its >32 delay and 0x18 flash mask assume 30 Hz. Convert only this
// reader to stock ticks; the counter and scene remain ROM-owned, including
// unsigned wrap. No guest RAM is accessed.
uint32_t wdc::framerate::stock_age(uint32_t samples) {
    return racing_60.load(std::memory_order_relaxed) ? samples / 2 : samples;
}
