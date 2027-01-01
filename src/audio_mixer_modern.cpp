#include "audio_mixer_modern.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace wdc::audio {
namespace {
// The share of a difference that remains after one frame, to follow in `seconds`.
float remaining(float seconds) { return std::exp(-1.0f / (seconds * float(mixer_rate))); }
const float keep_level = remaining(0.004f), keep_speed = remaining(0.012f), keep_bus = remaining(0.01f);
const float keep_attack = remaining(0.002f), keep_release = remaining(0.25f);
constexpr float close_enough = 1e-5f;
constexpr float full_scale = 1.0f / 32768.0f;
constexpr float threshold = 0.7f;       // of the limiter; quieter sound passes unchanged
constexpr double tail = 96;             // frames over which a sound that plays once is led to silence

float followed(float now, float wanted, float keep) {
    const float next = wanted + (now - wanted) * keep;
    return std::fabs(next - wanted) < close_enough ? wanted : next;
}
Level sane(Level level) {
    const auto within = [](float value, float low, float high, float otherwise) { return std::isfinite(value) ? std::clamp(value, low, high) : otherwise; };
    return {within(level.left, 0, 8, 0), within(level.right, 0, 8, 0), within(level.speed, 0, 16, 1), within(level.echo, 0, 1, 0)};
}
// Catmull-Rom: through the samples, with a smooth slope.
float hermite(float before, float from, float to, float after, float t) {
    const float a = 0.5f * (after - before) + 1.5f * (from - to), b = before - 2.5f * from + 2.0f * to - 0.5f * after,
        c = 0.5f * (to - before);
    return ((a * t + b) * t + c) * t + from;
}
// Straight up to the knee, then bent so that it never reaches 1.
float soft(float value) {
    constexpr float knee = 0.9f, room = 0.999f - knee;
    const float size = std::fabs(value);
    return size <= knee ? value : std::copysign(knee + room * std::tanh((size - knee) / room), value);
}
int16_t big_endian(const uint8_t* at) { return int16_t(at[0] << 8 | at[1]); }
}

std::vector<int16_t> decode(std::span<const uint8_t> coded, std::span<const uint8_t> table, size_t samples) {
    constexpr int predictors = 4, predictor_bytes = 32, last_offset = 16;
    std::vector<int16_t> out;
    if (table.size() < coding_table_bytes) return out;
    samples = std::min(samples, coded.size() / coded_frame_bytes * coded_frame_samples);
    out.reserve(samples);
    int32_t second_last = 0, last = 0;
    for (size_t frame = 0; out.size() < samples; ++frame) {
        const uint8_t* bytes = &coded[frame * coded_frame_bytes];
        const int shift = (bytes[0] >> 4) + 11;
        const uint8_t* predictor = &table[size_t((bytes[0] & 0xF) % predictors) * predictor_bytes];
        const int32_t c0 = big_endian(predictor), c1 = big_endian(predictor + last_offset);
        for (size_t i = 0; i < coded_frame_samples && out.size() < samples; ++i) {
            const int nibble = i % 2 ? bytes[1 + i / 2] & 0xF : bytes[1 + i / 2] >> 4;
            const int64_t residual = int64_t(nibble >= 8 ? nibble - 16 : nibble) << shift;
            const int64_t sample = (int64_t(c0) * second_last + int64_t(c1) * last + residual) >> 11;
            second_last = last;
            last = int32_t(std::clamp<int64_t>(sample, INT16_MIN, INT16_MAX));
            out.push_back(int16_t(last));
        }
    }
    return out;
}

Clip oversampled(std::span<const int16_t> samples, double rate, bool loops) {
    // Half-band filter: only the samples in between need work.
    constexpr int reach = 16;
    static const auto taps = [] {
        std::array<float, reach> result{};
        float sum = 0;
        for (int i = 0; i < reach; ++i) {
            const double x = (i + 0.5) * std::numbers::pi, window = std::pow(std::cos(x / (2 * (reach + 0.5))), 2);
            sum += result[size_t(i)] = float(std::sin(x) / x * window);
        }
        for (float& tap : result) tap *= 0.5f / sum;
        return result;
    }();
    Clip clip{{}, 1, rate * 2};
    const auto count = ptrdiff_t(samples.size());
    clip.samples.resize(samples.size() * 2);
    const auto at = [&](ptrdiff_t i) -> float {
        if (loops) return samples[size_t((i % count + count) % count)];
        return i < 0 || i >= count ? 0 : samples[size_t(i)];
    };
    for (ptrdiff_t i = 0; i < count; ++i) {
        float between = 0;
        for (int tap = 0; tap < reach; ++tap) between += taps[size_t(tap)] * (at(i - tap) + at(i + 1 + tap));
        clip.samples[size_t(i) * 2] = samples[size_t(i)];
        clip.samples[size_t(i) * 2 + 1] = int16_t(std::clamp(std::lround(between), -32768l, 32767l));
    }
    return clip;
}

