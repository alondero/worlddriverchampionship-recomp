// Host-only: decides which moment of the race the next picture shows, how many
// input samples it needs and when it is due. No guest memory and no system
// clock: callers pass the time in seconds. tests/test_race_clock.cpp.
#pragma once
#include "display_rate.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace wdc::render {
// The input worker delivers a sample every 1/30 second. A picture between two
// samples can be drawn once the later one is there, so the race is shown one
// sample behind its inputs, at any rate. Pictures keep to their own even grid:
// a late one is left out only when the next is due as well, and the race never
// runs faster or slower than its samples arrive.
class RaceClock {
public:
    static constexpr double sample_seconds = 1.0 / 30.0;
    struct Picture {
        unsigned samples = 0;  // to take before drawing it
        double shown = 1;      // of the last sample, above 0 and up to 1
        double advance = 1;    // samples since the picture before
        double due = 0;        // when to present it
        bool restarted = false; // it does not follow the picture before
    };

    explicit RaceClock(DisplayRate rate = {}) : rate_(rate) {}
    DisplayRate rate() const { return rate_; }
    void set_rate(DisplayRate rate) {
        rate_ = rate;
        restart();
    }

    // The worker added a sample at `now`. The grid follows the average arrival,
    // so scheduling noise does not reach the screen; a real jump, such as after a
    // full ring, moves it at once.
    void arrived(double now) {
        ++arrivals_;
        const double error = now - (origin_ + double(arrivals_) * sample_seconds);
        origin_ += arrivals_ == 1 || std::abs(error) > 0.5 * sample_seconds ? error : 0.03 * error;
    }

    // `waiting` samples are in the ring. The caller takes Picture::samples of
    // them, waiting for the first if there is none yet.
    Picture next(double now, unsigned waiting) {
        Picture picture;
        const uint64_t taken = arrivals_ > waiting ? arrivals_ - waiting : 0;
        picture.restarted = !started_ || taken != taken_;
        if (picture.restarted) {
            // Before a race's first sample the grid is none or an earlier race's.
            const double last_arrival = origin_ + double(arrivals_) * sample_seconds;
            if (now - last_arrival > 2 * sample_seconds) origin_ += now - last_arrival;
            slot_ = rate_.last_slot(taken);
            last_shown_ = double(taken);
        }
        started_ = true;
        const double samples_due = (now - origin_) / sample_seconds - 1.0;
        const uint64_t late = samples_due <= 0 ? 0 : uint64_t(samples_due * rate_.numerator / double(rate_.sample_scale()));
        slot_ = std::max(slot_ + 1, late);
        uint64_t needed = std::max(rate_.samples_for(slot_), taken);
        if (const uint64_t most = taken + std::max(waiting, 1u); needed > most) {
            needed = most;
            slot_ = rate_.last_slot(needed);
        }
        picture.samples = unsigned(needed - taken);
        picture.shown = rate_.share_shown(slot_);
        const double at = rate_.samples_at(slot_);
        picture.advance = std::clamp(at - last_shown_, 0.0, 8.0);
        picture.due = origin_ + (at + 1.0) * sample_seconds + lead_;
        last_shown_ = at;
        taken_ = needed;
        return picture;
    }

    // A picture took `seconds` to prepare. Pictures are due that much after the
    // earliest moment they can be begun, so that they come at even intervals.
    void prepared(double seconds) {
        lead_ = std::min(std::max(seconds, lead_ * 0.98), rate_.seconds());
    }
    // The next picture starts anew, with nothing from before.
    void restart() { started_ = false; }

private:
    DisplayRate rate_;
    uint64_t arrivals_ = 0, taken_ = 0, slot_ = 0;
    double origin_ = 0, lead_ = 0, last_shown_ = 0;
    bool started_ = false;
};
}
