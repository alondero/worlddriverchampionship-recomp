#include "replay_director.h"
#include "miniz.h"
#include <chrono>
#include <cstring>
#include <mutex>
#include <stdexcept>

namespace wdc::director {
void Keyframes::clear() {
    frames_.clear();
    first_ = {};
}

void Keyframes::add(int sample, std::span<const uint8_t> image, std::span<const uint8_t> extra) {
    if (frames_.empty()) first_.assign(image.begin(), image.end());
    else if (image.size() != first_.size()) return;
    const auto place = std::lower_bound(frames_.begin(), frames_.end(), sample, [](const auto& frame, int s) { return frame->sample < s; });
    if (place != frames_.end() && (*place)->sample == sample) return;
    if (place == frames_.begin() && !frames_.empty()) return; // before the first: it stays the first
    auto frame = std::make_unique<Frame>();
    frame->sample = sample;
    frame->extra.assign(extra.begin(), extra.end());
    std::vector<uint8_t> changed;
    for (size_t at = 0; at < image.size(); at += page) {
        const size_t bytes = std::min(page, image.size() - at);
        if (std::memcmp(image.data() + at, first_.data() + at, bytes) == 0) continue;
        frame->pages.push_back(uint32_t(at / page));
        // Against the first image most of a page is the same, which packs to next to nothing.
        const size_t to = changed.size();
        changed.resize(to + page);
        for (size_t i = 0; i < bytes; ++i) changed[to + i] = image[at + i] ^ first_[at + i];
    }
    frame->unpacked = changed.size();
    mz_ulong packed = mz_compressBound(mz_ulong(changed.size()));
    frame->packed.resize(packed);
    if (!changed.empty() && mz_compress2(frame->packed.data(), &packed, changed.data(), mz_ulong(changed.size()), MZ_BEST_SPEED) != MZ_OK) return;
    frame->packed.resize(changed.empty() ? 0 : packed);
    frame->packed.shrink_to_fit();
    frames_.insert(place, std::move(frame));
    if (frames_.size() > capacity_ && frames_.size() > 2) frames_.erase(frames_.begin() + 1);
}

int Keyframes::nearest(int sample) const {
    int found = -1;
    for (const auto& frame : frames_)
        if (frame->sample <= sample) found = frame->sample;
    return found;
}

bool Keyframes::restore(int sample, std::vector<uint8_t>& image, std::vector<uint8_t>& extra) const {
    for (const auto& frame : frames_) {
        if (frame->sample != sample) continue;
        std::vector<uint8_t> changed(frame->unpacked);
        mz_ulong unpacked = mz_ulong(changed.size());
        if (!changed.empty() && (mz_uncompress(changed.data(), &unpacked, frame->packed.data(), mz_ulong(frame->packed.size())) != MZ_OK || unpacked != changed.size()))
            return false;
        image = first_;
        for (size_t n = 0; n < frame->pages.size(); ++n) {
            const size_t at = size_t(frame->pages[n]) * page, bytes = std::min(page, image.size() - at);
            for (size_t i = 0; i < bytes; ++i) image[at + i] ^= changed[n * page + i];
        }
        extra = frame->extra;
        return true;
    }
    return false;
}

size_t Keyframes::bytes() const {
    size_t sum = first_.size();
    for (const auto& frame : frames_) sum += frame->packed.size() + frame->pages.size() * sizeof(uint32_t) + frame->extra.size();
    return sum;
}

int recording_length(std::span<const uint8_t> stream, unsigned players) {
    if (stream.size() < 4) return 0;
    const size_t end = std::min(stream.size(), size_t(stream[0]) << 24 | size_t(stream[1]) << 16 | size_t(stream[2]) << 8 | stream[3]);
    size_t next = 4;
    struct Track { bool runs = false; int count = 0; } tracks[2][2];
    const auto play = [&](Track& track) {
        if (!track.runs) {
            if (next >= end) return false;
            track.count = int8_t(stream[next++]);
            if (track.count >= 0) {
                if (next >= end) return false;
                ++next;
            }
            track.runs = true;
        }
        if (track.count < 0) {
            if (next >= end) return false;
            ++next;
            if (++track.count == 0) track.runs = false;
        } else if (track.count-- == 0) {
            track.runs = false;
        }
        return true;
    };
    if ((players & 3) == 0) return 0;
    for (int samples = 0;; ++samples)
        for (int player = 0; player < 2; ++player)
            if (players >> player & 1)
                for (Track& track : tracks[player])
                    if (!play(track)) return samples;
}

namespace {
std::mutex mutex;
Asked asked;
Status shown;
void touch() { shown.touched = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
void go_to(int sample) {
    asked.seeks = true;
    asked.to = std::clamp(sample, 0, std::max(shown.length - 1, 0));
    asked.steps = 0;
}
}

void ask(Wish wish) {
    std::lock_guard lock(mutex);
    if (!shown.available) return;
    touch();
    switch (wish) {
    case Wish::PlayOrPause: asked.paused = !asked.paused; break;
    case Wish::Faster:
        if (asked.paused) asked.paused = false;
        else asked.speed = std::min(asked.speed + 1, int(speeds.size()) - 1);
        break;
    case Wish::Slower:
        if (asked.speed == 0) asked.paused = true;
        else --asked.speed;
        break;
    case Wish::StepOn: asked.paused = true; ++asked.steps; break;
    case Wish::StepBack: asked.paused = true; go_to((asked.seeks ? asked.to : shown.sample) - 1); break;
    case Wish::NextCar: ++asked.cars; break;
    case Wish::PreviousCar: --asked.cars; break;
    }
}
void set_speed(int index) {
    std::lock_guard lock(mutex);
    if (!shown.available) return;
    touch();
    asked.speed = std::clamp(index, 0, int(speeds.size()) - 1);
    asked.paused = false;
}
void seek(int sample) {
    std::lock_guard lock(mutex);
    if (!shown.available) return;
    touch();
    go_to(sample);
}
void skip(int samples) {
    std::lock_guard lock(mutex);
    if (!shown.available) return;
    touch();
    go_to((asked.seeks ? asked.to : shown.sample) + samples);
}
Status status() {
    std::lock_guard lock(mutex);
    Status copy = shown;
    copy.speed = asked.speed;
    copy.paused = asked.paused;
    return copy;
}
Asked take() {
    std::lock_guard lock(mutex);
    const Asked result = asked;
    asked.steps = asked.cars = 0;
    asked.seeks = false;
    return result;
}
void publish(const Status& s) {
    std::lock_guard lock(mutex);
    const double touched = shown.touched;
    shown = s;
    shown.touched = touched;
}
void reset() {
    std::lock_guard lock(mutex);
    asked = {};
    shown = {};
}
}
