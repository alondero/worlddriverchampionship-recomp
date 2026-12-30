#include "game_music.h"

#include <initializer_list>

extern "C" {
void memory_copy(uint8_t*, recomp_context*); // to, from, bytes: copy
void music_read_song_data(uint8_t*, recomp_context*); // to, cartridge address, unused, bytes: reads and waits
void music_load_samples(uint8_t*, recomp_context*); // common bank, song's bank: loads the sample headers
void music_load_patterns(uint8_t*, recomp_context*); // song: loads its instruments, orders and patterns
void music_tempo_hook_empty(uint8_t*, recomp_context*); // the tempo changed: nothing
void music_start_loaded_song(uint8_t*, recomp_context*); // starts the loaded song
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
void osCreateMesgQueue_recomp(uint8_t*, recomp_context*);
void osCreateThread_recomp(uint8_t*, recomp_context*);
void osInvalDCache_recomp(uint8_t*, recomp_context*);
void osPiReadIo_recomp(uint8_t*, recomp_context*);
void osPiStartDma_recomp(uint8_t*, recomp_context*);
void osRecvMesg_recomp(uint8_t*, recomp_context*);
void osSendMesg_recomp(uint8_t*, recomp_context*);
void osStartThread_recomp(uint8_t*, recomp_context*);
}

// Loading a song. The game thread fills the request and posts it; a thread of
// its own reads the song from the cartridge with the mixer's music switched off,
// and posts back. The game thread then starts the song.
namespace {
using namespace wdc::music;

constexpr int no_wait = 0, wait = 1, song_count = 19, no_song = -1;
constexpr gpr dma_done = address(0x800CA588), dma_done_slot = address(0x800CA5A0);
constexpr gpr requests = address(0x800CA5A8), request_slot = address(0x800CA5C0);
constexpr gpr finished = address(0x800CA5C8), finished_slot = address(0x800CA5E0);
constexpr gpr dma_request = address(0x800CA5E8);
constexpr gpr thread = address(0x800CA600), thread_stack_top = address(0x800CAFB0), thread_entry = address(0x80040670);
constexpr int thread_id = 20, thread_priority = 9;

// A request: cartridge addresses of the common bank, the song's bank and the song.
constexpr gpr request = address(0x800DE620);
constexpr int common_bank = 0x0, song_bank = 0x4, song_data = 0x8;
constexpr uint32_t common_samples = 0xC0F890;
constexpr gpr song_banks = address(0x800928E0), songs = address(0x8009292C); // u32[19] each
constexpr gpr last_song = address(0x80092994); // s32, -1 before the first

// A sample in a bank: this header, 0x400 bytes of decoder states if it has any,
// then its coded data.
constexpr gpr header = address(0x800C94E8);
constexpr int flags = 0x0, pcm_bytes = 0x4, header_pan = 0xC, header_note = 0x10, header_finetune = 0x11,
    header_volume = 0x12, header_kind = 0x13, header_tables = 0x14, header_states = 0x94;
constexpr int plain_bytes = 0x94, states_bytes = 0x400;
constexpr int has_states = 0x1, in_common_bank = 0x80, last_sample = -1;
constexpr uint32_t loaded_states = 0x803F4A70; // room for ten, up to the patterns

constexpr gpr patterns_text = address(0x8009D350); // "Patterns = %08x\n"

// Puts a bank's samples in the slots from 0 on. A song's bank covers the common
// one: its header and tables count, but a sample marked `in_common_bank` has no
// data of its own and keeps the slot's.
void load_bank(uint8_t* rdram, const Frame& frame, gpr at, bool covers) {
    int32_t slot = 0, states = 0;
    do {
        const gpr sample = sample_at(slot++);
        frame.call(music_read_song_data, header, at, 0, plain_bytes + states_bytes);
        MEM_W(pcm_bytes, header) = MEM_W(pcm_bytes, header) / 32 << 5;
        at = ADD32(at, MEM_W(flags, header) & has_states ? plain_bytes + states_bytes : plain_bytes);
        const int32_t coded = MEM_W(pcm_bytes, header) / 32 * 9;
        const auto shared = [&] { return covers && (MEM_W(flags, header) & in_common_bank) != 0; };
        if (!shared()) {
            MEM_W(sample_length, sample) = MEM_W(pcm_bytes, header) >> 1;
            MEM_W(sample_rom, sample) = at;
        }
        MEM_B(relative_note, sample) = MEM_B(header_note, header);
        MEM_B(finetune, sample) = MEM_B(header_finetune, header);
        MEM_B(sample_volume, sample) = MEM_B(header_volume, header);
        MEM_B(sample_kind, sample) = MEM_B(header_kind, header);
        MEM_H(sample_pan, sample) = MEM_HU(header_pan, header);
        frame.call(memory_copy, sample, ADD32(header, header_tables), tables_bytes);
        if (MEM_W(flags, header) & has_states) {
            const gpr to = address(loaded_states + uint32_t(states++) * states_bytes);
            MEM_W(offset_states, sample) = to;
            frame.call(memory_copy, to, ADD32(header, header_states), states_bytes);
        } else {
            MEM_W(offset_states, sample) = 0;
        }
        if (!shared()) at = ADD32(at, coded + (coded & 1));
    } while (MEM_W(flags, header) != last_sample);
}

// Fills the request for a song, or for the last one again. False if there is none.
bool request_song(uint8_t* rdram, int32_t number) {
    if (number == no_song) {
        number = MEM_W(0, last_song);
        if (number == no_song) return false;
    } else {
        MEM_W(0, last_song) = number;
    }
    wdc_require_guest_index(number, song_count);
    MEM_W(common_bank, request) = common_samples;
    MEM_W(song_bank, request) = MEM_W(number * 4, song_banks);
    MEM_W(song_data, request) = MEM_W(number * 4, songs);
    return true;
}

// Clears the channels and goes to the song's first row. The arrays without a
// name are only ever cleared.
void clear_channel(uint8_t* rdram, int channel) {
    for (uint32_t array : {volume, instrument, note, triggered, offset_given, slide_speed, vibrato_position,
            vibrato_speed, vibrato_depth, tremolo_position, tremolo_speed, tremolo_depth, waveforms, 0x800C93B8u,
            0x800C9444u, 0x800C944Cu, 0x800C9454u, 0x800C945Cu, 0x800C94ACu, 0x800C94B4u, 0x800C94BCu, 0x800C94D4u})
        MEM_B(0, bytes(array, channel)) = 0;
    for (uint32_t array : {period, note_period, sample_offset, slide_target}) MEM_H(0, halves(array, channel)) = 0;
    MEM_H(0, halves(panning, channel)) = 0x80;
}
void rewind(uint8_t* rdram) {
    MEM_H(0, current_row) = 0;
    MEM_H(0, current_order) = 0;
    MEM_W(0, next_row) = first_row(rdram, 0);
    MEM_B(0, pattern_delay) = 0;
}
}

