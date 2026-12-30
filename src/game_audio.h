#pragma once

#include <cstdint>

namespace wdc::audio {
// A mixer voice, 10 at voice_halves: the live half and then the pending one, which
// has the same fields and replaces it when `merge` says so. Positions and
// lengths count samples. src/game_voices.cpp, src/game_audio_build.cpp.
struct Voice {
    static constexpr int sample = 0x0;          // u32, Sample
    static constexpr int decoder_state = 0x4;   // s16[2], the decoder's at the voice's start; 0 at the sample's
    static constexpr int position = 0x8, fraction = 0xC; // u32, u16
    static constexpr int pitch = 0x10;          // 16.16 samples per output sample; 0 stops the voice
    static constexpr int data = 0x14;           // u32, cartridge address of the coded data
    static constexpr int unknown_18 = 0x18;     // only ever cleared
    static constexpr int left = 0x1C, right = 0x1E; // s16, volumes
    static constexpr int unknown_20 = 0x20, unknown_22 = 0x22; // s16, only ever cleared
    static constexpr int restart = 0x24;        // s16, of the live half: decode from decoder_state
    static constexpr int merge = 0x24;          // s16, of the pending half: -1 all of it, bit 0 the pitch, bit 1 the volumes
    static constexpr int length = 0x28;         // u32
    static constexpr int loops = 0x2C;          // bit 0
    static constexpr int half_bytes = 0x30, pending = 0x30, bytes = 0x60;
};

// A sample as the mixer knows it, one of music_samples.
struct Sample {
    static constexpr int table_bytes = 0x80;    // the decoding tables for BOSS, at its start
    static constexpr int rom = 0x80;            // u32, cartridge address of the coded data
    static constexpr int length = 0x84;         // samples
    static constexpr int pan = 0x8C;            // u16
    static constexpr int relative_note = 0x8E, finetune = 0x8F, volume = 0x90; // s8
    static constexpr int kind = 0x91;           // u8, the module's type byte: 0x10 for 16 bits, low bits for loops
    static constexpr int offset_states = 0x94;  // u32, decoder states for starting within the sample, or null
    static constexpr int bytes = 0x98;
};

// A plan, two at mix_plans: blocks of up to 128 output samples that
// audio_update_voices_and_plan fills in and audio_build_commands reads.
struct MixBlock {
    static constexpr int samples = 0x0, ring_offset = 0x2; // u16
    static constexpr int parts = 0x4;           // MixPart[10], one for each voice
    static constexpr int loop_parts = 0x11C;    // LoopPart[10]
    static constexpr int bytes = 0x1BC;
};
struct MixPart {
    static constexpr int decoder_state = 0x0;   // s16[2]
    static constexpr int pitch = 0x4;           // 0 when the voice is silent
    static constexpr int data = 0x8;            // u32, the coded data in RAM
    static constexpr int start = 0xC;           // 16.16, the first sample within that data
    static constexpr int sample = 0x10;         // u32, Sample: for its decoding tables
    static constexpr int restart = 0x14;        // bit 0
    static constexpr int left = 0x18, right = 0x1A; // s16, volumes
    static constexpr int bytes = 0x1C;
};
// The rest of a block after its voice's sample ended.
struct LoopPart {
    static constexpr int data = 0x0, start = 0x4; // as in MixPart
    static constexpr int samples = 0xC;         // u16, 0 for none
    static constexpr int bytes = 0x10;
};

// Whether a pending pitch may not restart an exhausted one-shot voice. Voice
// is 0..9. Guest audio thread of the frame build; reads one game byte.
bool keeps_stopped(uint8_t* rdram, int voice);
}