Reverb::Reverb() {
    constexpr std::array<size_t, lines> lengths{1123, 1327, 1559, 1747, 1979, 2203, 2441, 2683}; // primes, 23 to 56 ms
    for (int i = 0; i < lines; ++i) line_[size_t(i)].assign(lengths[size_t(i)], 0.0f);
}
void Reverb::add(float input, float& left, float& right) {
    // Silent and asleep: costs nothing in the open.
    if (wanted_.amount <= 0 && amount_ == 0) return;
    if (until_tuned_ == 0) {
        until_tuned_ = 64;
        if (wanted_.size > 0) size_ = size_ == 0 ? wanted_.size : size_ + (wanted_.size - size_) * 0.02f;
        for (int i = 0; i < lines; ++i)
            feedback_[size_t(i)] = std::pow(10.0f, -3.0f * float(line_[size_t(i)].size()) / (float(mixer_rate) * std::max(size_, 0.1f)));
    }
    --until_tuned_;
    static const float keep = remaining(0.15f);
    amount_ = followed(amount_, wanted_.amount, keep);
    if (amount_ == 0) { // start the next tunnel without the last one's tail
        for (auto& line : line_) std::fill(line.begin(), line.end(), 0.0f);
        damped_ = {};
        return;
    }
    std::array<float, lines> out;
    for (size_t i = 0; i < lines; ++i) {
        damped_[i] += (line_[i][at_[i]] - damped_[i]) * 0.55f; // walls swallow treble
        out[i] = damped_[i] * feedback_[i];
    }
    float wide_left = 0, wide_right = 0;
    for (size_t i = 0; i < lines; i += 2) {
        wide_left += i & 2 ? -out[i] : out[i];
        wide_right += i & 2 ? -out[i + 1] : out[i + 1];
    }
    for (size_t step = 1; step < lines; step *= 2)
        for (size_t i = 0; i < lines; i += step * 2)
            for (size_t j = i; j < i + step; ++j) {
                const float a = out[j], b = out[j + step];
                out[j] = a + b;
                out[j + step] = a - b;
            }
    constexpr float even = 0.35355339f, tiny = 1e-15f; // 1 / sqrt(8); keeps denormals away
    for (size_t i = 0; i < lines; ++i) {
        line_[i][at_[i]] = out[i] * even + input + tiny;
        if (++at_[i] == line_[i].size()) at_[i] = 0;
    }
    left += wide_left * amount_ * 0.5f;
    right += wide_right * amount_ * 0.5f;
}

Mixer::Mixer() { voices_.reserve(most_voices * 2); }

void Mixer::configure(const Choices& all) {
    master_wanted_ = gain(all.master);
    bus_wanted_ = {gain(all.music), gain(all.engines), gain(all.effects)};
    if (started_) return;
    master_ = master_wanted_;
    bus_ = bus_wanted_;
}
void Mixer::leave(Voice& voice, float fade) {
    voice.leaving = true;
    voice.fade_step = -1.0f / std::max(fade * float(mixer_rate), 1.0f);
}
void Mixer::play(Key key, Sound sound, const Start& start, const Level& asked) {
    const Level level = sane(asked);
    stop(key);
    if (!sound || sound->frames() == 0 || !(sound->rate > 0)) return;
    const auto sounding = size_t(std::ranges::count_if(voices_, [](const Voice& v) { return !v.leaving; }));
    if (sounding >= most_voices || voices_.size() >= most_voices * 2) {
        // The quietest sound that plays once makes room, if it is quieter.
        const auto loudness = [](const Level& l) { return l.left + l.right; };
        Voice* quietest = nullptr;
        for (auto& voice : voices_)
            if (!voice.leaving && !voice.start.loops && (!quietest || loudness(voice.wanted) < loudness(quietest->wanted))) quietest = &voice;
        ++dropped_;
        if (!quietest || voices_.size() >= most_voices * 2 || loudness(quietest->wanted) >= loudness(level)) return;
        leave(*quietest, quick);
    }
    Voice voice{.key = key, .sound = std::move(sound), .start = start, .now = level, .wanted = level};
    voice.at = std::max(start.seconds, 0.0) * voice.sound->rate;
    if (start.loops) voice.at = std::fmod(voice.at, double(voice.sound->frames()));
    // Starting within a sound needs a short fade, or it clicks.
    const float fade = start.seconds > 0 ? std::max(start.fade_in, 0.002f) : start.fade_in;
    if (fade > 0) {
        voice.fade = 0;
        voice.fade_step = 1.0f / (fade * float(mixer_rate));
    }
    voices_.push_back(std::move(voice));
}
void Mixer::set(Key key, const Level& level) {
    for (auto& voice : voices_) if (!voice.leaving && voice.key == key) voice.wanted = sane(level);
}
void Mixer::stop(Key key, float fade) {
    for (auto& voice : voices_) if (!voice.leaving && voice.key == key) leave(voice, fade);
}
bool Mixer::playing(Key key) const {
    return std::ranges::any_of(voices_, [&](const Voice& v) { return !v.leaving && v.key == key; });
}

