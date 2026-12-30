#include "guest_call.h"
#include "guest_memory.h"
#include <initializer_list>

extern "C" {
void stick_units_to_fraction(uint8_t*, recomp_context*); // record, stick units: -1 to 1
void recording_record_track_sample(uint8_t*, recomp_context*); // track, value: add a sample; 0 when the buffer is full
void recording_play_track_sample(uint8_t*, recomp_context*); // track, out: next sample; 0 at the end
void recording_close_track_run(uint8_t*, recomp_context*); // track: close its run
void recording_close_player_runs(uint8_t*, recomp_context*); // player: close both runs
void recording_set_track_stream(uint8_t*, recomp_context*); // track, stream: use
void recording_set_player_stream(uint8_t*, recomp_context*); // player, stream: use
void recording_setup_stream(uint8_t*, recomp_context*); // stream, buffer, bytes: set up
void recording_rewind_track(uint8_t*, recomp_context*); // track: rewind
void recording_rewind_player(uint8_t*, recomp_context*); // player: rewind
void recording_rewind_stream(uint8_t*, recomp_context*); // stream: rewind
void recording_rewind_recorder(uint8_t*, recomp_context*); // recorder: rewind
void recording_record_player(uint8_t*, recomp_context*); // player, controller record or 0: add a sample; 0 when full
void recording_play_player(uint8_t*, recomp_context*); // player, controller record: play a sample; 0 at the end
void recording_reserve_length(uint8_t*, recomp_context*); // stream: leave room for the length
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
}

// The recording of the players' controls that a replay plays back. The race
// takes one sample a simulation step. A recorder holds two players of two tracks
// each, steering and driving actions, which share one stream of bytes.
//
// The stream starts with its u32 length, itself included. Then come runs. A run
// is an s8 count and values: a count n of 0 to 127 repeats the next byte n + 1
// times, -1 to -128 is followed by that many bytes. The tracks' runs interleave,
// and another track's bytes may stand between those of a literal run: a track
// takes the stream's next byte whenever it needs one, and playback needs them in
// the order in which they were written. Game thread.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;

// Track: 0x18 bytes.
constexpr int run = 0x00;       // the count's address, 0 between runs
constexpr int run_value = 0x04; // the value's address
constexpr int run_count = 0x08; // s32, as in the stream; playback counts it to 0
constexpr int waiting = 0x0C;   // s32, samples in the look-ahead
constexpr int ahead = 0x10;     // s8[3], the samples not yet written, oldest first
constexpr int track_stream = 0x14;
constexpr int look_ahead = 3;

// Player: 0x30 bytes, a track for each control.
constexpr int steering_track = 0x00, action_track = 0x18;

// Recorder: two players, then the stream they share.
constexpr int player_bytes = 0x30, players = 2;
constexpr int stream = 0x60;
constexpr int samples = 0x70;      // s32, taken or played
constexpr int recorded = 0x74;     // s32 mask, players the recording has
constexpr int active = 0x78;       // s32 mask, players still driving themselves
constexpr int unknown_7C = 0x7C;   // always 0, no reader known
constexpr int recorder_bytes = 0x80;

// Stream.
constexpr int stream_start = 0x00, stream_next = 0x04, stream_read_end = 0x08, stream_end = 0x0C;
constexpr int length_bytes = 4;

// Controller record.
constexpr int actions = 0x00;                        // u32
constexpr uint32_t recorded_actions = 0x00FF0000;    // the driving actions
constexpr int action_shift = 16;
constexpr int steering = 0x20, raw_steering = 0x26;  // float32, s8
constexpr int record_bytes = 0x7C;

constexpr gpr recording = address(0x8007DF94); // s32: 0 none, 1 recording, 2 playing back
constexpr gpr buffers = address(0x8007DD00);   // u32[2]
constexpr int buffer_bytes = 0x37B0;           // of each; a long recording takes both

void close_run(uint8_t* rdram, gpr track) { MEM_B(0, gpr(MEM_W(run, track))) = MEM_W(run_count, track); }

template <typename Action>
void each_recorded(uint8_t* rdram, gpr recorder, Action action) {
    for (int i = 0; i < players; ++i)
        if (MEM_W(recorded, recorder) & (1 << i)) action(i, ADD32(recorder, i * player_bytes));
}
}

