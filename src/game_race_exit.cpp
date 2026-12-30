#include "guest_call.h"

// How a race or presentation ends. The race frame
// (src/game_race_frame.cpp) moves the level by the step after every simulation
// sample, and leaves once a requested exit has faded out. Game thread.
namespace {
constexpr gpr leaving = wdc::guest::address(0x8007DF44);   // s32
constexpr gpr next_callback = wdc::guest::address(0x8007E0A8); // u32, a dispatcher callback
constexpr gpr fade_step = wdc::guest::address(0x8007DF4C); // s32, levels of 255 per sample
}

// race_exit_scene(callback): chooses the scene that follows.
extern "C" void race_exit_scene(uint8_t* rdram, recomp_context* ctx) { MEM_W(0, next_callback) = ctx->r4; }

// race_leave(): asks to leave, fading out in 11 samples.
extern "C" void race_leave(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(0, leaving) = 1;
    MEM_W(0, fade_step) = 0x18;
}