void Mixer::add(Voice& voice, size_t frames) {
    const Clip& clip = *voice.sound;
    const auto count = ptrdiff_t(clip.frames());
    const int channels = clip.channels;
    const double rate = clip.rate / mixer_rate;
    const bool loops = voice.start.loops;
    const auto bus = size_t(voice.start.bus);
    float gain = bus_[bus];
    const auto sample = [&](ptrdiff_t frame, int channel) -> float {
        if (loops) frame = frame < 0 ? frame + count : frame >= count ? frame % count : frame;
        else if (frame < 0 || frame >= count) return 0;
        return clip.samples[size_t(frame * channels + channel)];
    };
    for (size_t i = 0; i < frames; ++i) {
        voice.now.left = followed(voice.now.left, voice.wanted.left, keep_level);
        voice.now.right = followed(voice.now.right, voice.wanted.right, keep_level);
        voice.now.echo = followed(voice.now.echo, voice.wanted.echo, keep_level);
        voice.now.speed = followed(voice.now.speed, voice.wanted.speed, keep_speed);
        gain = followed(gain, bus_wanted_[bus], keep_bus);
        const auto whole = ptrdiff_t(voice.at);
        const float part = float(voice.at - double(whole));
        float heard[2];
        for (int channel = 0; channel < 2; ++channel) {
            if (channel && channels == 1) { heard[1] = heard[0]; break; }
            heard[channel] = hermite(sample(whole - 1, channel), sample(whole, channel), sample(whole + 1, channel), sample(whole + 2, channel), part);
        }
        float level = gain * voice.fade * full_scale;
        if (const double left = double(count) - voice.at; !loops && left < tail * rate) level *= float(std::max(left, 0.0) / (tail * rate));
        const float left = heard[0] * voice.now.left * level, right = heard[1] * voice.now.right * level;
        dry_[i * 2] += left;
        dry_[i * 2 + 1] += right;
        wet_[i] += (left + right) * 0.5f * voice.now.echo;
        voice.fade += voice.fade_step;
        if (voice.fade >= 1 && voice.fade_step > 0) voice.fade = 1, voice.fade_step = 0;
        voice.at += rate * double(voice.now.speed);
        if (loops) {
            if (voice.at >= double(count)) voice.at = std::fmod(voice.at, double(count));
        } else if (voice.at >= double(count)) voice.done = true;
        if (voice.fade <= 0 && voice.fade_step < 0) voice.done = true;
        if (voice.done) return;
    }
}

void Mixer::render(float* out, size_t frames) {
    started_ = true;
    dry_.assign(frames * 2, 0.0f);
    wet_.assign(frames, 0.0f);
    for (auto& voice : voices_) add(voice, frames);
    std::erase_if(voices_, [](const Voice& voice) { return voice.done; });
    for (size_t bus = 0; bus < buses; ++bus) // the same way that the voices went
        for (size_t i = 0; i < frames && bus_[bus] != bus_wanted_[bus]; ++i) bus_[bus] = followed(bus_[bus], bus_wanted_[bus], keep_bus);
    for (size_t i = 0; i < frames; ++i) {
        float left = dry_[i * 2], right = dry_[i * 2 + 1];
        reverb_.add(wet_[i], left, right);
        const float peak = std::max(std::fabs(left), std::fabs(right));
        envelope_ = peak + (envelope_ - peak) * (peak > envelope_ ? keep_attack : keep_release);
        // Above the threshold the sound gets louder only a fourth as fast.
        const float turned_down = envelope_ > threshold ? std::pow(threshold / envelope_, 0.75f) : 1.0f;
        master_ = followed(master_, master_wanted_, keep_bus);
        out[i * 2] = soft(left * turned_down) * master_;
        out[i * 2 + 1] = soft(right * turned_down) * master_;
    }
}
}
