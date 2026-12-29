#undef NDEBUG
#include "race_clock.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>

// Runs the race clock against a simulated 30 Hz input worker: at each display rate the
// race advances 30 samples a second, never more, and its pictures come at even intervals.
using namespace wdc::render;

namespace {
struct Result { double seconds = 0, advance = 0, smallest_gap = 1, largest_gap = 0, largest_step = 0; unsigned samples = 0, pictures = 0; };

// `drawing` is the time each picture takes, `jitter` how unevenly samples arrive.
Result run(DisplayRate rate, double seconds, double drawing, double jitter) {
    RaceClock clock(rate);
    Result result;
    double now = 0, last_due = 0, last_shown = 0;
    unsigned arrived = 0, waiting = 0, taken = 0;
    const auto arrival = [&](unsigned n) { return (n + 1) / 30.0 + jitter * std::sin(n * 1.7); };
    const auto deliver = [&](double until) {
        for (; arrival(arrived) <= until; ++arrived, ++waiting) clock.arrived(arrival(arrived));
    };
    while (now < seconds) {
        deliver(now);
        const auto picture = clock.next(now, waiting);
        if (picture.samples > waiting) { // wait for it, as the game does
            now = arrival(arrived);
            deliver(now);
        }
        assert(picture.samples <= waiting);
        waiting -= picture.samples;
        taken += picture.samples;
        assert(picture.shown > 0 && picture.shown <= 1);
        const double shown = taken - 1 + picture.shown; // moments of the race never go back
        assert(shown >= last_shown);
        now += drawing;
        clock.prepared(drawing);
        now = std::max(now, picture.due);
        if (now > 1.0) { // settled
            if (result.pictures++) {
                result.smallest_gap = std::min(result.smallest_gap, picture.due - last_due);
                result.largest_gap = std::max(result.largest_gap, picture.due - last_due);
                result.largest_step = std::max(result.largest_step, shown - last_shown);
                result.samples += picture.samples;
                result.advance += picture.advance;
                result.seconds += picture.due - last_due;
            }
            last_due = picture.due;
        }
        last_shown = shown;
    }
    return result;
}
}

int main() {
    const DisplayRate rates[] = {{31, 1}, {45, 1}, {50, 1}, {60000, 1001}, {60, 1}, {75, 1}, {90, 1}, {120, 1},
                                 {144, 1}, {165, 1}, {240, 1}, {360, 1}, {1000, 1}};
    for (const auto rate : rates) {
        const double hz = 1 / rate.seconds();
        const auto even = run(rate, 11, 0.0005, 0);
        std::printf("%.2f Hz: %u pictures and %u samples in %.2f s\n", hz, even.pictures, even.samples, even.seconds);
        assert(std::abs(even.pictures / even.seconds - hz) < 0.01 * hz);
        assert(std::abs(even.samples / even.seconds - 30) < 0.3);
        assert(std::abs(even.advance / even.seconds - 30) < 0.3);
        assert(std::abs(even.smallest_gap - rate.seconds()) < 1e-6 && std::abs(even.largest_gap - rate.seconds()) < 1e-6);
        assert(std::abs(even.largest_step - 30 / hz) < 1e-6);

        // Samples a millisecond early or late move pictures by a small part of that.
        const auto uneven = run(rate, 11, 0.0005, 0.001);
        assert(uneven.largest_gap - uneven.smallest_gap < 0.0002);
        assert(std::abs(uneven.samples / uneven.seconds - 30) < 0.3);
        // Too slow for the rate: fewer pictures, the same race.
        const auto slow = run(rate, 11, 0.045, 0);
        assert(std::abs(slow.samples / slow.seconds - 30) < 0.4);
        assert(slow.pictures < 23 * 10 && std::abs(slow.advance / slow.seconds - 30) < 0.4);
    }

    // Every picture needs a sample of its own at 30 Hz: nothing lies between.
    assert(!DisplayRate({30, 1}).supported() && !DisplayRate({0, 1}).supported() && !DisplayRate({1001, 1}).supported());
    assert(DisplayRate({30001, 1000}).supported() && DisplayRate({1000, 1}).supported());
    assert((DisplayRate::from_millihertz(59940) == DisplayRate{2997, 50}));
    // 90 Hz shows a third, two thirds and the whole of each sample.
    const DisplayRate ninety{90, 1};
    assert(ninety.samples_for(4) == 2 && std::abs(ninety.share_shown(4) - 1.0 / 3) < 1e-12);
    assert(ninety.samples_for(6) == 2 && ninety.share_shown(6) == 1 && ninety.last_slot(2) == 6);

    // A race begins before its first sample is there.
    RaceClock early({60, 1});
    const auto first = early.next(500.0, 0);
    assert(first.samples == 1 && first.due >= 500.0 && first.due < 500.1);
    // So does the next one, long after it.
    early.arrived(500.02);
    early.restart();
    const auto second = early.next(560.0, 1);
    assert(second.samples == 1 && second.due >= 560.0 && second.due < 560.1);

    // Samples left in the ring by something else, as at a restart, begin a new count.
    RaceClock clock({120, 1});
    clock.arrived(0.0);
    clock.arrived(1 / 30.0);
    assert(clock.next(0.04, 2).restarted);
    assert(!clock.next(0.05, 1).restarted);
    clock.arrived(2 / 30.0);
    clock.arrived(3 / 30.0);
    assert(clock.next(0.11, 0).restarted);
    clock.restart();
    assert(clock.next(0.12, 0).restarted);
    std::puts("race clock tests passed");
}
