#include "game_audio_hooks.h"
#include "game_music.h"
#include "guest_entries.h"
#include "guest_globals.h"
#include "guest_texts.h"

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
constexpr gpr thread_entry = address(entry::music_load_thread_entry);
constexpr int thread_id = 20, thread_priority = 9;

// A request: cartridge addresses of the common bank, the song's bank and the song.
constexpr int common_bank = 0x0, song_bank = 0x4, song_data = 0x8;
constexpr uint32_t common_samples = 0xC0F890;

// A sample in a bank: this header, 0x400 bytes of decoder states if it has any,
// then its coded data.
constexpr int flags = 0x0, pcm_bytes = 0x4, header_pan = 0xC, header_note = 0x10, header_finetune = 0x11,
    header_volume = 0x12, header_kind = 0x13, header_tables = 0x14, header_states = 0x94;
constexpr int plain_bytes = 0x94, states_bytes = 0x400;
constexpr int has_states = 0x1, in_common_bank = 0x80, last_sample = -1;

// Puts a bank's samples in the slots from 0 on. A song's bank covers the common
// one: its header and tables count, but a sample marked `in_common_bank` has no
// data of its own and keeps the slot's.
void load_bank(uint8_t* rdram, const Frame& frame, gpr at, bool covers) {
    int32_t slot = 0, states = 0;
    do {
        const gpr sample = sample_at(slot++);
        frame.call(music_read_song_data, globals::music_file_header, at, 0, plain_bytes + states_bytes);
        MEM_W(pcm_bytes, globals::music_file_header) = MEM_W(pcm_bytes, globals::music_file_header) / 32 << 5;
        at = ADD32(at, MEM_W(flags, globals::music_file_header) & has_states ? plain_bytes + states_bytes : plain_bytes);
        const int32_t coded = MEM_W(pcm_bytes, globals::music_file_header) / 32 * 9;
        const auto shared = [&] { return covers && (MEM_W(flags, globals::music_file_header) & in_common_bank) != 0; };
        if (!shared()) {
            MEM_W(Sample::length, sample) = MEM_W(pcm_bytes, globals::music_file_header) >> 1;
            MEM_W(Sample::rom, sample) = at;
        }
        MEM_B(Sample::relative_note, sample) = MEM_B(header_note, globals::music_file_header);
        MEM_B(Sample::finetune, sample) = MEM_B(header_finetune, globals::music_file_header);
        MEM_B(Sample::volume, sample) = MEM_B(header_volume, globals::music_file_header);
        MEM_B(Sample::kind, sample) = MEM_B(header_kind, globals::music_file_header);
        MEM_H(Sample::pan, sample) = MEM_HU(header_pan, globals::music_file_header);
        frame.call(memory_copy, sample, ADD32(globals::music_file_header, header_tables), Sample::table_bytes);
        if (MEM_W(flags, globals::music_file_header) & has_states) {
            const gpr to = address(globals::music_loaded_states.address + uint32_t(states++) * states_bytes);
            MEM_W(Sample::offset_states, sample) = to;
            frame.call(memory_copy, to, ADD32(globals::music_file_header, header_states), states_bytes);
        } else {
            MEM_W(Sample::offset_states, sample) = 0;
        }
        if (!shared()) at = ADD32(at, coded + (coded & 1));
    } while (MEM_W(flags, globals::music_file_header) != last_sample);
}

// Fills the request for a song, or for the last one again. False if there is none.
bool request_song(uint8_t* rdram, int32_t number) {
    if (number == no_song) {
        number = globals::music_last_song(rdram);
        if (number == no_song) return false;
    } else {
        globals::music_last_song(rdram) = number;
    }
    wdc_require_guest_index(number, song_count);
    MEM_W(common_bank, globals::music_load_request) = common_samples;
    MEM_W(song_bank, globals::music_load_request) = MEM_W(number * 4, globals::music_song_banks);
    MEM_W(song_data, globals::music_load_request) = MEM_W(number * 4, globals::music_songs);
    wdc::audio::hooks::call(wdc::audio::hooks::song_requested, rdram);
    return true;
}

