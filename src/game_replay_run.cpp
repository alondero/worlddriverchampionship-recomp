#include "guest_call.h"
#include "guest_memory.h"
#include <initializer_list>

extern "C" {
void recording_flush(uint8_t*, recomp_context*); // recorder: writes what the encoders still hold
void recording_rewind_recorder(uint8_t*, recomp_context*); // recorder: rewinds
void recording_write_length(uint8_t*, recomp_context*); // stream: closes a recording
void recording_open(uint8_t*, recomp_context*); // stream: opens a recording to read it
}

// Starting and ending the recorder that controller input goes through. A
// recorder is 0x80 bytes; there is one for the race and one for the ghost of a
// time attack. Recording itself starts in recording_start. Game thread, between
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

// replay_end_recording(recorder): ends a recording.
extern "C" void replay_end_recording(uint8_t* rdram, recomp_context* ctx) {
    const gpr recorder = ctx->r4;
    wdc_require_guest_range(recorder, recorder_bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(recording_flush, recorder);
    frame.call(recording_write_length, ADD32(recorder, stream));
    MEM_W(0, activity) = Idle;
}

// replay_start_playback(recorder): plays a recording back from its start, at full
// speed.
extern "C" void replay_start_playback(uint8_t* rdram, recomp_context* ctx) {
    const gpr recorder = ctx->r4;
    wdc_require_guest_range(recorder, recorder_bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(recording_rewind_recorder, recorder);
    frame.call(recording_open, ADD32(recorder, stream));
    for (gpr control : {paused, frames_left_out, slow_motion, single_step}) MEM_W(0, control) = 0;
    MEM_W(0, activity) = PlayingBack;
}

// replay_end_playback(recorder): ends a playback. The recorder needs nothing.
extern "C" void replay_end_playback(uint8_t* rdram, recomp_context*) { MEM_W(0, activity) = Idle; }
