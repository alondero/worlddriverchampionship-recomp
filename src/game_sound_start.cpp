#include "game_music.h"

extern "C" {
void memory_fill(uint8_t*, recomp_context*); // address, byte value, bytes: fill
void voice_load_decoding_tables(uint8_t*, recomp_context*); // sample slot, cartridge address: loads its decoding tables
void audio_setup_mixer_and_output(uint8_t*, recomp_context*); // sets up the mixer and starts the audio output
void sound_channel_start_sample(uint8_t*, recomp_context*); // channel, sample, loops: starts it
void sound_channel_set_pitch(uint8_t*, recomp_context*); // channel, 16.16 pitch: 0 stops it
void sound_channel_set_volumes(uint8_t*, recomp_context*); // channel, left, right: volumes
void voices_silence_all(uint8_t*, recomp_context*); // silences every voice
void music_load_create_thread(uint8_t*, recomp_context*); // creates the song loading thread
void sound_effects_load_tables(uint8_t*, recomp_context*); // loads the sound effects' tables
void audio_setup_all(uint8_t*, recomp_context*); // sets up all audio and plays song 0, silently
void music_load_and_start_song(uint8_t*, recomp_context*); // song: loads and starts it
void volume_fades_step(uint8_t*, recomp_context*); // one step of both volume fades
void volume_fade_set(uint8_t*, recomp_context*); // fader, mode, volume or -1: sets a fade
void osCreateMesgQueue_recomp(uint8_t*, recomp_context*);
void wdc_ai_set_buffer(uint8_t*, recomp_context*); // address, bytes: -1 while the audio interface is full
void wdc_ai_set_frequency(uint8_t*, recomp_context*); // Hz
}

// The audio's setup at boot, the music and effects volumes' faders and the calls
// that start a sound effect. Game thread; fixed USA addresses.
namespace {
using namespace wdc::music;

// The ring the DAC plays and the buffers of coded sample data.
constexpr gpr ring = address(0x803F0400), sample_data = address(0x803E0000);
constexpr int ring_bytes = 0x4000, output_rate = 22000;
constexpr gpr uncached_ring = address(0x800D4E78), sample_data_pointer = address(0x800D5888); // only the latter is read
constexpr uint32_t buffer_used = 0x800D5910, buffer_idle = 0x800D5930; // u8[32], u32[32]
constexpr int buffer_count = 32;
constexpr gpr reads_done = address(0x800D4EA0), reads_done_slots = address(0x800D4EB8);
constexpr int reads_done_room = 256;

constexpr uint32_t effects = 0x800929A0; // {u32 cartridge start, u32 end} for each sound effect
constexpr int effect_count = 86;
constexpr gpr audio_ready = address(0x80092978); // u8, only written
constexpr gpr effects_volume = address(0x8009297C); // s32, 0 to 64
constexpr int full_volume = 0x40;

// Two faders, 0 for the music's volume and 1 for the effects': u16 mode, s16
// target, s16 level.
constexpr uint32_t faders = 0x80092980, fader_outputs = 0x8009298C; // s32* for each fader
constexpr int fader_bytes = 6, fader_count = 2, fader_mode = 0, fader_target = 2, fader_level = 4;
constexpr int keep_target = -1;
enum FaderMode {
    JumpToTarget = 0,
    FadeToTarget = 1, // by an eighth of the way in each step, at least 1
    Decay = 2,        // by an eighth of the level; stays at 7 or below
    Hold = 3,         // the level becomes the target
    Silence = 4,      // but the level is kept
    FadeOut = 5,      // the volume falls by 1, without the level
};

// Pitches as a caller gives them are twice the mixer's.
void play(uint8_t* rdram, recomp_context* ctx, bool loops) {
    const uint16_t channel = ctx->r4, sample = ctx->r5, level = ctx->r6;
    const int32_t doubled_pitch = ctx->r7;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(sound_channel_start_sample, channel, sample, loops);
    frame.call(sound_channel_set_pitch, channel, doubled_pitch >> 1);
    frame.call(sound_channel_set_volumes, channel, level, level);
}
}

