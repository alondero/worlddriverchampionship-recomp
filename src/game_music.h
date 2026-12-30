#pragma once
#include "game_audio.h"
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
using audio::Sample, audio::Voice; // the music owns the first six voices

inline constexpr int channels = 6;

// The song's header.
struct Song {
    static constexpr int orders = 0x0, restart = 0x2; // s16: orders in the song, the one it starts again from
    static constexpr int channels = 0x4; // s16; behind it the number of patterns, not used
    static constexpr int speed = 0x8, tempo = 0xA;    // s16
    static constexpr int order_table = 0xC;           // u8[256], the pattern of each order
    static constexpr int bytes = 0x10C;
};
inline constexpr int patterns_bytes = 0x7530;
inline constexpr int instrument_bytes = 0x60;

// An entry of a table with one for each channel.
inline gpr bytes(uint32_t array, int32_t channel) { return address(array + uint32_t(channel)); }
inline gpr halves(uint32_t array, int32_t channel) { return address(array + uint32_t(channel) * 2); }

// A song's samples come first, the sound effects' from effect_samples on.
inline constexpr int effect_samples = 0x3C;
inline gpr sample_at(int32_t index) { return address(globals::music_samples.address + uint32_t(index) * Sample::bytes); }
inline gpr voice_at(int32_t index) { return address(globals::voice_halves.address + uint32_t(index) * Voice::bytes); }

inline gpr first_row(uint8_t* rdram, int32_t order) {
    return MEM_W(MEM_BU(Song::order_table + order, globals::music_song) * 4, globals::music_pattern_rows);
}
}
