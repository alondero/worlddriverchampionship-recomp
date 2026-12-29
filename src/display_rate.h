// Host-only: a picture rate and its grid over the race's 30 Hz samples.
#pragma once
#include <cstdint>
#include <numeric>

namespace wdc::render {
// Pictures per second as a ratio, such as 144/1 or 60000/1001. Picture k is shown
// k * 30 / rate samples into the race, so every rate shares the same samples.
struct DisplayRate {
    static constexpr unsigned max_hz = 1000;
    unsigned numerator = 0, denominator = 1;
    static constexpr DisplayRate from_millihertz(unsigned value) {
        const auto divisor = std::gcd(value, 1000u);
        return {value / divisor, 1000u / divisor};
    }
    // 30 Hz and below have nothing to show between two samples.
    constexpr bool supported() const {
        return denominator && denominator <= 1000000 && numerator > sample_scale() &&
               numerator <= uint64_t(max_hz) * denominator;
    }
    constexpr uint64_t sample_scale() const { return 30ull * denominator; }
    // The last picture that needs no more than `sample` samples.
    constexpr uint64_t last_slot(uint64_t sample) const { return sample * numerator / sample_scale(); }
    // The samples a picture needs, the last of them only partly shown.
    constexpr uint64_t samples_for(uint64_t slot) const {
        return (slot * sample_scale() + numerator - 1) / numerator;
    }
    // How much of that last sample it shows, above 0 and up to 1.
    constexpr double share_shown(uint64_t slot) const {
        return double(slot * sample_scale() - (samples_for(slot) - 1) * numerator) / numerator;
    }
    constexpr double samples_at(uint64_t slot) const { return double(slot) * double(sample_scale()) / numerator; }
    constexpr double seconds() const { return double(denominator) / numerator; }
    bool operator==(const DisplayRate&) const = default;
};
}
