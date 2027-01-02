#undef NDEBUG
#include "guest_globals.h"
#include "race_motion.h"
#include "race_globals.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>

// Shows a synthetic race between two samples: everything stands where it was at that
// moment, and afterwards RDRAM is as it was, word for word.
using namespace wdc::render;

namespace {
std::vector<uint8_t> memory(8 * 1024 * 1024);
uint8_t* const rdram = memory.data();
constexpr uint32_t car = 0x800BA7F0, scene = 0x800ABE40, camera = scene + 0x11C;
constexpr uint32_t smoke = 0x80200000, buffer = 0x80200100, points = 0x80200200, looks = 0x80200300;
constexpr uint32_t strip = 0x80201000, vertices = 0x80202000;
constexpr double pi = 3.14159265358979323846;

void set(uint32_t at, uint32_t value) { std::memcpy(rdram + (at & 0x7FFFFF), &value, 4); }
void set(uint32_t at, double value) { set(at, std::bit_cast<uint32_t>(float(value))); }
void set_half(uint32_t at, int value) { const int16_t v = int16_t(value); std::memcpy(rdram + ((at & 0x7FFFFF) ^ 2), &v, 2); }
uint32_t get(uint32_t at) { return race::word(rdram, at); }
double real(uint32_t at) { return std::bit_cast<float>(get(at)); }
int half(uint32_t at) { int16_t v; std::memcpy(&v, rdram + ((at & 0x7FFFFF) ^ 2), 2); return v; }
bool near(double a, double b, double within = 1e-4) { return std::abs(a - b) < within; }

// Rows forward, right and up of something that turned about the vertical.
Pose facing(double angle, double x, double y, double z) {
    const double rows[16] = {std::cos(angle), std::sin(angle), 0, 0, -std::sin(angle), std::cos(angle), 0, 0, 0, 0, 1, 0, x, y, z, 1};
    Pose pose;
    for (int i = 0; i < 16; ++i) pose[i] = std::bit_cast<uint32_t>(float(rows[i]));
    return pose;
}
// A wheel that has rolled forwards along x by `angle`: its axle, row 1, is y.
Pose rolled(double angle, double x) {
    const double c = std::cos(angle), s = std::sin(angle);
    const double rows[16] = {c, 0, -s, 0, 0, 1, 0, 0, s, 0, c, 0, x, 0, 0, 1};
    Pose pose;
    for (int i = 0; i < 16; ++i) pose[i] = std::bit_cast<uint32_t>(float(rows[i]));
    return pose;
}
void set(uint32_t at, const Pose& pose) { for (uint32_t i = 0; i < 16; ++i) set(at + i * 4, pose[i]); }

// The race after `sample`: the car drives 1.5 m a sample along x, a wheel turns 2.6 rad.
void drive(int sample) {
    set(globals::next_race_kind.address, 3u); set(0x8007E574, 1u); set(globals::race_car_count.address, 1u);
    set(0x8007DF48, uint32_t(sample * 40));
    set(car, 0x80300000u);
    set(car + 0x14, facing(0.1 * sample, 1.5 * sample, 0, 0));
    for (uint32_t w = 0; w < 4; ++w) set(car + 0x94 + w * 0x84, rolled(2.6 * sample, 1.5 * sample));
    set(car + 0x94 + 0x80, strip);
    set(strip + 0x10, vertices); set(strip + 0x14, 4u);
    for (int side = 0; side < 2; ++side) {
        set_half(vertices + 12 + side * 6, 100 * sample);
        set_half(vertices + 14 + side * 6, side);
        set_half(vertices + 16 + side * 6, 0);
    }
    set(car + 0xB78, smoke); set(smoke, buffer);
    set(buffer, points); set(buffer + 4, 2u); set(buffer + 0x10, looks);
    set_half(looks, 50); rdram[((looks + 3) & 0x7FFFFF) ^ 3] = uint8_t(5 + sample);
    set_half(points + 4, 20 * sample);
    set_half(looks + 8, sample == 2 ? 50 : 0); // a second puff begins at sample 2
    set(scene + 0x74, 1u); set(scene + 0x78, 0u); set(scene + 0x2DC, camera); set(scene + 0x2E0, car);
    set(camera, facing(0.1 * sample, 1.5 * sample - 6, 0, 2));
    set(camera + 0x4C, 0u);
    set(camera + 0x50, uint32_t(640 * sample));
    set(camera + 0x60, 60.0 + sample);
}
}

