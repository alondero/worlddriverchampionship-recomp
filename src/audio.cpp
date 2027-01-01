#include "audio.h"
#include "audio_config.h"
#include "audio_mixer_modern.h"
#include "log.h"
#include <SDL.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <mutex>
#include <vector>

namespace {
std::mutex mutex;
// Stereo frames as the device takes them: s16 of the guest or float of the port.
using Block = std::vector<uint8_t>;
std::deque<Block> pending;
bool modern = false;
uint32_t guest_frequency{}, requested_frequency{}, device_frequency{};
size_t pending_frames{}, device_frames{};
uint64_t generation{}, device_generation{}, retry_at{};
bool prime = true;
uint16_t device_period{};
SDL_AudioDeviceID device{}; // Accessed only by pump(), on the SDL main thread.
size_t frame_bytes() { return 2 * (modern ? sizeof(float) : sizeof(int16_t)); }
size_t limit() { return std::max<size_t>(requested_frequency / 4, 1); }
size_t reserve() {
    // Target three 30 Hz game updates or three SDL callback periods. SDL may
    // obtain a different period than the requested 512 frames.
    // Leave 50 ms below the 250 ms backlog ceiling so a 30 Hz producer batch
    // can cross the start threshold without discarding the paused queue.
    const auto maximum = std::max<size_t>(requested_frequency / 5, 1);
    return std::min(maximum, std::max<size_t>(requested_frequency / 10, device_period * 3));
}
bool statistics() {
    static const bool enabled = [] {
        const char* value = std::getenv("WDC_AUDIO_STATS");
        return value && value[0] && value[0] != '0';
    }();
    return enabled;
}
void rebuffer() {
    SDL_PauseAudioDevice(device, 1);
    prime = true;
}
void trim(size_t maximum) {
    while (pending_frames > maximum && !pending.empty()) {
        auto& first = pending.front();
        const auto remove = std::min(pending_frames - maximum, first.size() / frame_bytes());
        if (remove == first.size() / frame_bytes()) pending.pop_front();
        else first.erase(first.begin(), first.begin() + ptrdiff_t(remove * frame_bytes()));
        pending_frames -= remove;
    }
}
void close_device() {
    if (device) SDL_CloseAudioDevice(device);
    device = 0;
    device_frequency = 0;
    device_period = 0;
    device_frames = 0;
    prime = true;
}
// With the lock held: another rate or format, or the same again from silence.
void restart() {
    requested_frequency = guest_frequency && modern ? uint32_t(wdc::audio::mixer_rate) : guest_frequency;
    ++generation;
    pending.clear(); pending_frames = device_frames = 0;
}
void queue(Block block) {
    pending_frames += block.size() / frame_bytes();
    pending.push_back(std::move(block));
    trim(limit());
}
}
void wdc::audio::set_frequency(uint32_t frequency) {
    std::lock_guard lock(mutex);
    guest_frequency = frequency;
    restart();
}
void wdc::audio::use_modern_mixer(bool on) {
    std::lock_guard lock(mutex);
    if (modern == on) return;
    modern = on;
    restart();
}
void wdc::audio::queue_mixed(const float* samples, size_t frames) {
    if (!frames) return;
    Block block(frames * 2 * sizeof(float));
    std::memcpy(block.data(), samples, block.size());
    std::lock_guard lock(mutex);
    if (modern) queue(std::move(block));
}
void wdc::audio::queue_samples(int16_t* samples, size_t count) {
    count &= ~size_t(1);
    if (!count) return;
    const int master = chosen().master;
    const auto loud = [&](int16_t sample) { return master == 100 ? sample : int16_t(int(sample) * master / 100); };
    std::vector<int16_t> stereo(count);
    for (size_t i = 0; i + 1 < count; i += 2) {
        stereo[i] = loud(samples[i + 1]); stereo[i + 1] = loud(samples[i]);
    }
    Block block(count * sizeof(int16_t));
    std::memcpy(block.data(), stereo.data(), block.size());
    std::lock_guard lock(mutex);
    if (!modern) queue(std::move(block));
}
size_t wdc::audio::frames_remaining() {
    std::lock_guard lock(mutex);
    return pending_frames + device_frames;
}
void wdc::audio::pump() {
    std::lock_guard lock(mutex);
    const auto now = SDL_GetTicks64();
    const bool report = statistics();
    static uint64_t report_at{}, submitted_frames{};
    static bool device_modern = false;
    if (device_generation != generation) {
        if (requested_frequency != device_frequency || device_modern != modern) close_device();
        else if (device) { rebuffer(); SDL_ClearQueuedAudio(device); device_frames = 0; }
        device_generation = generation;
        retry_at = 0;
    }
    if (requested_frequency && !device && now >= retry_at) {
        SDL_AudioSpec wanted{};
        wanted.freq = requested_frequency; wanted.format = modern ? AUDIO_F32SYS : AUDIO_S16SYS;
        wanted.channels = 2; wanted.samples = 512;
        SDL_AudioSpec obtained{};
        // Keep SDL's persistent internal conversion at the requested rate/format.
        // With no allowed format/rate changes, queued bytes stay such stereo
        // frames even when SDL converts to the physical device format.
        device = SDL_OpenAudioDevice(nullptr, 0, &wanted, &obtained, SDL_AUDIO_ALLOW_SAMPLES_CHANGE);
        if (device) {
            device_frequency = requested_frequency;
            device_modern = modern;
            device_period = obtained.samples;
            if (statistics()) wdc::log(wdc::LogLevel::Info, "[wdc] audio opened: Hz=%u %s period=%u reserve=%zu frames\n",
                device_frequency, modern ? "float" : "s16", device_period, reserve());
        }
        else {
            retry_at = now + 1000;
            wdc::log(wdc::LogLevel::Warn, "[wdc] audio unavailable; retrying: %s\n", SDL_GetError());
        }
    }
    device_frames = device ? SDL_GetQueuedAudioSize(device) / frame_bytes() : 0;
    if (device && !prime && !device_frames) {
        rebuffer();
        if (statistics()) wdc::log(wdc::LogLevel::Info, "[wdc] audio starved; rebuilding PCM reserve\n");
    }
    if (device && !pending.empty()) {
        // A bounded lead absorbs the game's 30 Hz updates. Recover from stalls
        // using recent sound, rather than retaining seconds of stale output.
        if (device_frames + pending_frames > limit()) {
            rebuffer();
            SDL_ClearQueuedAudio(device);
            device_frames = 0;
            if (statistics()) wdc::log(wdc::LogLevel::Info, "[wdc] audio backlog discarded\n");
        }
        bool failed = false;
        for (const auto& samples : pending) {
            if (failed) break;
            // queue_samples() trims pending output to at most 250 ms.
            const auto bytes = static_cast<uint32_t>(samples.size());
            failed = SDL_QueueAudio(device, samples.data(), bytes) != 0;
            if (!failed && report) submitted_frames += samples.size() / frame_bytes();
        }
        if (failed) {
            wdc::log(wdc::LogLevel::Warn, "[wdc] audio submission failed; reopening: %s\n", SDL_GetError());
            close_device();
            retry_at = now + 1000;
        } else if (prime && SDL_GetQueuedAudioSize(device) / frame_bytes() >= reserve()) {
            SDL_PauseAudioDevice(device, 0);
            prime = false;
            if (statistics()) wdc::log(wdc::LogLevel::Info, "[wdc] audio playback started\n");
        }
    }
    pending.clear(); pending_frames = 0;
    device_frames = device ? SDL_GetQueuedAudioSize(device) / frame_bytes() : 0;
    if (report && now >= report_at) {
        wdc::log(wdc::LogLevel::Info, "[wdc] audio PCM submitted=%llu frames, playing=%d\n",
                     static_cast<unsigned long long>(submitted_frames), device && !prime);
        submitted_frames = 0;
        report_at = now + 2000;
    }
}
