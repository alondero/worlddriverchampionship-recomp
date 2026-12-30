#include "game_framerate.h"
#include "guest_code.h"
#include "guest_call.h"
#include "guest_globals.h"

extern "C" {
void audio_update_voices_and_plan(uint8_t*, recomp_context*);     // ring write offset, sample count: mix
void wdc_ai_get_length(uint8_t*, recomp_context*); // bytes the DAC has left
void wdc_ai_get_status(uint8_t*, recomp_context*);
void wdc_ai_set_buffer(uint8_t*, recomp_context*); // address, bytes
void do_break(uint32_t vram);
}

// audio_retire_buffer_and_mix(), once per submitted frame on the game thread: frees the
// sample buffers no build has used for three frames, keeps the DAC looping
// over its ring, and mixes ahead of the play position. With more pictures, only
// those that count: a buffer must stay for the three audio plans.
namespace {
using wdc::guest::address;

constexpr int buffer_count = 32, busy_count = 10;

constexpr uint32_t ring_bytes = 0x4000;

// 0x55EE Hz over the update rate: stereo samples in one mixing step.
int32_t step_samples(uint8_t* rdram, uint32_t vram) {
    const int32_t updates = int32_t(globals::music_tempo(rdram)) * 2 / 5;
    if (updates == 0) do_break(vram);
    return 0x55EE / updates;
}
}

extern "C" void audio_retire_buffer_and_mix(uint8_t* rdram, recomp_context* ctx) {
    if (!wdc::framerate::counts_picture()) return;
    const wdc::guest::Frame frame(rdram, ctx, 0x20);
    for (int i = 0; i < busy_count; ++i)
        MEM_B(0, address(globals::sample_buffer_used.address + uint32_t(MEM_W(i * 4, globals::voice_buffers)))) = 1;

    int freed = 0;
    for (int i = 0; i < buffer_count; ++i) {
        const gpr idle = address(globals::sample_buffer_idle_frames.address + i * 4);
        if (MEM_BU(i, globals::sample_buffer_used) != 0) {
            MEM_W(0, idle) = 0;
            continue;
        }
        MEM_W(0, idle) = MEM_W(0, idle) + 1;
        if (uint32_t(MEM_W(0, idle)) < 3) continue;
        MEM_W(i * 4, globals::sample_buffer_start) = 0;
        MEM_W(freed++ * 4, globals::sample_buffers_free) = i;
    }
    for (int i = freed; i < buffer_count; ++i) MEM_W(i * 4, globals::sample_buffers_free) = -1;
    for (int i = 0; i < buffer_count; ++i) MEM_B(i, globals::sample_buffer_used) = 0;
    globals::sample_buffer_free_cursor(rdram) = 0;

    // A negative status means the DAC already has a second buffer queued.
    if (int32_t(frame.call(wdc_ai_get_status)) >= 0) frame.call(wdc_ai_set_buffer, globals::output_ring.address, ring_bytes);

    const uint32_t left = uint32_t(frame.call(wdc_ai_get_length));
    int32_t room = int32_t((0x3F00 - left) & (ring_bytes - 1)) - int32_t(globals::mix_write_offset(rdram));
    if (room < 0) room += ring_bytes;
    if (room > 0x2000) room = 0x2000;
    globals::mix_previous_offset(rdram) = globals::mix_write_offset(rdram);

    int32_t samples = ((room + 0x1F) & 0xFFE0) >> 2;
    int32_t step = step_samples(rdram, code::mix_first_step);
    if (step >= samples) return;
    uint32_t offset = globals::mix_write_offset(rdram);
    do {
        globals::mix_write_offset(rdram) = offset;
        frame.call(audio_update_voices_and_plan, offset, step);
        const int32_t mixed = step;
        step = step_samples(rdram, code::mix_next_step);
        offset = (uint32_t(globals::mix_write_offset(rdram)) + uint32_t(mixed) * 4) & (ring_bytes - 1);
        samples -= mixed;
    } while (step < samples);
    globals::mix_write_offset(rdram) = offset;
}