int main() {
    // Wheels follow the way the car goes, not the shorter way round.
    const double up[3] = {0, 0, 1}, forwards[3] = {1.5, 0, 0}, backwards[3] = {-1.5, 0, 0}, still[3] = {};
    for (double turned : {0.2, 1.0, 2.6, 3.5, 5.0}) {
        Pose shown;
        assert(interpolate_wheel(rolled(0.4, 0), rolled(0.4 + turned, 1.5), up, forwards, 0.25, shown));
        const auto expected = rolled(0.4 + turned / 4, 0.375);
        for (unsigned i = 0; i < 15; ++i) if (i % 4 != 3) assert(near(component(shown, i), component(expected, i)));
        assert(interpolate_wheel(rolled(0.4, 0), rolled(0.4 - turned, -1.5), up, backwards, 0.25, shown));
        const auto reversed = rolled(0.4 - turned / 4, -0.375);
        for (unsigned i = 0; i < 15; ++i) if (i % 4 != 3) assert(near(component(shown, i), component(reversed, i)));
    }
    Pose untouched = rolled(1, 1), result = untouched, broken = rolled(0, 0);
    broken[0] = std::bit_cast<uint32_t>(NAN);
    assert(!interpolate_wheel(broken, rolled(0, 0), up, still, 0.5, result) && result == untouched);

    RaceMotion motion;
    drive(1);
    motion.remember(rdram);
    drive(2);
    const auto sample = memory;
    for (double share : {0.1, 0.25, 0.5, 0.9}) {
        motion.place(rdram, share);
        const double at = 1 + share;
        assert(motion.placed());
        assert(near(real(car + 0x14 + 0x30), 1.5 * at) && near(real(car + 0x14), std::cos(0.1 * at)));
        assert(near(real(car + 0x94), std::cos(2.6 * at), 1e-3) && near(real(car + 0x94 + 0x30), 1.5 * at));
        assert(near(real(camera + 0x30), 1.5 * at - 6) && near(real(camera + 0x60), 60 + at));
        assert(near(get(camera + 0x50), 640 * at, 1) && near(get(0x8007DF48), 40 * at, 1));
        assert(near(half(vertices + 12), 100 * at, 1) && near(half(vertices + 18), 100 * at, 1) && half(vertices + 20) == 1);
        assert(near(half(points + 4), 20 * at, 1));
        // The new puff is as far behind as the car it comes from.
        assert(near(half(points + 6), -1.5 * (1 - share) * 128, 1));
        motion.restore(rdram);
        assert(!motion.placed() && memory == sample);
    }

    const auto unchanged = [&](double share) {
        motion.place(rdram, share);
        const bool same = !motion.placed();
        motion.restore(rdram);
        return same && memory == sample;
    };
    assert(unchanged(1)); // the sample itself
    motion.forget();
    assert(unchanged(0.5)); // nothing to come from

    // An online race found out that a car is 2 m and a turn of 0.3 further along than it was
    // shown. The picture goes on from the old place, with the wheels and the view.
    drive(1);
    motion.remember(rdram);
    drive(2);
    const double by[3] = {-2, 0.5, 0.25};
    motion.shift(0, by, -0.3);
    motion.place(rdram, 1);
    assert(near(real(car + 0x14 + 0x30), 3 - 2) && near(real(car + 0x14 + 0x34), 0.5) && near(real(car + 0x14 + 0x38), 0.25));
    assert(near(real(car + 0x14), std::cos(0.2 - 0.3)) && near(real(car + 0x18), std::sin(0.2 - 0.3)));
    // The wheel stands in the middle of the car here; the camera 6 m behind it.
    assert(near(real(car + 0x94 + 0x30), 1) && near(real(car + 0x94 + 0x34), 0.5));
    assert(near(real(camera + 0x30), 1 - 6 * std::cos(0.3)) && near(real(camera + 0x34), 0.5 + 6 * std::sin(0.3)) && near(real(camera + 0x38), 2.25));
    motion.restore(rdram);
    assert(memory == sample);
    double before = motion.shifted(0);
    assert(near(before, std::hypot(2, 0.5, 0.25)) && motion.shifted(1) == 0);
    int samples = 0;
    for (; motion.shifted(0) > 0; ++samples) {
        motion.settle(0.8);
        assert(motion.shifted(0) < before);
        before = motion.shifted(0);
    }
    assert(samples > 20 && samples < 45 && unchanged(1)); // about a second, and then it is over
    const double away[3] = {40, 0, 0};
    motion.shift(0, away, 0);           // too far to be believed: shown where it is
    motion.shift(99, by, 0);
    assert(motion.shifted(0) == 0 && motion.shifted(99) == 0);

    // A cut: the camera keeps its new view, at its place beside the car that is shown.
    drive(1);
    motion.remember(rdram);
    drive(2);
    set(camera + 0x4C, 1u);
    motion.place(rdram, 0.5);
    assert(near(real(camera + 0x30), 3 - 6 - 0.75) && near(real(camera), std::cos(0.2)));
    motion.restore(rdram);
    // Put somewhere else: shown there at once.
    drive(1);
    set(car + 0x14 + 0x30, 900.0);
    motion.remember(rdram);
    drive(2);
    motion.place(rdram, 0.5);
    assert(near(real(car + 0x14 + 0x30), 3));
    motion.restore(rdram);
    // Another race.
    drive(1);
    set(globals::next_race_kind.address, 5u);
    motion.remember(rdram);
    drive(2);
    assert(unchanged(0.5));

    // Addresses outside RDRAM are left alone.
    for (const uint32_t bad : {0u, 0x807FFFFCu, 0x80200001u, 0xFFFFFFF0u}) {
        drive(1);
        motion.remember(rdram);
        drive(2);
        set(scene + 0x2DC, bad); set(car + 0xB78, bad); set(car + 0x94 + 0x80, bad);
        const auto before = memory;
        motion.place(rdram, 0.5);
        motion.restore(rdram);
        assert(memory == before);
        set(car + 0xB78, smoke); set(smoke, bad); set(car + 0x94 + 0x80, strip); set(strip + 0x10, bad);
        motion.place(rdram, 0.5);
        motion.restore(rdram);
    }
    std::puts("race motion tests passed");
}
