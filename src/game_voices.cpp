#include "guest_call.h"
#include "guest_memory.h"

#include <initializer_list>

extern "C" {
void sound_channel_set_pitch(uint8_t*, recomp_context*); // channel, pitch
void sound_channel_set_volumes(uint8_t*, recomp_context*); // channel, left, right volume
void voice_read_sample_data(uint8_t*, recomp_context*); // voice, first byte, bytes: starts a sample read
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // debug print
void osInvalDCache_recomp(uint8_t*, recomp_context*);
void osPiReadIo_recomp(uint8_t*, recomp_context*);
void osPiStartDma_recomp(uint8_t*, recomp_context*);
void osRecvMesg_recomp(uint8_t*, recomp_context*);
}

// The mixer's voices, their samples and the sample buffers. audio_update_voices_and_plan
// (src/game_audio_build.cpp) plays the voices. A sound channel is an odd
// voice's pending half: writing it and setting `merge` bits hands the change
// to the mixer at its next block. Game thread; fixed USA addresses.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;

constexpr uint32_t voice_halves = 0x800D47B0, half_bytes = 0x30; // live and pending halves of 10 voices
constexpr int voices = 10;
constexpr int instrument = 0x0, state = 0x4, position = 0x8, fraction = 0xC, pitch = 0x10, data = 0x14,
    unused_word = 0x18, left = 0x1C, right = 0x1E, unused_half = 0x20, unused_flag = 0x22, merge = 0x24,
    length = 0x28, loops = 0x2C;
constexpr int merge_all = -1, merge_pitch = 1, merge_volume = 2;
constexpr gpr effects_volume = address(0x8009297C); // s32, 0 to 64

// An instrument: 0x80 bytes of BOSS decoding tables, then where the sample is.
constexpr uint32_t instruments = 0x800CAFB0, instrument_bytes = 0x98;
constexpr int table_bytes = 0x80, sample_rom = 0x80, sample_length = 0x84;

// 32 buffers of coded sample data, filled from the cartridge in turn.
constexpr gpr sample_data = address(0x803E0000);
constexpr int buffer_bytes = 0x798, shortest_read = 0x3E8, buffer_count = 32;
constexpr uint32_t free_buffers = 0x800D5890;  // s32[32], a queue; -1 past the end
constexpr gpr free_cursor = address(0x800D588C);
constexpr uint32_t buffer_used = 0x800D5910;   // u8[32]
constexpr uint32_t voice_buffer = 0x800D59B0;  // s32[10]
constexpr uint32_t buffer_start = 0x800D59D8, buffer_idle = 0x800D5A58, buffer_filled = 0x800D5AD8; // u32[32] each
constexpr uint32_t read_requests = 0x800D4B78, request_bytes = 0x18; // OSIoMesg[32]
constexpr gpr next_request = address(0x800928B0);
constexpr gpr reads_done = address(0x800D4EA0), reads_started = address(0x800DE618);
constexpr gpr buffers_exhausted = address(0x8009D5D0);

// The mixer's plans: blocks of up to 128 samples, see src/game_audio_build.cpp.
constexpr gpr plan = address(0x800928B4), plan_blocks = address(0x800928B8);
constexpr uint32_t plans = 0x800D5B58, block_bytes = 0x1BC, plan_bytes = 0x4560;
constexpr int voice_part = 0x1C, second_part = 0x10; // strides within a block

gpr half(int32_t index) { return address(voice_halves + uint32_t(index) * half_bytes); }
gpr element(uint32_t array, int32_t index) { return address(array + uint32_t(index) * 4); }
gpr buffer(int32_t index) { return ADD32(sample_data, index * buffer_bytes); }
// The pending half of a sound channel. The ROM keeps the half's number in 16 bits.
gpr channel(gpr number) { return half(uint16_t(uint16_t(number) * 2 + 1)); }

gpr next_block(uint8_t* rdram) {
    const int32_t filling = MEM_W(0, plan);
    return address(plans + uint32_t(filling) * plan_bytes +
        uint32_t(MEM_W(filling * 4, plan_blocks)) * block_bytes);
}
}

// voice_load_decoding_tables(instrument, sample's cartridge address): loads the decoding
// tables. A sample is its length, the tables, then coded data.
extern "C" void voice_load_decoding_tables(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr request = address(0x800AA618), done = address(0x800A90E8);
    const uint32_t sample = uint32_t(ctx->r5);
    const gpr entry = address(instruments + uint32_t(uint16_t(ctx->r4)) * instrument_bytes);
    wdc_require_guest_range(entry, instrument_bytes, 4);
    const Frame frame(rdram, ctx, 0x40);
    const gpr samples = frame.local(0x38);
    frame.call(osPiReadIo_recomp, sample, samples);
    MEM_W(sample_rom, entry) = sample + 4 + table_bytes;
    MEM_W(sample_length, entry) = MEM_W(0, samples);
    frame.call(osInvalDCache_recomp, entry, table_bytes);
    frame.call(osPiStartDma_recomp, request, 1, 0, sample + 4, entry, table_bytes, done);
    frame.call(osRecvMesg_recomp, done, 0, 1);
}

