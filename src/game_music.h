#pragma once
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_memory.h"

// The music player's memory, shared by src/game_music_load.cpp and
// src/game_music_player.cpp. A song is a FastTracker II module cut down to six
// channels: packed patterns, a note-to-sample map per instrument, and Amiga
// periods. The game thread owns all of it except while the loading thread has a
// request. Fixed USA addresses.
namespace wdc::music {
using guest::address;
using guest::Frame;

inline constexpr int channels = 6;

// The song's header: s16 orders in the song, s16 order it restarts from, s16
// channels, s16 patterns, s16 speed, s16 tempo, u8 pattern for each order.
inline constexpr int song_orders = 0x0, song_restart = 0x2, song_speed = 0x8, song_tempo = 0xA, order_table = 0xC;
inline constexpr int song_bytes = 0x10C;
inline constexpr int patterns_bytes = 0x7530;
inline constexpr int instrument_bytes = 0x60;

// An entry of a table with one for each channel.
inline gpr bytes(uint32_t array, int32_t channel) { return address(array + uint32_t(channel)); }
inline gpr halves(uint32_t array, int32_t channel) { return address(array + uint32_t(channel) * 2); }

// Samples, shared with src/game_voices.cpp. A song's come first, the sound
// effects' from effect_samples on.
inline constexpr int sample_bytes = 0x98, effect_samples = 0x3C;
inline constexpr int decoder_tables = 0x0, tables_bytes = 0x80, sample_rom = 0x80, sample_length = 0x84;
inline constexpr int sample_pan = 0x8C, relative_note = 0x8E, finetune = 0x8F, sample_volume = 0x90;
inline constexpr int sample_kind = 0x91;   // the module's type byte: 0x10 for 16 bits, low bits for loops
inline constexpr int offset_states = 0x94; // decoder states for starting within the sample, or null
inline gpr sample_at(int32_t index) { return address(globals::music_samples.address + uint32_t(index) * sample_bytes); }

// A mixer voice, see src/game_voices.cpp; the music owns the first six.
inline constexpr int voice_bytes = 0x60, pending_half = 0x30;
inline constexpr int voice_sample = 0x0, voice_state = 0x4, voice_position = 0x8, voice_fraction = 0xC,
    voice_pitch = 0x10, voice_data = 0x14, voice_word_18 = 0x18, voice_left = 0x1C, voice_right = 0x1E,
    voice_half_20 = 0x20, voice_merge = 0x24, voice_length = 0x28, voice_loops = 0x2C;
inline gpr voice_at(int32_t index) { return address(globals::voice_halves.address + uint32_t(index) * voice_bytes); }

inline gpr first_row(uint8_t* rdram, int32_t order) {
    return MEM_W(MEM_BU(order_table + order, globals::music_song) * 4, globals::music_pattern_rows);
}
}
