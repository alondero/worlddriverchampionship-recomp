#include "game_audio.h"
#include "game_audio_hooks.h"
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_texts.h"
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
using wdc::guest::argument;
using wdc::guest::address;
using wdc::guest::Frame;
using wdc::audio::LoopPart, wdc::audio::MixBlock, wdc::audio::MixPart, wdc::audio::Sample, wdc::audio::Voice;

constexpr int voices = 10;
constexpr int merge_all = -1, merge_pitch = 1, merge_volume = 2;

// 32 buffers of coded sample data, filled from the cartridge in turn.
constexpr int buffer_bytes = 0x798, shortest_read = 0x3E8, buffer_count = 32;
constexpr uint32_t request_bytes = 0x18; // OSIoMesg[32]

// The mixer's plans: blocks of up to 128 samples, see src/game_audio_build.cpp.
constexpr uint32_t plan_bytes = 40 * MixBlock::bytes;

gpr half(int32_t index) { return address(globals::voice_halves.address + uint32_t(index) * Voice::half_bytes); }
gpr element(uint32_t array, int32_t index) { return address(array + uint32_t(index) * 4); }
gpr buffer(int32_t index) { return ADD32(globals::sample_data, index * buffer_bytes); }
// The pending half of a sound channel. The ROM keeps the half's number in 16 bits.
gpr channel(gpr number) { return half(uint16_t(uint16_t(number) * 2 + 1)); }

gpr next_block(uint8_t* rdram) {
    const int32_t filling = globals::mix_plan_index(rdram);
    return address(globals::mix_plans.address + uint32_t(filling) * plan_bytes +
        uint32_t(MEM_W(filling * 4, globals::mix_plan_blocks)) * uint32_t(MixBlock::bytes));
}
}

// voice_load_decoding_tables(instrument, sample's cartridge address): loads the decoding
// tables. A sample is its length, the tables, then coded data.
extern "C" void voice_load_decoding_tables(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t sample = uint32_t(ctx->r5);
    const gpr entry = address(globals::music_samples.address + uint32_t(uint16_t(ctx->r4)) * uint32_t(Sample::bytes));
    wdc_require_guest_range(entry, Sample::bytes, 4);
    const Frame frame(rdram, ctx, 0x40);
    const gpr samples = frame.local(0x38);
    frame.call(osPiReadIo_recomp, sample, samples);
    MEM_W(Sample::rom, entry) = sample + 4 + Sample::table_bytes;
    MEM_W(Sample::length, entry) = AT_W(samples);
    frame.call(osInvalDCache_recomp, entry, Sample::table_bytes);
    frame.call(osPiStartDma_recomp, globals::cartridge_requests, 1, 0, sample + 4, entry, Sample::table_bytes, globals::cartridge_reads_done);
    frame.call(osRecvMesg_recomp, globals::cartridge_reads_done, 0, 1);
}

// sound_channel_start_sample(channel, instrument, loops): starts a sample from its
// beginning, at its own pitch and the effects volume. An uncalled variant that
// starts within the sample follows at 80042934.
extern "C" void sound_channel_start_sample(uint8_t* rdram, recomp_context* ctx) {
    const gpr voice = channel(ctx->r4);
    const gpr sample = address(globals::music_samples.address + uint32_t(uint16_t(ctx->r5)) * uint32_t(Sample::bytes));
    wdc_require_guest_range(voice, Voice::half_bytes, 4);
    wdc_require_guest_range(sample, Sample::bytes, 4);
    const int16_t volume = int16_t(int32_t(uint32_t(globals::effects_volume(rdram)) << 14) >> 5);
    MEM_W(Voice::pitch, voice) = 0x10000;
    MEM_W(Voice::position, voice) = 0;
    MEM_H(Voice::fraction, voice) = 0;
    MEM_W(Voice::unknown_18, voice) = 0;
    MEM_H(Voice::unknown_20, voice) = 0;
    MEM_W(Voice::data, voice) = MEM_W(Sample::rom, sample);
    MEM_H(Voice::left, voice) = volume;
    MEM_H(Voice::right, voice) = volume;
    MEM_W(Voice::sample, voice) = sample;
    MEM_H(Voice::merge, voice) = merge_all;
    MEM_W(Voice::loops, voice) = ctx->r6;
    MEM_W(Voice::length, voice) = MEM_W(Sample::length, sample);
}