// recording_record_track_sample(track, s8 value): adds a sample to the track. It is written
// two samples later, when it is clear whether three equal ones make it worth
// ending a literal run. Returns 0 when the stream is full.
extern "C" void recording_record_track_sample(uint8_t* rdram, recomp_context* ctx) {
    const gpr track = ctx->r4;
    const int8_t value = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    const int32_t held = MEM_W(waiting, track);
    if (held < look_ahead) {
        wdc_require_guest_index(held, look_ahead);
        MEM_B(ahead + held, track) = value;
        MEM_W(waiting, track) = held + 1;
        if (held + 1 < look_ahead) {
            ctx->r2 = 1;
            return;
        }
    } else {
        MEM_B(ahead, track) = MEM_B(ahead + 1, track);
        MEM_B(ahead + 1, track) = MEM_B(ahead + 2, track);
        MEM_B(ahead + 2, track) = value;
    }

    const int8_t oldest = MEM_B(ahead, track);
    const bool repeats = oldest == MEM_B(ahead + 1, track) && oldest == MEM_B(ahead + 2, track);
    const gpr out = MEM_W(track_stream, track);
    int32_t next = MEM_W(stream_next, out);
    const int32_t end = MEM_W(stream_end, out);
    const auto finish = [&](int result) {
        if (result != 0) MEM_W(stream_next, MEM_W(track_stream, track)) = next;
        else MEM_W(run, track) = 0;
        ctx->r2 = result;
    };
    const auto end_run = [&] {
        close_run(rdram, track);
        MEM_W(run, track) = 0;
    };

    if (MEM_W(run, track) != 0) {
        const int32_t count = MEM_W(run_count, track);
        if (count >= 0) {
            if (oldest == MEM_B(0, gpr(MEM_W(run_value, track)))) {
                MEM_W(run_count, track) = count + 1;
                if (count + 1 == 127) end_run();
                return finish(1);
            }
            close_run(rdram, track);
        } else if (next == end) {
            close_run(rdram, track);
            return finish(0);
        } else if (repeats) {
            close_run(rdram, track);
        } else {
            MEM_W(run_count, track) = count - 1;
            MEM_B(0, gpr(next)) = oldest;
            MEM_W(run_value, track) = next++;
            if (count - 1 == -128) {
                frame.call(sdk_rmonPrintf_empty, address(0x8009A120), count - 1);
                end_run();
            }
            return finish(1);
        }
    }

    // Begins a run.
    if (next == end) return finish(0);
    MEM_W(run_count, track) = repeats ? 0 : -1;
    MEM_W(run, track) = next++;
    if (next == end) return finish(0);
    MEM_B(0, gpr(next)) = oldest;
    MEM_W(run_value, track) = next++;
    finish(1);
}

// recording_play_track_sample(track, out): plays the track's next sample. Returns 0, and
// leaves `out` alone, at the end of the stream.
extern "C" void recording_play_track_sample(uint8_t* rdram, recomp_context* ctx) {
    const gpr track = ctx->r4, out = ctx->r5, source = MEM_W(track_stream, track);
    int32_t next = MEM_W(stream_next, source);
    const int32_t end = MEM_W(stream_read_end, source);
    if (MEM_W(run, track) == 0) {
        bool at_end = next == end;
        if (!at_end) {
            MEM_W(run, track) = next;
            const int32_t count = MEM_B(0, gpr(next++));
            MEM_W(run_count, track) = count;
            if (count >= 0) {
                at_end = next == end;
                if (!at_end) MEM_W(run_value, track) = next++;
            }
        }
        if (at_end) {
            MEM_W(run, track) = 0;
            ctx->r2 = 0;
            return;
        }
    }
    const int32_t count = MEM_W(run_count, track);
    int8_t value;
    if (count < 0) {
        MEM_W(run_count, track) = count + 1;
        if (count + 1 == 0) MEM_W(run, track) = 0;
        value = MEM_B(0, gpr(next++));
    } else {
        value = MEM_B(0, gpr(MEM_W(run_value, track)));
        if (count != 0) MEM_W(run_count, track) = count - 1;
        else MEM_W(run, track) = 0;
    }
    MEM_W(stream_next, MEM_W(track_stream, track)) = next;
    MEM_B(0, out) = value;
    ctx->r2 = 1;
}

// recording_close_track_run(track): writes the count of an unfinished run.
extern "C" void recording_close_track_run(uint8_t* rdram, recomp_context* ctx) {
    if (MEM_W(run, ctx->r4) != 0) close_run(rdram, ctx->r4);
}

