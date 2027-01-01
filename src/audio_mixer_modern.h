#pragma once
#include "audio_config.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

// The port's own mixer: 48000 Hz float stereo, without the console's ten voices.
// It knows nothing of the game; src/game_audio_modern.cpp tells it what to play.
// One thread at a time.
namespace wdc::audio {
inline constexpr int mixer_rate = 48000;

// A whole sound in memory, one or two channels interleaved.
struct Clip {
    std::vector<int16_t> samples;
    int channels = 1;
    double rate = mixer_rate;       // frames a second as recorded
    size_t frames() const { return channels > 0 ? samples.size() / size_t(channels) : 0; }
};
using Sound = std::shared_ptr<const Clip>;

// The cartridge's coding: 9 bytes for 16 samples. `table` is the sample's 0x80
// bytes of decoding tables: four predictors of eight s16 for the second last
// sample and eight for the last, of which the first of each is its coefficient.
inline constexpr size_t coded_frame_bytes = 9, coded_frame_samples = 16, coding_table_bytes = 0x80;
std::vector<int16_t> decode(std::span<const uint8_t> coded, std::span<const uint8_t> table, size_t samples);
// Twice the samples, without the mirrored treble that plain interpolation
// between slow samples leaves. A loop's ends are made to meet.
Clip oversampled(std::span<const int16_t> samples, double rate, bool loops);

// What a voice sounds like now. Changes are smoothed.
struct Level {
    float left = 0, right = 0;      // 1 is as recorded
    float speed = 1;                // 1 is as recorded
    float echo = 0;                 // share that also goes to the reverb
};
struct Start {
    Bus bus = Bus::Effects;
    bool loops = false;
    double seconds = 0;             // into the sound
    float fade_in = 0;              // seconds
};

// A tunnel, a bridge or nothing around the listener.
struct Room {
    float size = 0;                 // seconds until the echo has faded by 60 dB; 0 for none
    float amount = 0;               // of it in the picture, 0 to 1
    bool operator==(const Room&) const = default;
};

// An echo network of eight delays that feed each other through a Hadamard matrix.
class Reverb {
public:
    Reverb();
    void set(Room room) { wanted_ = room; }
    void add(float input, float& left, float& right);
private:
    static constexpr int lines = 8;
    std::array<std::vector<float>, lines> line_;
    std::array<size_t, lines> at_{};
    std::array<float, lines> damped_{}, feedback_{};
    Room wanted_;
    float amount_ = 0, size_ = 0;
    size_t until_tuned_ = 0;
};

class Mixer {
public:
    using Key = uint64_t;
    static constexpr size_t most_voices = 64;
    static constexpr float quick = 0.005f; // seconds, a fade nobody hears as one

    Mixer();
    void configure(const Choices& choices);
    void set_room(Room room) { reverb_.set(room); }
    // Starts a sound under a key. One that plays under it already fades out.
    void play(Key key, Sound sound, const Start& start, const Level& level);
    void set(Key key, const Level& level);      // nothing when it does not play
    void stop(Key key, float fade = quick);
    template <typename Test> void stop_if(Test test, float fade = quick) {
        for (auto& voice : voices_) if (!voice.leaving && test(voice.key)) leave(voice, fade);
    }
    bool playing(Key key) const;
    size_t voices() const { return voices_.size(); }
    size_t dropped() const { return dropped_; } // sounds that found no voice, ever
    // Interleaved stereo within -1 and 1.
    void render(float* out, size_t frames);
private:
    struct Voice {
        Key key;
        Sound sound;
        Start start;
        Level now, wanted;
        double at = 0;              // frame of the clip
        float fade = 1, fade_step = 0;
        bool leaving = false, done = false;
    };
    void leave(Voice& voice, float fade);
    void add(Voice& voice, size_t frames);

    std::vector<Voice> voices_;
    std::vector<float> dry_, wet_;
    std::array<float, buses> bus_{1, 1, 1}, bus_wanted_{1, 1, 1};
    float master_ = 1, master_wanted_ = 1;
    float envelope_ = 0;
    bool started_ = false;
    size_t dropped_ = 0;
    Reverb reverb_;
};
}