// sound_channel_is_idle(channel): whether nothing plays on it.
extern "C" void sound_channel_is_idle(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(Voice::pitch, half(uint16_t(ctx->r4) * 2)) == 0;
}

// sound_channel_set_pitch(channel, 16.16 pitch): 0 stops the channel.
extern "C" void sound_channel_set_pitch(uint8_t* rdram, recomp_context* ctx) {
    const gpr voice = channel(ctx->r4);
    wdc_require_guest_range(voice, Voice::half_bytes, 4);
    MEM_W(Voice::pitch, voice) = ctx->r5;
    MEM_H(Voice::merge, voice) |= merge_pitch;
}

// sound_channel_set_volumes(channel, left, right): volumes, scaled by the setting.
extern "C" void sound_channel_set_volumes(uint8_t* rdram, recomp_context* ctx) {
    const gpr voice = channel(ctx->r4);
    wdc_require_guest_range(voice, Voice::half_bytes, 4);
    const auto scaled = [&](gpr volume) { return int16_t(int32_t(uint16_t(volume) * uint32_t(globals::effects_volume(rdram))) >> 5); };
    MEM_H(Voice::left, voice) = scaled(ctx->r5);
    MEM_H(Voice::right, voice) = scaled(ctx->r6);
    MEM_H(Voice::merge, voice) |= merge_volume;
}

// voices_silence_all(): silences every voice. `decoder_state`, the decoder's memory, stays.
extern "C" void voices_silence_all(uint8_t* rdram, recomp_context*) {
    for (int i = 0; i < voices * 2; ++i) {
        const gpr voice = half(i);
        for (int field : {Voice::sample, Voice::position, Voice::pitch, Voice::data, Voice::unknown_18, Voice::length, Voice::loops}) MEM_W(field, voice) = 0;
        for (int field : {Voice::fraction, Voice::left, Voice::right, Voice::unknown_20, Voice::unknown_22, Voice::merge}) MEM_H(field, voice) = 0;
    }
}

// voice_empty_idle_mix_plan(): empties the plan the mixer is not filling.
extern "C" void voice_empty_idle_mix_plan(uint8_t* rdram, recomp_context*) {
    MEM_W((globals::mix_plan_index(rdram) ^ 1) * 4, globals::mix_plan_blocks) = 0;
}

// voice_read_sample_data(voice half, first byte, bytes): reads the part of its
// sample from `first` on into the next free buffer. Near the end it reads what
// is left; a looping voice may need more than that, up to `bytes`.
extern "C" void voice_read_sample_data(uint8_t* rdram, recomp_context* ctx) {
    const int32_t index = ctx->r4, first = ctx->r5, needed = ctx->r6;
    const gpr voice = half(index);
    wdc_require_guest_index(index, voices * 2);
    const Frame frame(rdram, ctx, 0x38);
    const int32_t coded = (int32_t((MEM_W(Voice::length, voice) + 0x1F) & ~0x1F) >> 4) * 9;
    int32_t bytes = buffer_bytes;
    if (coded < first + buffer_bytes) {
        bytes = coded - first;
        if (!(MEM_W(Voice::loops, voice) & 1) || bytes < needed) bytes = needed;
        if (bytes == 0) return;
    }
    int32_t taken = AT_W(element(globals::sample_buffers_free.address, globals::sample_buffer_free_cursor(rdram)));
    globals::sample_buffer_free_cursor(rdram) = globals::sample_buffer_free_cursor(rdram) + 1;
    if (taken < 0) {
        frame.call(sdk_rmonPrintf_empty, rom_text::error_insufficient_free_buffers);
        taken = 0;
    }
    wdc_require_guest_index(taken, buffer_count);
    AT_W(element(globals::unknown_D5A58.address, taken)) = 0;
    if (bytes < shortest_read) bytes = shortest_read;
    const int32_t source = MEM_W(Voice::data, voice) + first;
    AT_W(element(globals::sample_buffer_filled.address, taken)) = bytes;
    AT_W(element(globals::sample_buffer_start.address, taken)) = source;
    AT_W(element(globals::voice_buffers.address, index >> 1)) = taken;
    const gpr request = address(globals::voice_read_requests.address + uint32_t(globals::voice_next_request(rdram)) * request_bytes);
    globals::voice_next_request(rdram) = globals::voice_next_request(rdram) + 1;
    frame.call(osPiStartDma_recomp, request, 1, 0, source, buffer(taken), bytes, globals::voice_reads_done);
    globals::voice_next_request(rdram) = globals::voice_next_request(rdram) & 0x1F;
    globals::mix_reads_started(rdram) = globals::mix_reads_started(rdram) + 1;
    if (globals::sample_buffer_free_cursor(rdram) >= buffer_count) globals::sample_buffer_free_cursor(rdram) = 0;
}