// sound_channel_start_sample(channel, instrument, loops): starts a sample from its
// beginning, at its own pitch and the effects volume. An uncalled variant that
// starts within the sample follows at 80042934.
extern "C" void sound_channel_start_sample(uint8_t* rdram, recomp_context* ctx) {
    const gpr voice = channel(ctx->r4);
    const gpr sample = address(instruments + uint32_t(uint16_t(ctx->r5)) * instrument_bytes);
    wdc_require_guest_range(voice, half_bytes, 4);
    wdc_require_guest_range(sample, instrument_bytes, 4);
    const int16_t volume = int16_t(int32_t(uint32_t(MEM_W(0, effects_volume)) << 14) >> 5);
    MEM_W(pitch, voice) = 0x10000;
    MEM_W(position, voice) = 0;
    MEM_H(fraction, voice) = 0;
    MEM_W(unused_word, voice) = 0;
    MEM_H(unused_half, voice) = 0;
    MEM_W(data, voice) = MEM_W(sample_rom, sample);
    MEM_H(left, voice) = volume;
    MEM_H(right, voice) = volume;
    MEM_W(instrument, voice) = sample;
    MEM_H(merge, voice) = merge_all;
    MEM_W(loops, voice) = ctx->r6;
    MEM_W(length, voice) = MEM_W(sample_length, sample);
}

// sound_channel_is_idle(channel): whether nothing plays on it.
extern "C" void sound_channel_is_idle(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(pitch, half(uint16_t(ctx->r4) * 2)) == 0;
}

// sound_channel_set_pitch(channel, 16.16 pitch): 0 stops the channel.
extern "C" void sound_channel_set_pitch(uint8_t* rdram, recomp_context* ctx) {
    const gpr voice = channel(ctx->r4);
    wdc_require_guest_range(voice, half_bytes, 4);
    MEM_W(pitch, voice) = ctx->r5;
    MEM_H(merge, voice) |= merge_pitch;
}

// sound_channel_set_volumes(channel, left, right): volumes, scaled by the setting.
extern "C" void sound_channel_set_volumes(uint8_t* rdram, recomp_context* ctx) {
    const gpr voice = channel(ctx->r4);
    wdc_require_guest_range(voice, half_bytes, 4);
    const auto scaled = [&](gpr volume) { return int16_t(int32_t(uint16_t(volume) * uint32_t(MEM_W(0, effects_volume))) >> 5); };
    MEM_H(left, voice) = scaled(ctx->r5);
    MEM_H(right, voice) = scaled(ctx->r6);
    MEM_H(merge, voice) |= merge_volume;
}

// voices_silence_all(): silences every voice. `state`, the decoder's memory, stays.
extern "C" void voices_silence_all(uint8_t* rdram, recomp_context*) {
    for (int i = 0; i < voices * 2; ++i) {
        const gpr voice = half(i);
        for (int field : {instrument, position, pitch, data, unused_word, length, loops}) MEM_W(field, voice) = 0;
        for (int field : {fraction, left, right, unused_half, unused_flag, merge}) MEM_H(field, voice) = 0;
    }
}

// voice_empty_idle_mix_plan(): empties the plan the mixer is not filling.
extern "C" void voice_empty_idle_mix_plan(uint8_t* rdram, recomp_context*) {
    MEM_W((MEM_W(0, plan) ^ 1) * 4, plan_blocks) = 0;
}

