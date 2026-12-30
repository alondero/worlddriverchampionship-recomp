#undef NDEBUG
#include "game_assists.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>

using namespace wdc::assists;

namespace {
Tuning with(Level abs, Level traction, Level stability) {
    Tuning t;
    t.abs = abs;
    t.traction = traction;
    t.stability = stability;
    return t;
}

void stock_changes_nothing() {
    const Tuning t;
    assert(t.stock() && normalize(t) == t && countersteer(t) == 0.5f);
    for (float x = -1; x <= 1; x += 0.01f) {
        assert(steer(t, x) == x && lock(t, x, 0.6f) == x);
        assert(trim(t, {30, x * 90, 0.3f, 50, -900 * x, 1, 0}, x * 1000).acceleration == x * 1000);
        assert(yaw_moment(t, {30, x * 20, x, 2000, 14000}) == 0);
    }
}

void limits() {
    Tuning t;
    t.linearity = 99;
    t.speed_sensitivity = std::numeric_limits<float>::quiet_NaN();
    t.abs = Level(9);
    t = normalize(t);
    assert(t.linearity == most_linearity && t.speed_sensitivity == 1 && t.abs == Level::Off);
}

void steering() {
    Tuning t;
    t.linearity = 2;
    assert(steer(t, 0) == 0 && steer(t, 1) == 1 && steer(t, -1) == -1 && steer(t, 0.5f) == 0.25f && steer(t, -0.5f) == -0.25f);
    float before = -1;
    for (float x = -1; x <= 1; x += 0.001f) {
        assert(steer(t, x) >= before && std::fabs(steer(t, x)) <= std::fabs(x) + 1e-3f);
        before = steer(t, x);
    }
    t.speed_sensitivity = 1.3f;
    assert(lock(t, 0.6f, 0.6f) == 0.6f && lock(t, 0.3f, 0.6f) < 0.3f);
    t.speed_sensitivity = 0.7f;
    assert(lock(t, 0.3f, 0.6f) > 0.3f && lock(t, 0.3f, 0.6f) < 0.6f);
}

// A wheel under full brakes or power, stepped as the integrator does it.
float settled_slip(const Tuning& t, float ground, float drive, float brake, float grip_back, float side = 0) {
    constexpr float radius = 0.33f, step = 1.0f / 240;
    float turning = ground / radius;
    for (int i = 0; i < 240; ++i) {
        const float slip = ground != 0 ? turning * radius / ground - 1 : 0;
        const float acceleration = drive + brake - slip * grip_back;  // the road turns it back
        turning += trim(t, {ground, turning, radius, drive, brake, 1, side}, acceleration).acceleration * step;
        if (brake < 0 && turning < 0) turning = 0;
    }
    return turning * radius / ground - 1;
}
void wheels() {
    const auto abs = [](Level level) { return with(level, Level::Off, Level::Off); };
    const auto tcs = [](Level level) { return with(Level::Off, level, Level::Off); };
    const float locked = settled_slip(abs(Level::Off), 30, 0, -900, 500);
    const float low = settled_slip(abs(Level::Low), 30, 0, -900, 500), high = settled_slip(abs(Level::High), 30, 0, -900, 500);
    assert(locked < -0.95f);                            // stands still while the car moves
    assert(low > -0.3f && low < -0.15f && high > -0.18f && high < -0.08f);
    const float spun = settled_slip(tcs(Level::Off), 10, 900, 0, 300);
    const float held = settled_slip(tcs(Level::High), 10, 900, 0, 300);
    assert(spun > 2 && held > 0.8f && held < 1.2f);     // a straight start keeps its force
    assert(settled_slip(tcs(Level::High), 10, 900, 0, 300, 1) < held * 0.6f); // less while the tyre also corners
    assert(drive_demand(Level::High, 1) < drive_demand(Level::Low, 1) && drive_demand(Level::Low, -1) == drive_demand(Level::Low, 1));

    // Held by ABS a tyre works like the ROM's locked wheel, never harder.
    for (const Level level : {Level::Low, Level::High}) {
        const auto braked = abs(level);
        assert(brake_grip(braked, -brake_slip(level, 30), 30) == -1 && brake_grip(braked, -0.6f, 30) == -1);
        assert(brake_grip(braked, 0.5f, 30) == 0.5f && brake_grip(braked, -1, 30) == -1);
        assert(brake_grip(braked, -0.5f, 1) == -0.5f && brake_slip(level, 1) == 1);  // walking pace: the ROM's
        for (float slip = 0; slip > -1; slip -= 0.01f) assert(brake_grip(braked, slip, 6) <= slip);
    }
    assert(brake_grip(Tuning{}, -0.1f, 30) == -0.1f);

    // Never more than the pedal's part is taken away, and light braking is left alone.
    const auto t = with(Level::High, Level::High, Level::Off);
    const auto free = trim(t, {30, 0, 0.33f, 0, -100, 1, 0}, -400);
    assert(free.abs && free.acceleration == -300);
    const auto light = trim(t, {30, 30 / 0.33f, 0.33f, 0, -10, 1, 0}, -10);
    assert(!light.abs && light.acceleration == -10);
    // Below walking pace the brakes may hold the car, and reverse mirrors forward.
    assert(!trim(t, {1, 0, 0.33f, 0, -100, 1, 0}, -400).abs);
    const auto back = trim(t, {-30, 0, 0.33f, 0, 100, 1, 0}, 400);
    assert(back.abs && back.acceleration == 300);
    assert(std::isnan(trim(t, {30, 0, 0.33f, 0, -1, 1, 0}, std::numeric_limits<float>::quiet_NaN()).acceleration));
}

void stability() {
    const auto low = with(Level::Off, Level::Off, Level::Low), high = with(Level::Off, Level::Off, Level::High);
    assert(yaw_moment(high, {30, 1, 0.5f, 2000, 14000}) == 0);           // about 2 degrees: tyres at work
    assert(yaw_moment(high, {3, 3, 0.5f, 2000, 14000}) == 0);            // walking pace
    // The car moves to its left of the nose and still turns right: back to the left.
    const Slide slide{30, 12, -1, 2000, 14000};
    assert(yaw_moment(high, slide) > yaw_moment(low, slide) && yaw_moment(low, slide) > 0);
    const Slide other{30, -12, 1, 2000, 14000};
    assert(yaw_moment(high, other) == -yaw_moment(high, slide));
    assert(yaw_moment(high, {30, 200, -90, 2000, 14000}) <= 14000 * 0.7f);
    assert(countersteer(high) > countersteer(low) && countersteer(low) > 0.5f);
}

void tyres() {
    assert(balanced_force(0) == 0 && balanced_force(4) == 1 && balanced_force(100) == 1);
    for (float demand : {0.5f, 3.9f, 4.0f, 100.0f, std::numeric_limits<float>::infinity()})
        assert(balanced_force(-demand) == -balanced_force(demand));
    assert(balanced_force(std::numeric_limits<float>::quiet_NaN()) == 0);
    float before = -1;
    for (float demand = 0; demand < 5; demand += 0.01f) {
        assert(balanced_force(demand) >= before && balanced_force(demand) <= 1);
        before = balanced_force(demand);
    }
    assert(balanced_slip(-1) == -balanced_slip(1) && balanced_slip(0.1f) == 0.1f);
}
}

int main() {
    stock_changes_nothing();
    limits();
    steering();
    wheels();
    stability();
    tyres();
    std::cout << "assists tests passed\n";
}
