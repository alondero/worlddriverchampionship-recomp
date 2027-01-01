#include "audio_config.h"
#include <atomic>

namespace wdc::audio {
namespace {
// Engine, then four percentages, one byte each.
constexpr uint64_t packed(const Choices& c) {
    return uint64_t(c.engine) | uint64_t(c.master) << 8 | uint64_t(c.music) << 16 | uint64_t(c.engines) << 24 | uint64_t(c.effects) << 32;
}
std::atomic<uint64_t> current{packed({})};
}
void configure(Choices choices) { current.store(packed(normalize(choices)), std::memory_order_relaxed); }
Choices chosen() {
    const uint64_t all = current.load(std::memory_order_relaxed);
    const auto byte = [&](int index) { return int(all >> index * 8 & 0xFF); };
    return {Engine(byte(0)), byte(1), byte(2), byte(3), byte(4)};
}
int16_t scaled(int16_t volume, Bus bus) {
    const auto all = chosen();
    const int share = bus == Bus::Music ? all.music : bus == Bus::Engine ? all.engines : all.effects;
    return int16_t(int(volume) * share / 100);
}
}