// voice_read_sample_data(voice half, first byte, bytes): reads the part of its
// sample from `first` on into the next free buffer. Near the end it reads what
// is left; a looping voice may need more than that, up to `bytes`.
extern "C" void voice_read_sample_data(uint8_t* rdram, recomp_context* ctx) {
    const int32_t index = ctx->r4, first = ctx->r5, needed = ctx->r6;
    const gpr voice = half(index);
    wdc_require_guest_index(index, voices * 2);
    const Frame frame(rdram, ctx, 0x38);
    const int32_t coded = (int32_t((MEM_W(length, voice) + 0x1F) & ~0x1F) >> 4) * 9;
    int32_t bytes = buffer_bytes;
    if (coded < first + buffer_bytes) {
        bytes = coded - first;
        if (!(MEM_W(loops, voice) & 1) || bytes < needed) bytes = needed;
        if (bytes == 0) return;
    }
    int32_t taken = MEM_W(0, element(free_buffers, MEM_W(0, free_cursor)));
    MEM_W(0, free_cursor) = MEM_W(0, free_cursor) + 1;
    if (taken < 0) {
        frame.call(sdk_rmonPrintf_empty, buffers_exhausted);
        taken = 0;
    }
    wdc_require_guest_index(taken, buffer_count);
    MEM_W(0, element(buffer_idle, taken)) = 0;
    if (bytes < shortest_read) bytes = shortest_read;
    const int32_t source = MEM_W(data, voice) + first;
    MEM_W(0, element(buffer_filled, taken)) = bytes;
    MEM_W(0, element(buffer_start, taken)) = source;
    MEM_W(0, element(voice_buffer, index >> 1)) = taken;
    const gpr request = address(read_requests + uint32_t(MEM_W(0, next_request)) * request_bytes);
    MEM_W(0, next_request) = MEM_W(0, next_request) + 1;
    frame.call(osPiStartDma_recomp, request, 1, 0, source, buffer(taken), bytes, reads_done);
    MEM_W(0, next_request) = MEM_W(0, next_request) & 0x1F;
    MEM_W(0, reads_started) = MEM_W(0, reads_started) + 1;
    if (MEM_W(0, free_cursor) >= buffer_count) MEM_W(0, free_cursor) = 0;
}

// voice_find_sample_in_ram(voice half, first byte, bytes): where that part of the
// sample is in RAM. Reads it when the voice's buffer does not hold it all.
extern "C" void voice_find_sample_in_ram(uint8_t* rdram, recomp_context* ctx) {
    const int32_t index = ctx->r4, first = ctx->r5, bytes = ctx->r6;
    wdc_require_guest_index(index, voices * 2);
    const Frame frame(rdram, ctx, 0x28);
    const gpr held = element(voice_buffer, index >> 1);
    const int32_t current = MEM_W(0, held);
    wdc_require_guest_index(current, buffer_count);
    const uint32_t start = MEM_W(0, element(buffer_start, current));
    const uint32_t wanted = MEM_W(data, half(index)) + first;
    if (wanted >= start && uint32_t(MEM_W(0, element(buffer_filled, current))) + start >= wanted + bytes) {
        MEM_B(current, address(buffer_used)) = 1;
        ctx->r2 = ADD32(buffer(current), wanted - start);
        return;
    }
    frame.call(voice_read_sample_data, index, first, bytes);
    const int32_t filled = MEM_W(0, held);
    wdc_require_guest_index(filled, buffer_count);
    MEM_B(filled, address(buffer_used)) = 1;
    ctx->r2 = buffer(filled);
}

// voice_start_mix_block(ring offset, samples): starts the plan's next block.
extern "C" void voice_start_mix_block(uint8_t* rdram, recomp_context* ctx) {
    const gpr block = next_block(rdram);
    wdc_require_guest_range(block, block_bytes, 4);
    MEM_H(0, block) = ctx->r5;
    MEM_H(2, block) = ctx->r4;
}

// voice_add_to_mix_block(voice, start, data, restart, state): adds a voice to the
// block, with no second part.
extern "C" void voice_add_to_mix_block(uint8_t* rdram, recomp_context* ctx) {
    const int32_t index = ctx->r4;
    wdc_require_guest_index(index, voices);
    const gpr block = next_block(rdram), voice = half(index * 2), part = ADD32(block, index * voice_part);
    wdc_require_guest_range(block, block_bytes, 4);
    const int32_t voice_state = MEM_W(0x10, ctx->r29);
    MEM_W(0x18, part) = ctx->r7;
    MEM_W(0x4, part) = voice_state;
    MEM_H(0x1C, part) = MEM_H(left, voice);
    MEM_H(0x1E, part) = MEM_H(right, voice);
    MEM_W(0x10, part) = ctx->r5;
    MEM_W(0xC, part) = ctx->r6;
    MEM_W(0x8, part) = MEM_W(pitch, voice);
    MEM_W(0x14, part) = MEM_W(instrument, voice);
    MEM_H(0x128, ADD32(block, index * second_part)) = 0;
}

// voice_add_loop_second_part(voice, start, data): the voice's second part, after its
// sample starts over within the block.
extern "C" void voice_add_loop_second_part(uint8_t* rdram, recomp_context* ctx) {
    const int32_t index = ctx->r4;
    wdc_require_guest_index(index, voices);
    const gpr part = ADD32(next_block(rdram), index * second_part);
    wdc_require_guest_range(part, 0x12C, 4);
    MEM_W(0x120, part) = ctx->r5;
    MEM_W(0x11C, part) = ctx->r6;
}