// music_load_thread_entry(): the loading thread. The guest thread owns its stack.
extern "C" void music_load_thread_entry(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    const gpr message = frame.local(0x2C);
    const auto asked = [&](int field) { return MEM_W(field, MEM_W(0, message)); };
    for (;;) {
        frame.call(osRecvMesg_recomp, requests, message, wait);
        if (MEM_W(0, music_enabled) != 0) MEM_W(0, music_enabled) = 0;
        frame.call(music_load_samples, asked(common_bank), asked(song_bank));
        frame.call(music_load_patterns, asked(song_data));
        frame.call(osSendMesg_recomp, finished, 0, wait);
    }
}

// music_load_create_thread(): creates the loading thread and its three queues of one message.
extern "C" void music_load_create_thread(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    frame.call(osCreateMesgQueue_recomp, dma_done, dma_done_slot, 1);
    frame.call(osCreateMesgQueue_recomp, requests, request_slot, 1);
    frame.call(osCreateMesgQueue_recomp, finished, finished_slot, 1);
    frame.call(osCreateThread_recomp, thread, thread_id, thread_entry, 0, thread_stack_top, thread_priority);
    frame.call(osStartThread_recomp, thread);
}

// music_read_song_data(to, cartridge address, unused, bytes): reads and waits.
extern "C" void music_read_song_data(uint8_t* rdram, recomp_context* ctx) {
    const gpr to = ctx->r4, from = ctx->r5, size = ctx->r7;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(osInvalDCache_recomp, to, size);
    frame.call(osPiStartDma_recomp, dma_request, 0, 0, from, to, size, dma_done);
    frame.call(osRecvMesg_recomp, dma_done, 0, wait);
}

// music_load_samples(common bank, song's bank): loads the headers of the samples
// that every song may use, then the song's own over them. Their data stays on
// the cartridge; the mixer streams it.
extern "C" void music_load_samples(uint8_t* rdram, recomp_context* ctx) {
    const gpr common = ctx->r4, own = ctx->r5;
    const Frame frame(rdram, ctx, 0x40);
    load_bank(rdram, frame, common, false);
    load_bank(rdram, frame, own, true);
}

