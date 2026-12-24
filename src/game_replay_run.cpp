#include "guest_call.h"
#include "guest_memory.h"
#include <initializer_list>

extern "C" {
void func_80003988(uint8_t*, recomp_context*); // recorder: writes what the encoders still hold
void func_80003BB0(uint8_t*, recomp_context*); // recorder: rewinds
void func_80003F98(uint8_t*, recomp_context*); // stream: closes a recording
void func_80003FDC(uint8_t*, recomp_context*); // stream: opens a recording to read it
}

// Starting and ending the recorder that controller input goes through. A
// recorder is 0x80 bytes; there is one for the race and one for the ghost of a
// time attack. Recording itself starts in func_80003FFC. Game thread, between
// simulation samples; fixed USA addresses.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;

constexpr int recorder_bytes = 0x80;
constexpr int stream = 0x60; // where the recorded bytes are: buffer, cursor, end

// The recorders share this state, all s32. The camera controls of a replay
// change the last four (src/game_race_frame.cpp runs the samples).
constexpr gpr activity = address(0x8007DF94);
constexpr gpr slow_motion = address(0x8007DF98);   // frames left out after each sample, 0..6
constexpr gpr frames_left_out = address(0x8007DF9C); // of those, still to come
constexpr gpr paused = address(0x8007DFA0), single_step = address(0x8007DFA4);
enum Activity : int32_t { Idle = 0, Recording = 1, PlayingBack = 2 };
}

// USA func_80004038(recorder): ends a recording.
extern "C" void func_80004038(uint8_t* rdram, recomp_context* ctx) {
    const gpr recorder = ctx->r4;
    wdc_require_guest_range(recorder, recorder_bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80003988, recorder);
    frame.call(func_80003F98, ADD32(recorder, stream));
    MEM_W(0, activity) = Idle;
}

// USA func_80004070(recorder): plays a recording back from its start, at full
// speed.
extern "C" void func_80004070(uint8_t* rdram, recomp_context* ctx) {
    const gpr recorder = ctx->r4;
    wdc_require_guest_range(recorder, recorder_bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80003BB0, recorder);
    frame.call(func_80003FDC, ADD32(recorder, stream));
    for (gpr control : {paused, frames_left_out, slow_motion, single_step}) MEM_W(0, control) = 0;
    MEM_W(0, activity) = PlayingBack;
}

// USA func_800040CC(recorder): ends a playback. The recorder needs nothing.
extern "C" void func_800040CC(uint8_t* rdram, recomp_context*) { MEM_W(0, activity) = Idle; }