// Clears the channels and goes to the song's first row. The arrays without a
// name are only ever cleared.
void clear_channel(uint8_t* rdram, int channel) {
    for (uint32_t array : {globals::music_channel_volume.address, globals::music_channel_instrument.address, globals::music_channel_note.address, globals::music_channel_triggered.address, globals::music_channel_offset_given.address, globals::music_channel_slide_speed.address, globals::music_channel_vibrato_position.address,
            globals::music_channel_vibrato_speed.address, globals::music_channel_vibrato_depth.address, globals::music_channel_tremolo_position.address, globals::music_channel_tremolo_speed.address, globals::music_channel_tremolo_depth.address, globals::music_channel_waveforms.address, globals::unknown_C93B8.address,
            globals::unknown_C9444.address, globals::unknown_C944C.address, globals::unknown_C9454.address, globals::unknown_C945C.address, globals::unknown_C94AC.address, globals::unknown_C94B4.address, globals::unknown_C94BC.address, globals::unknown_C94D4.address})
        AT_B(bytes(array, channel)) = 0;
    for (uint32_t array : {globals::music_channel_period.address, globals::music_channel_note_period.address, globals::music_channel_sample_offset.address, globals::music_channel_slide_target.address}) AT_H(halves(array, channel)) = 0;
    AT_H(halves(globals::music_channel_panning.address, channel)) = 0x80;
}
void rewind(uint8_t* rdram) {
    globals::music_current_row(rdram) = 0;
    globals::music_current_order(rdram) = 0;
    globals::music_next_row(rdram) = first_row(rdram, 0);
    globals::music_pattern_delay(rdram) = 0;
}
}

// music_load_thread_entry(): the loading thread. The guest thread owns its stack.
extern "C" void music_load_thread_entry(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    const gpr message = frame.local(0x2C);
    const auto asked = [&](int field) { return MEM_W(field, AT_W(message)); };
    for (;;) {
        frame.call(osRecvMesg_recomp, globals::music_requests, message, wait);
        if (globals::music_enabled(rdram) != 0) globals::music_enabled(rdram) = 0;
        frame.call(music_load_samples, asked(common_bank), asked(song_bank));
        frame.call(music_load_patterns, asked(song_data));
        frame.call(osSendMesg_recomp, globals::music_finished, 0, wait);
    }
}

// music_load_create_thread(): creates the loading thread and its three queues of one message.
extern "C" void music_load_create_thread(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    frame.call(osCreateMesgQueue_recomp, globals::music_dma_done, globals::music_dma_done_message, 1);
    frame.call(osCreateMesgQueue_recomp, globals::music_requests, globals::music_request_slot, 1);
    frame.call(osCreateMesgQueue_recomp, globals::music_finished, globals::music_finished_slot, 1);
    frame.call(osCreateThread_recomp, globals::music_thread, thread_id, thread_entry, 0, globals::music_samples, thread_priority);
    frame.call(osStartThread_recomp, globals::music_thread);
}

