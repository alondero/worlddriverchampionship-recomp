#pragma once
#include "guest_call.h"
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
inline constexpr gpr song = address(0x800C9280);
inline constexpr int song_orders = 0x0, song_restart = 0x2, song_speed = 0x8, song_tempo = 0xA, order_table = 0xC;
inline constexpr int song_bytes = 0x10C;
inline constexpr uint32_t pattern_rows = 0x803F4470;    // u32[256], address of each pattern's packed rows
inline constexpr uint32_t pattern_lengths = 0x803F4870; // u16[256], rows of each pattern
inline constexpr uint32_t patterns = 0x803F7270;        // the packed rows, 30000 bytes read
inline constexpr int patterns_bytes = 0x7530;
inline constexpr uint32_t instruments = 0x800C9980;     // sample number for each of 96 notes
inline constexpr int instrument_bytes = 0x60;

// The playing position.
inline constexpr gpr row_cells = address(0x800C9390);     // the current row, unpacked: 5 bytes per channel
inline constexpr gpr speed = address(0x800C93AE);         // u8, ticks per row
inline constexpr gpr pattern_delay = address(0x800C93AF); // u8, rows to wait before the next one
inline constexpr gpr current_row = address(0x800C93B0);   // u16
inline constexpr gpr next_row = address(0x800C93B4);      // packed data of the row to play
inline constexpr gpr tick = address(0x800CA580);          // u16, within the row
inline constexpr gpr current_order = address(0x800928A4); // u16
inline constexpr gpr tempo = address(0x8009289C);         // u8, in BPM: 2/5 of it is the ticks per second
inline constexpr gpr global_volume = address(0x800928A0); // u8, 0 to 64
inline constexpr gpr music_volume = address(0x800927A4);  // s32, 0 to 64, from the settings
inline constexpr gpr music_enabled = address(0x800927A0); // s32, the mixer advances the song

// One entry per channel.
inline constexpr uint32_t volume = 0x800C93C0;           // s8, 0 to 64
inline constexpr uint32_t period = 0x800C93C8;           // s16, 0 before the first note
inline constexpr uint32_t panning = 0x800C93D8;          // u16, 0 left to 255 right
inline constexpr uint32_t instrument = 0x800C93E4;       // s8
inline constexpr uint32_t note = 0x800C93EC;             // u8, from 1, as the pattern has it
inline constexpr uint32_t real_note = 0x800C93F4;        // u8, with the sample's relative note; only written
inline constexpr uint32_t note_period = 0x800C9400;      // s16, the last note's own period
inline constexpr uint32_t triggered = 0x800C940C;        // u8, this row starts a sample
inline constexpr uint32_t note_sample = 0x800C9418;      // s32; only written
inline constexpr uint32_t sample_offset = 0x800C9430;    // u16, samples: the last offset effect
inline constexpr uint32_t offset_given = 0x800C943C;     // u8, this note has an offset effect
inline constexpr uint32_t slide_target = 0x800C9468;     // s16, a period
inline constexpr uint32_t slide_speed = 0x800C9474;      // u8
inline constexpr uint32_t vibrato_position = 0x800C947C; // s8, -32 to 31
inline constexpr uint32_t vibrato_speed = 0x800C9484, vibrato_depth = 0x800C948C; // u8
inline constexpr uint32_t tremolo_position = 0x800C9494; // s8
inline constexpr uint32_t tremolo_speed = 0x800C949C, tremolo_depth = 0x800C94A4; // u8, not used further
inline constexpr uint32_t waveforms = 0x800C94CC;        // u8, vibrato's in the low half, tremolo's in the high

inline gpr bytes(uint32_t array, int32_t channel) { return address(array + uint32_t(channel)); }
inline gpr halves(uint32_t array, int32_t channel) { return address(array + uint32_t(channel) * 2); }

// Samples, shared with src/game_voices.cpp. A song's come first, the sound
// effects' from effect_samples on.
inline constexpr uint32_t samples = 0x800CAFB0;
inline constexpr int sample_bytes = 0x98, effect_samples = 0x3C;
inline constexpr int decoder_tables = 0x0, tables_bytes = 0x80, sample_rom = 0x80, sample_length = 0x84;
inline constexpr int sample_pan = 0x8C, relative_note = 0x8E, finetune = 0x8F, sample_volume = 0x90;
inline constexpr int sample_kind = 0x91;   // the module's type byte: 0x10 for 16 bits, low bits for loops
inline constexpr int offset_states = 0x94; // decoder states for starting within the sample, or null
inline gpr sample_at(int32_t index) { return address(samples + uint32_t(index) * sample_bytes); }

// A mixer voice, see src/game_voices.cpp; the music owns the first six.
inline constexpr uint32_t voices = 0x800D47B0;
inline constexpr int voice_bytes = 0x60, pending_half = 0x30;
inline constexpr int voice_sample = 0x0, voice_state = 0x4, voice_position = 0x8, voice_fraction = 0xC,
    voice_pitch = 0x10, voice_data = 0x14, voice_word_18 = 0x18, voice_left = 0x1C, voice_right = 0x1E,
    voice_half_20 = 0x20, voice_merge = 0x24, voice_length = 0x28, voice_loops = 0x2C;
inline gpr voice_at(int32_t index) { return address(voices + uint32_t(index) * voice_bytes); }

inline gpr first_row(uint8_t* rdram, int32_t order) {
    return MEM_W(MEM_BU(order_table + order, song) * 4, address(pattern_rows));
}
}