// music_load_patterns(song): loads the rest of a song: s32 number of instruments,
// their note maps, the header, pattern offsets, pattern lengths and patterns.
// The offsets become addresses.
extern "C" void music_load_patterns(uint8_t* rdram, recomp_context* ctx) {
    const gpr from = ctx->r4;
    const Frame frame(rdram, ctx, 0x40);
    const gpr count = frame.local(0x3C);
    const auto read = [&](uint32_t to, gpr at, int32_t size) { frame.call(music_read_song_data, address(to), at, 0, size); };
    frame.call(osPiReadIo_recomp, from, count);
    const gpr maps = ADD32(from, 4);
    read(instruments, maps, MEM_W(0, count) * instrument_bytes);
    gpr at = ADD32(maps, MEM_W(0, count) * instrument_bytes);
    at = ADD32(at, at & 1);
    read(uint32_t(song), at, song_bytes);
    MEM_B(0, speed) = MEM_H(song_speed, song);
    MEM_B(0, tempo) = MEM_H(song_tempo, song);
    MEM_H(0, current_row) = 0;
    MEM_B(0, pattern_delay) = 0;
    at = ADD32(at, song_bytes + 3) & ~gpr(3);
    constexpr int pattern_slots = 256;
    read(pattern_rows, at, pattern_slots * 4);
    for (int i = 0; i < pattern_slots; ++i)
        MEM_W(i * 4, address(pattern_rows)) = uint32_t(MEM_W(i * 4, address(pattern_rows))) + patterns;
    at = ADD32(at, pattern_slots * 4);
    read(pattern_lengths, at, pattern_slots * 2);
    frame.call(sdk_rmonPrintf_empty, patterns_text, address(patterns));
    read(patterns, ADD32(at, pattern_slots * 2), patterns_bytes);
}

// music_stop_and_rewind(): stops the music, rewinds the song and has the mixer stop
// the six channels' voices at its next block. Uncalled.
extern "C" void music_stop_and_rewind(uint8_t* rdram, recomp_context*) {
    MEM_W(0, music_enabled) = 0;
    const gpr first = sample_at(0);
    const int32_t data = MEM_W(sample_rom, first);
    for (int channel = 0; channel < channels; ++channel) {
        clear_channel(rdram, channel);
        const gpr pending = ADD32(voice_at(channel), pending_half);
        MEM_W(voice_data, pending) = data;
        MEM_W(voice_sample, pending) = first;
        MEM_H(voice_merge, pending) = 1; // the pitch, which is 0
        for (int field : {voice_left, voice_right, voice_fraction, voice_half_20}) MEM_H(field, pending) = 0;
        for (int field : {voice_pitch, voice_position, voice_word_18}) MEM_W(field, pending) = 0;
    }
    rewind(rdram);
}

// music_start_loaded_song(): starts the loaded song from its beginning.
extern "C" void music_start_loaded_song(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0xB8);
    for (int channel = 0; channel < channels; ++channel) clear_channel(rdram, channel);
    rewind(rdram);
    frame.call(music_tempo_hook_empty);
    MEM_W(0, music_enabled) = 1;
}

// music_load_and_start_song(song 0 to 18, or -1 for the last one again): loads and
// starts it, and waits meanwhile.
extern "C" void music_load_and_start_song(uint8_t* rdram, recomp_context* ctx) {
    const int32_t number = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    if (!request_song(rdram, number)) return;
    frame.call(osSendMesg_recomp, requests, request, wait);
    frame.call(osRecvMesg_recomp, finished, 0, wait);
    frame.call(music_start_loaded_song);
}

// music_request_song(song 0 to 18, or -1 for the last one again): has it loaded.
// music_start_when_loaded() starts it.
extern "C" void music_request_song(uint8_t* rdram, recomp_context* ctx) {
    const int32_t number = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    if (request_song(rdram, number)) frame.call(osSendMesg_recomp, requests, request, wait);
}

// music_start_when_loaded(): starts the song once it is loaded. Returns whether it did.
extern "C" void music_start_when_loaded(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const bool loaded = int32_t(frame.call(osRecvMesg_recomp, finished, 0, no_wait)) != -1;
    if (loaded) frame.call(music_start_loaded_song);
    ctx->r2 = loaded;
}
