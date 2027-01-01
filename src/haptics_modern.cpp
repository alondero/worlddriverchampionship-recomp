#include "haptics_modern.h"
#include "ports.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <mutex>

namespace wdc::haptics {
namespace {
float share(float value) { return std::isfinite(value) ? std::clamp(value, 0.0f, 1.0f) : 0.0f; }
float between(float value, float low, float high) { return share((value - low) / (high - low)); }

struct Port { std::mutex mutex; Feedback feedback; uint64_t until = 0; };
std::array<Port, ports::count> published;
uint64_t now_ms() {
    return uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}
bool valid(int port) { return port >= 0 && port < ports::count; }
}

Motors Synth::advance(const Physics& now, float seconds) {
    if (!(seconds > 0)) return {};
    if (!begun_) {
        begun_ = true;
        compression_ = now.compression;
        gear_ = now.gear;
    }
    const auto fade = [&](float& strength, float time) {
        strength = share(strength) * std::exp(-seconds / time);
        if (strength < 0.005f) strength = 0; // nobody feels it, and the motor can rest
    };
    fade(hit_, 0.16f);
    fade(bump_, 0.05f);
    fade(shift_, 0.05f);

    // A wall at 0.5 m/s can be felt, one at 15 m/s is the strongest. A car gives way.
    const float wall = std::fabs(now.wall), scrape = std::fabs(now.scrape);
    if (wall > 0.5f) hit_ = std::max(hit_, 0.3f + 0.7f * between(wall, 0.5f, 15.0f));
    if (scrape > 0.3f) hit_ = std::max(hit_, 0.2f + 0.6f * between(scrape, 0.3f, 6.0f));
    // A spring that moves faster than driving and braking make it.
    float moved = 0;
    for (size_t i = 0; i < now.compression.size(); ++i) {
        const float by = std::fabs(now.compression[i] - compression_[i]) / (seconds * 30.0f);
        if (std::isfinite(by)) moved = std::max(moved, by);
    }
    compression_ = now.compression;
    if (moved > 0.02f) bump_ = std::max(bump_, 0.25f + 0.6f * between(moved, 0.02f, 0.08f));
    if (now.gear != gear_) shift_ = 0.22f;
    gear_ = now.gear;

    beat_ = !beat_;
    phase_ = std::fmod(phase_ + seconds * 2.5f, 1.0f);
    const float engine = now.engine > 0.98f ? (beat_ ? 0.14f : 0.0f)
        : now.speed < 1.0f ? 0.035f + 0.025f * std::sin(phase_ * 6.2831853f) : 0.0f;

    Motors motors;
    motors.low = share(std::max({hit_, bump_, shift_, engine}));
    const float moving = between(now.speed, 1.0f, 12.0f);
    const float scrub = 0.65f * std::max(share(now.slide[0]), 0.8f * share(now.slide[1]));
    float rough = 0;
    for (const float wheel : now.rough) rough += share(wheel) / float(now.rough.size());
    // The ground is felt in pulses, so it is unlike a slide.
    const float ground = rough * (beat_ ? 0.55f : 0.3f);
    const float held = now.abs && now.brake > 0 ? (beat_ ? 0.5f : 0.1f) : 0.0f;
    motors.high = share(moving * std::max({scrub, ground, held}));

    const float least = std::min({now.slip[0], now.slip[1], now.slip[2], now.slip[3]}), most = std::max(now.slip[2], now.slip[3]);
    if (now.brake > 0) motors.left = moving * std::max(0.9f * between(-least, 0.15f, 0.8f), held);
    // This game's driven wheels always turn well ahead of the road, by a third at full throttle.
    if (now.throttle > 0) motors.right = 0.9f * between(most, 0.45f, 1.4f);
    motors.left = share(motors.left);
    motors.right = share(motors.right);
    return motors;
}

void publish(int port, const Feedback& feedback) {
    if (!valid(port)) return;
    std::lock_guard lock(published[size_t(port)].mutex);
    published[size_t(port)].feedback = feedback;
    published[size_t(port)].until = now_ms() + lease_ms;
}
void silence(int port) {
    if (!valid(port)) return;
    std::lock_guard lock(published[size_t(port)].mutex);
    published[size_t(port)].until = 0;
}
Feedback read(int port) {
    if (!valid(port)) return {};
    std::lock_guard lock(published[size_t(port)].mutex);
    return now_ms() < published[size_t(port)].until ? published[size_t(port)].feedback : Feedback{};
}

// The start of the DualSense's output report, as SDL takes it: byte 0 says which parts
// count (4 the right trigger, 8 the left one), and each trigger has 11 bytes, a
// kind and its numbers: 1 resists from a place on, 6 shakes.
std::array<uint8_t, 47> dualsense_triggers(float brake, float left_slip, float right_slip) {
    std::array<uint8_t, 47> bytes{};
    bytes[0] = 0x04 | 0x08;
    const auto trigger = [&](size_t at, float resist, float slip) {
        const auto amount = [](float value) { return uint8_t(std::lround(share(value) * 255.0f)); };
        if (share(slip) > 0.05f) {
            bytes[at] = 0x06;
            bytes[at + 1] = 30;             // times a second
            bytes[at + 2] = amount(slip * 0.4f);
            bytes[at + 3] = 40;             // from this place on
        } else if (share(resist) > 0) {
            bytes[at] = 0x01;
            bytes[at + 1] = 40;
            bytes[at + 2] = amount(resist);
        }
    };
    trigger(10, 0, right_slip);
    trigger(21, brake, left_slip);
    return bytes;
}
}
