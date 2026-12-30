#include "guest_call.h"

extern "C" {
void wdc_savestate_tick(uint8_t*, recomp_context*);
void wdc_render_dispatcher_tick(uint8_t*);
}

// game_dispatch_scenes(): the game thread's frame loop. It never returns; the
// scene callback (u32 at 8007D848) is reloaded each time because callbacks
// replace it. Checkpoints and render cadence act between frames, when no
// scene code is on the guest stack below this frame.
extern "C" void game_dispatch_scenes(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr scene_callback = wdc::guest::address(0x8007D848);
    const wdc::guest::Frame frame(rdram, ctx, 0x18);
    for (;;) {
        wdc_savestate_tick(rdram, ctx);
        wdc_render_dispatcher_tick(rdram);
        frame.call(LOOKUP_FUNC(MEM_W(0, scene_callback)));
    }
}