// music_read_song_data(to, cartridge address, unused, bytes): reads and waits.
extern "C" void music_read_song_data(uint8_t* rdram, recomp_context* ctx) {
    const gpr to = ctx->r4, from = ctx->r5, size = ctx->r7;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(osInvalDCache_recomp, to, size);
    frame.call(osPiStartDma_recomp, globals::music_dma_request, 0, 0, from, to, size, globals::music_dma_done);
    frame.call(osRecvMesg_recomp, globals::music_dma_done, 0, wait);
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
    constexpr int count_bytes = 4;
    const gpr maps = ADD32(from, count_bytes);
    read(globals::music_instruments.address, maps, AT_W(count) * instrument_bytes);
    gpr at = ADD32(maps, AT_W(count) * instrument_bytes);
    at = ADD32(at, at & 1);
    read(uint32_t(globals::music_song), at, Song::bytes);
    globals::music_speed(rdram) = MEM_H(Song::speed, globals::music_song);
    globals::music_tempo(rdram) = MEM_H(Song::tempo, globals::music_song);
    globals::music_current_row(rdram) = 0;
    globals::music_pattern_delay(rdram) = 0;
    constexpr int up_to_word = 3;
    at = ADD32(at, Song::bytes + up_to_word) & ~gpr(up_to_word);
    constexpr int pattern_slots = 256;
    read(globals::music_pattern_rows.address, at, pattern_slots * 4);
    for (int i = 0; i < pattern_slots; ++i)
        MEM_W(i * 4, globals::music_pattern_rows) = uint32_t(MEM_W(i * 4, globals::music_pattern_rows)) + globals::music_patterns.address;
    at = ADD32(at, pattern_slots * 4);
    read(globals::music_pattern_lengths.address, at, pattern_slots * 2);
    frame.call(sdk_rmonPrintf_empty, rom_text::patterns_number, globals::music_patterns);
    read(globals::music_patterns.address, ADD32(at, pattern_slots * 2), patterns_bytes);
}

// music_stop_and_rewind(): stops the music, rewinds the song and has the mixer stop
// the six channels' voices at its next block. Uncalled.
extern "C" void music_stop_and_rewind(uint8_t* rdram, recomp_context*) {
    globals::music_enabled(rdram) = 0;
    const gpr first = sample_at(0);
    const int32_t data = MEM_W(Sample::rom, first);
    for (int channel = 0; channel < channels; ++channel) {
        clear_channel(rdram, channel);
        const gpr pending = ADD32(voice_at(channel), Voice::pending);
        MEM_W(Voice::data, pending) = data;
        MEM_W(Voice::sample, pending) = first;
        MEM_H(Voice::merge, pending) = 1; // the pitch, which is 0
        for (int field : {Voice::left, Voice::right, Voice::fraction, Voice::unknown_20}) MEM_H(field, pending) = 0;
        for (int field : {Voice::pitch, Voice::position, Voice::unknown_18}) MEM_W(field, pending) = 0;
    }
    rewind(rdram);
}

// music_start_loaded_song(): starts the loaded song from its beginning.
extern "C" void music_start_loaded_song(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0xB8);
    for (int channel = 0; channel < channels; ++channel) clear_channel(rdram, channel);
    rewind(rdram);
    frame.call(music_tempo_hook_empty);
    globals::music_enabled(rdram) = 1;
    wdc::audio::hooks::call(wdc::audio::hooks::song_started, rdram);
}

// music_load_and_start_song(song 0 to 18, or -1 for the last one again): loads and
// starts it, and waits meanwhile.
extern "C" void music_load_and_start_song(uint8_t* rdram, recomp_context* ctx) {
    const int32_t number = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    if (!request_song(rdram, number)) return;
    frame.call(osSendMesg_recomp, globals::music_requests, globals::music_load_request, wait);
    frame.call(osRecvMesg_recomp, globals::music_finished, 0, wait);
    frame.call(music_start_loaded_song);
}

// music_request_song(song 0 to 18, or -1 for the last one again): has it loaded.
// music_start_when_loaded() starts it.
extern "C" void music_request_song(uint8_t* rdram, recomp_context* ctx) {
    const int32_t number = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    if (request_song(rdram, number)) frame.call(osSendMesg_recomp, globals::music_requests, globals::music_load_request, wait);
}

// music_start_when_loaded(): starts the song once it is loaded. Returns whether it did.
extern "C" void music_start_when_loaded(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const bool loaded = int32_t(frame.call(osRecvMesg_recomp, globals::music_finished, 0, no_wait)) != -1;
    if (loaded) frame.call(music_start_loaded_song);
    ctx->r2 = loaded;
}