// recording_close_player_runs(player): the same for both tracks.
extern "C" void recording_close_player_runs(uint8_t* rdram, recomp_context* ctx) {
    const gpr player = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(recording_close_track_run, ADD32(player, action_track));
    frame.call(recording_close_track_run, ADD32(player, steering_track));
}

// recording_flush(recorder): writes out what the tracks hold back, by adding
// two idle samples, and closes their runs.
extern "C" void recording_flush(uint8_t* rdram, recomp_context* ctx) {
    const gpr recorder = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    for (int i = 0; i < look_ahead - 1; ++i)
        each_recorded(rdram, recorder, [&](int, gpr player) { frame.call(recording_record_player, player, 0); });
    each_recorded(rdram, recorder, [&](int, gpr player) { frame.call(recording_close_player_runs, player); });
}

// recording_set_track_stream(track, stream): the stream it writes to or plays.
extern "C" void recording_set_track_stream(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(track_stream, ctx->r4) = ctx->r5;
}

// recording_set_player_stream(player, stream): the same for both tracks.
extern "C" void recording_set_player_stream(uint8_t* rdram, recomp_context* ctx) {
    const gpr player = ctx->r4, shared = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(recording_set_track_stream, ADD32(player, steering_track), shared);
    frame.call(recording_set_track_stream, ADD32(player, action_track), shared);
}

// recording_setup_stream(stream, buffer, bytes): an empty stream in this buffer.
extern "C" void recording_setup_stream(uint8_t* rdram, recomp_context* ctx) {
    const gpr out = ctx->r4, buffer = ctx->r5;
    MEM_W(stream_start, out) = buffer;
    MEM_W(stream_end, out) = ADD32(buffer, ctx->r6);
    MEM_W(stream_read_end, out) = buffer;
}

// recording_setup_recorder(recorder, buffer, bytes, 0): gives the recorder its stream.
// The masks at +74 and +78 are set before.
extern "C" void recording_setup_recorder(uint8_t* rdram, recomp_context* ctx) {
    const gpr recorder = ctx->r4, buffer = ctx->r5, bytes = ctx->r6, last = ctx->r7;
    wdc_require_guest_range(recorder, recorder_bytes, 4);
    const gpr shared = ADD32(recorder, stream);
    const Frame frame(rdram, ctx, 0x30);
    frame.call(recording_setup_stream, shared, buffer, bytes);
    each_recorded(rdram, recorder, [&](int, gpr player) { frame.call(recording_set_player_stream, player, shared); });
    MEM_W(unknown_7C, recorder) = last;
}

// recording_rewind_track(track): back to before the first sample.
extern "C" void recording_rewind_track(uint8_t* rdram, recomp_context* ctx) {
    for (int field : {run_value, run, waiting}) MEM_W(field, ctx->r4) = 0;
}

// recording_rewind_player(player): the same for both tracks.
extern "C" void recording_rewind_player(uint8_t* rdram, recomp_context* ctx) {
    const gpr player = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(recording_rewind_track, ADD32(player, steering_track));
    frame.call(recording_rewind_track, ADD32(player, action_track));
}

// recording_rewind_stream(stream): back to its start.
extern "C" void recording_rewind_stream(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(stream_next, ctx->r4) = MEM_W(stream_start, ctx->r4);
}

// recording_rewind_recorder(recorder): rewinds the stream and every track.
extern "C" void recording_rewind_recorder(uint8_t* rdram, recomp_context* ctx) {
    const gpr recorder = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(recording_rewind_stream, ADD32(recorder, stream));
    each_recorded(rdram, recorder, [&](int, gpr player) { frame.call(recording_rewind_player, player); });
    MEM_W(samples, recorder) = 0;
}

// recording_record_player(player, controller record or 0): adds the record's driving
// actions and steering, or idle controls. Returns 0 when the stream is full.
extern "C" void recording_record_player(uint8_t* rdram, recomp_context* ctx) {
    const gpr player = ctx->r4, record = ctx->r5;
    const bool idle = int32_t(record) == 0;
    const Frame frame(rdram, ctx, 0x18);
    const int8_t held = idle ? 0 : uint32_t(MEM_W(actions, record)) >> action_shift;
    bool written = frame.call(recording_record_track_sample, ADD32(player, action_track), held) != 0;
    if (written) written = frame.call(recording_record_track_sample, ADD32(player, steering_track), idle ? 0 : int(MEM_B(raw_steering, record))) != 0;
    ctx->r2 = written;
}

