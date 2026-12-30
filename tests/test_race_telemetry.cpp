#undef NDEBUG
#include "race_telemetry.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>

using namespace wdc::telemetry;

namespace {
bool near(float a, float b, float by = 0.01f) { return std::fabs(a - b) <= by; }

void speeds() {
    assert(shown_speed(0, true) == 0 && shown_speed(-3, true) == 0);
    assert(shown_speed(10, true) == 36 && shown_speed(10, false) == 22);
    assert(shown_speed(std::numeric_limits<float>::quiet_NaN(), true) == 0);
}

void radar() {
    float ahead, left;
    place_from({0, 0}, 0, {5, 2}, ahead, left);                 // heading along x: y is to the left
    assert(near(ahead, 5) && near(left, 2));
    place_from({1, 1}, 3.14159265f / 2, {1, 6}, ahead, left);   // heading along y
    assert(near(ahead, 5) && near(left, 0));
    place_from({1, 1}, 3.14159265f / 2, {4, 1}, ahead, left);   // x is then to the right
    assert(near(ahead, 0) && near(left, -3));
    assert(radar_strength(radar_range) == 0 && radar_strength(1e9f) == 0 && radar_strength(3) == 1);
    assert(radar_strength(std::numeric_limits<float>::infinity()) == 0);
}

void lights() {
    assert(shift_lights(0, 8000, 9) == 0 && shift_lights(8000, 0, 9) == 0);
    int before = 0;
    for (float rpm = 0; rpm < 9000; rpm += 10) {
        const int lit = shift_lights(rpm, 8000, 9);
        assert(lit >= before && lit <= 9);
        before = lit;
    }
    assert(shift_lights(8000 * 0.985f + 1, 8000, 9) == 9); // all on when it is time to change
}

void paces() {
    Pace slow, fast;
    float seconds = 0;
    assert(!difference(slow, fast, seconds));
    for (int i = 0; i <= 100; ++i) {
        slow.add(float(i) * 3.0f, float(i) * 0.2f);     // 15 m/s
        fast.add(float(i) * 6.0f, float(i) * 0.2f);     // 30 m/s
    }
    assert(near(slow.time_at(150), 10) && near(fast.time_at(150), 5));
    assert(near(slow.time_at(152.3f), 152.3f / 15));
    assert(difference(slow, fast, seconds) && near(seconds, 10, 0.05f)); // at 300 m, the last shared place
    assert(difference(fast, slow, seconds) && near(seconds, -10, 0.05f));
    slow.add(200, 40);                                  // going back changes nothing
    slow.add(std::numeric_limits<float>::quiet_NaN(), 41);
    assert(near(slow.reached(), 300) && near(slow.time_at(300), 20));
}

void drive_lap(Laps& laps, int lap, float speed, float length, float to = 1.0f) {
    for (float time = 0; time * speed < length * to; time += 1.0f / 30) laps.sample(lap, time * speed, time, length);
}
void laps() {
    Laps laps;
    float seconds = 0;
    drive_lap(laps, 0, 20, 1000);
    assert(!laps.delta(seconds) && laps.best_time() == 0);  // no reference yet
    laps.sample(1, 0, 0, 1000);
    assert(near(laps.best_time(), 50, 0.1f));
    drive_lap(laps, 1, 25, 1000, 0.5f);
    assert(laps.delta(seconds) && near(seconds, -5, 0.1f)); // 500 m in 20 s instead of 25
    laps.restart();
    assert(!laps.delta(seconds) && near(laps.best_time(), 50, 0.1f)); // a restart keeps the reference
    drive_lap(laps, 0, 10, 1000);                               // a slower lap does not replace it
    laps.sample(1, 0, 0, 1000);
    assert(near(laps.best_time(), 50, 0.1f));
    laps.forget();
    assert(laps.best_time() == 0);
    laps.sample(0, 400, 0, 1000);                               // begun in the middle: never a reference
    for (float along = 400; along < 1000; along += 5) laps.sample(0, along, (along - 400) / 50, 1000);
    laps.sample(1, 0, 0, 1000);
    assert(laps.best_time() == 0);
}

void nothing_drawn() {
    assert(!latest().shown && latest().number == 0);
}
}

int main() {
    speeds();
    radar();
    lights();
    paces();
    laps();
    nothing_drawn();
    std::cout << "race telemetry tests passed\n";
}