// voice_find_sample_in_ram(voice half, first byte, bytes): where that part of the
// sample is in RAM. Reads it when the voice's buffer does not hold it all.
extern "C" void voice_find_sample_in_ram(uint8_t* rdram, recomp_context* ctx) {
    const int32_t index = ctx->r4, first = ctx->r5, bytes = ctx->r6;
    wdc_require_guest_index(index, voices * 2);
    const Frame frame(rdram, ctx, 0x28);
    const gpr held = element(globals::voice_buffers.address, index >> 1);
    const int32_t current = AT_W(held);
    wdc_require_guest_index(current, buffer_count);
    const uint32_t start = AT_W(element(globals::sample_buffer_start.address, current));
    const uint32_t wanted = MEM_W(Voice::data, half(index)) + first;
    if (wanted >= start && uint32_t(AT_W(element(globals::sample_buffer_filled.address, current))) + start >= wanted + bytes) {
        MEM_B(current, globals::sample_buffer_used) = 1;
        ctx->r2 = ADD32(buffer(current), wanted - start);
        return;
    }
    frame.call(voice_read_sample_data, index, first, bytes);
    const int32_t filled = AT_W(held);
    wdc_require_guest_index(filled, buffer_count);
    MEM_B(filled, globals::sample_buffer_used) = 1;
    ctx->r2 = buffer(filled);
}

// voice_start_mix_block(ring offset, samples): starts the plan's next block.
extern "C" void voice_start_mix_block(uint8_t* rdram, recomp_context* ctx) {
    const gpr block = next_block(rdram);
    wdc_require_guest_range(block, MixBlock::bytes, 4);
    MEM_H(MixBlock::samples, block) = ctx->r5;
    MEM_H(MixBlock::ring_offset, block) = ctx->r4;
}

// voice_add_to_mix_block(voice, start, data, restart, state): adds a voice to the
// block, with no second part.
extern "C" void voice_add_to_mix_block(uint8_t* rdram, recomp_context* ctx) {
    const int32_t index = ctx->r4;
    wdc_require_guest_index(index, voices);
    const gpr block = next_block(rdram), voice = half(index * 2), part = ADD32(block, index * MixPart::bytes);
    wdc_require_guest_range(block, MixBlock::bytes, 4);
    const int32_t voice_state = argument(rdram, ctx, 5);
    MEM_W(MixBlock::parts + MixPart::restart, part) = ctx->r7;
    MEM_W(MixBlock::parts + MixPart::decoder_state, part) = voice_state;
    const auto volume = [&](int16_t value) { return wdc::audio::hooks::volume ? wdc::audio::hooks::volume(rdram, index, value) : value; };
    MEM_H(MixBlock::parts + MixPart::left, part) = volume(MEM_H(Voice::left, voice));
    MEM_H(MixBlock::parts + MixPart::right, part) = volume(MEM_H(Voice::right, voice));
    MEM_W(MixBlock::parts + MixPart::start, part) = ctx->r5;
    MEM_W(MixBlock::parts + MixPart::data, part) = ctx->r6;
    MEM_W(MixBlock::parts + MixPart::pitch, part) = MEM_W(Voice::pitch, voice);
    MEM_W(MixBlock::parts + MixPart::sample, part) = MEM_W(Voice::sample, voice);
    MEM_H(MixBlock::loop_parts + LoopPart::samples, ADD32(block, index * LoopPart::bytes)) = 0;
}

// voice_add_loop_second_part(voice, start, data): the voice's second part, after its
// sample starts over within the block.
extern "C" void voice_add_loop_second_part(uint8_t* rdram, recomp_context* ctx) {
    const int32_t index = ctx->r4;
    wdc_require_guest_index(index, voices);
    const gpr part = ADD32(next_block(rdram), index * LoopPart::bytes);
    wdc_require_guest_range(part, MixBlock::loop_parts + LoopPart::bytes, 4);
    MEM_W(MixBlock::loop_parts + LoopPart::start, part) = ctx->r5;
    MEM_W(MixBlock::loop_parts + LoopPart::data, part) = ctx->r6;
}
