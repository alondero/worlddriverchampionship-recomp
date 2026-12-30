#include "guest_call.h"
#include "guest_globals.h"

// How a race or presentation ends. The race frame
// (src/game_race_frame.cpp) moves the level by the step after every simulation
// sample, and leaves once a requested exit has faded out. Game thread.
namespace {
}

// race_exit_scene(callback): chooses the scene that follows.
extern "C" void race_exit_scene(uint8_t* rdram, recomp_context* ctx) { globals::race_next_callback(rdram) = ctx->r4; }

// race_leave(): asks to leave, fading out in 11 samples.
extern "C" void race_leave(uint8_t* rdram, recomp_context* ctx) {
    globals::race_leaving(rdram) = 1;
    globals::race_fade_step(rdram) = 0x18;
}