// audio_setup_mixer_and_output(): sets up the song loading thread, the sample buffers, the
// silent ring and the voices, then queues the ring twice, which fills the audio
// interface, and sets its rate.
extern "C" void audio_setup_mixer_and_output(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    MEM_W(0, music_enabled) = 0;
    frame.call(music_load_create_thread);
    MEM_W(0, uncached_ring) = ring | 0xA0000000;
    MEM_W(0, sample_data_pointer) = sample_data;
    for (int i = 0; i < buffer_count; ++i) {
        MEM_B(i, address(buffer_used)) = 0;
        MEM_W(i * 4, address(buffer_idle)) = 0;
    }
    frame.call(memory_fill, ring, 0, ring_bytes);
    frame.call(osCreateMesgQueue_recomp, reads_done, reads_done_slots, reads_done_room);
    frame.call(voices_silence_all);
    for (int i = 0; i < 2; ++i)
        while (int32_t(frame.call(wdc_ai_set_buffer, ring, ring_bytes)) == -1) {}
    frame.call(wdc_ai_set_frequency, output_rate);
}

// sound_effects_load_tables(): loads the sound effects' decoding tables. They stay; only
// a song's samples, in the slots before them, change.
extern "C" void sound_effects_load_tables(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    for (int i = 0; i < effect_count; ++i) frame.call(voice_load_decoding_tables, effect_samples + i, MEM_W(i * 8, address(effects)));
}

// audio_setup_all(): sets up all audio, loads song 0 and turns the music off.
extern "C" void audio_setup_all(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(audio_setup_mixer_and_output);
    MEM_B(0, audio_ready) = 1;
    frame.call(sound_effects_load_tables);
    frame.call(music_load_and_start_song, 0);
    MEM_W(0, effects_volume) = full_volume;
    MEM_W(0, music_volume) = full_volume;
    MEM_W(0, music_enabled) = 0;
}

// volume_fades_step(): moves both volumes one step on. The game only runs it
// once, at boot; later it sets the volumes themselves.
extern "C" void volume_fades_step(uint8_t* rdram, recomp_context*) {
    for (int i = 0; i < fader_count; ++i) {
        const gpr fader = address(faders + i * fader_bytes);
        const gpr output = MEM_W(i * 4, address(fader_outputs));
        const int32_t level = MEM_H(fader_level, fader), target = MEM_H(fader_target, fader);
        int16_t step = (level > target ? level - target : target - level) / 8;
        if (step == 0) step = 1;
        const auto set_level = [&](int32_t value) {
            MEM_H(fader_level, fader) = value;
            MEM_W(0, output) = int16_t(value);
        };
        switch (MEM_HU(fader_mode, fader)) {
        case JumpToTarget:
            set_level(target);
            break;
        case FadeToTarget:
            set_level(level < target ? level + step : level > target ? level - step : level);
            break;
        case Decay:
            set_level(level > 0 ? level - level / 8 : level);
            break;
        case Hold:
            MEM_W(0, output) = level;
            MEM_H(fader_target, fader) = level;
            break;
        case Silence:
            MEM_W(0, output) = 0;
            MEM_H(fader_target, fader) = 0;
            break;
        case FadeOut:
            if (MEM_W(0, output) != 0) MEM_W(0, output) = MEM_W(0, output) - 1;
            MEM_H(fader_target, fader) = 0;
            break;
        }
    }
}

// volume_fade_set(fader, mode, volume): sets a fade; a volume of -1 keeps the target.
extern "C" void volume_fade_set(uint8_t* rdram, recomp_context* ctx) {
    const int16_t index = ctx->r4, target = ctx->r6;
    wdc_require_guest_index(index, fader_count);
    const gpr fader = address(faders + index * fader_bytes);
    MEM_H(fader_mode, fader) = ctx->r5;
    if (target != keep_target) MEM_H(fader_target, fader) = target;
}

// audio_boot_setup(): the game's audio setup at boot, music at half volume and
// effects at full.
extern "C" void audio_boot_setup(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(audio_setup_all);
    frame.call(volume_fade_set, 0, int(JumpToTarget), full_volume / 2);
    frame.call(volume_fade_set, 1, int(JumpToTarget), full_volume);
    frame.call(volume_fades_step);
}

// sound_effect_play(channel, sample, volume, pitch): plays a sound effect once.
// The menus use channel 6 and volume 0x4000. Pitch 0x20000 is the recorded one.
extern "C" void sound_effect_play(uint8_t* rdram, recomp_context* ctx) { play(rdram, ctx, false); }

// sound_effect_play_loop(channel, sample, volume, pitch): plays it in a loop. Uncalled.
extern "C" void sound_effect_play_loop(uint8_t* rdram, recomp_context* ctx) { play(rdram, ctx, true); }

// sound_effect_stop(channel): stops its sound. Uncalled.
extern "C" void sound_effect_stop(uint8_t* rdram, recomp_context* ctx) {
    const int16_t channel = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(sound_channel_set_pitch, uint16_t(channel), 0);
}