// recording_play_player(player, controller record): puts the next sample in place of
// the record's driving actions and steering. At the end of the recording they
// are idle and it returns 0.
extern "C" void recording_play_player(uint8_t* rdram, recomp_context* ctx) {
    const gpr player = ctx->r4, record = ctx->r5;
    const Frame frame(rdram, ctx, 0x30);
    const gpr held = frame.local(0x2F), steered = frame.local(0x2E);
    int32_t playing = frame.call(recording_play_track_sample, ADD32(player, action_track), held);
    playing &= int32_t(frame.call(recording_play_track_sample, ADD32(player, steering_track), steered));
    const uint32_t others = MEM_W(actions, record) & ~recorded_actions;
    MEM_W(actions, record) = playing != 0 ? others | MEM_BU(0, held) << action_shift : others;
    MEM_B(raw_steering, record) = playing != 0 ? int(MEM_B(0, steered)) : 0;
    wdc::guest::store_float(rdram, record, steering, frame.call_float(stick_units_to_fraction, record, int(MEM_B(raw_steering, record))));
    ctx->r2 = playing;
}

// recording_place_buffers(top): takes the two recording buffers from below `top` and
// returns what is left.
extern "C" void recording_place_buffers(uint8_t* rdram, recomp_context* ctx) {
    const int32_t first = ADD32(ctx->r4, -2 * buffer_bytes);
    MEM_W(0, buffers) = first;
    MEM_W(4, buffers) = first + buffer_bytes;
    ctx->r2 = first;
}

// recording_record_step(recorder, controller records): records one step. A player
// who has finished is recorded with idle controls.
extern "C" void recording_record_step(uint8_t* rdram, recomp_context* ctx) {
    const gpr recorder = ctx->r4, records = ctx->r5;
    const Frame frame(rdram, ctx, 0x30);
    each_recorded(rdram, recorder, [&](int i, gpr player) {
        const bool drives = MEM_W(active, recorder) & (1 << i);
        frame.call(recording_record_player, player, drives ? ADD32(records, i * record_bytes) : 0);
    });
    MEM_W(samples, recorder) = MEM_W(samples, recorder) + 1;
}

// recording_play_step(recorder, controller records): plays one step back into the
// records. A player who has finished gets idle controls.
extern "C" void recording_play_step(uint8_t* rdram, recomp_context* ctx) {
    const gpr recorder = ctx->r4, records = ctx->r5;
    const Frame frame(rdram, ctx, 0x48);
    each_recorded(rdram, recorder, [&](int i, gpr player) {
        const gpr record = ADD32(records, i * record_bytes);
        frame.call(recording_play_player, player, record);
        if (MEM_W(active, recorder) & (1 << i)) return;
        MEM_B(raw_steering, record) = 0;
        wdc::guest::store_float(rdram, record, steering, 0.0f);
        MEM_W(actions, record) = MEM_W(actions, record) & ~recorded_actions;
    });
    MEM_W(samples, recorder) = MEM_W(samples, recorder) + 1;
}

// recording_reserve_length(stream): starts after the word for the length.
extern "C" void recording_reserve_length(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(stream_next, ctx->r4) = MEM_W(stream_start, ctx->r4) + length_bytes;
}

// recording_write_length(stream): writes the length and prints it ("DEREK!").
extern "C" void recording_write_length(uint8_t* rdram, recomp_context* ctx) {
    const gpr out = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    const int32_t start = MEM_W(stream_start, out);
    MEM_W(0, gpr(start)) = MEM_W(stream_next, out) - start;
    frame.call(sdk_rmonPrintf_empty, address(0x8009A140), MEM_W(stream_next, out) - MEM_W(stream_start, out));
}

// recording_open(stream): opens a recording for playback, from the length it
// starts with.
extern "C" void recording_open(uint8_t* rdram, recomp_context* ctx) {
    const gpr source = ctx->r4;
    const int32_t start = MEM_W(stream_start, source);
    MEM_W(stream_next, source) = start + length_bytes;
    MEM_W(stream_read_end, source) = MEM_W(0, gpr(start)) + start;
}

// recording_start(recorder): starts recording.
extern "C" void recording_start(uint8_t* rdram, recomp_context* ctx) {
    const gpr recorder = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(recording_rewind_recorder, recorder);
    frame.call(recording_reserve_length, ADD32(recorder, stream));
    MEM_W(0, recording) = 1;
}
