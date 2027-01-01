// What the motors do over a made-up drive. No ROM, SDL or guest memory.
#include "haptics_modern.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <limits>
#include <stdexcept>
#include <thread>

using namespace wdc::haptics;
namespace {
constexpr float step = 1.0f / 30.0f;
void require(bool condition, const char* message) { if (!condition) throw std::runtime_error(message); }

struct Peak { Motors most, least{1, 1, 1, 1}, last; };
struct Drive {
    Synth synth;
    Physics car;
    Peak go(int steps, const std::function<void(Physics&, int)>& change = {}) {
        Peak peak;
        for (int i = 0; i < steps; ++i) {
            if (change) change(car, i);
            const auto m = synth.advance(car, step);
            for (float Motors::*motor : {&Motors::low, &Motors::high, &Motors::left, &Motors::right}) {
                require(m.*motor >= 0 && m.*motor <= 1, "a motor left its range");
                peak.most.*motor = std::max(peak.most.*motor, m.*motor);
                peak.least.*motor = std::min(peak.least.*motor, m.*motor);
            }
            peak.last = m;
        }
        return peak;
    }
};

void timeline() {
    Drive d;
    d.car.compression = {0.05f, 0.05f, 0.06f, 0.06f};
    d.car.engine = 0.2f;
    const auto idle = d.go(60);
    require(idle.most.low > 0 && idle.most.low < 0.1f && idle.most.high == 0 && idle.most.left == 0 && idle.most.right == 0, "idle is only a faint beat");

    const auto launch = d.go(30, [](Physics& c, int i) { c.throttle = 1; c.engine = 0.7f; c.speed = float(i) * 0.5f; c.slip[2] = c.slip[3] = 1.1f; });
    require(launch.most.right > 0.5f && launch.most.left == 0, "wheelspin belongs to the right trigger");
    require(launch.most.low < 0.1f, "accelerating is not a blow");
    const auto cruise = d.go(30, [](Physics& c, int) { c.speed = 40; c.slip = {}; });
    require(cruise.last == Motors{}, "a smooth road at speed is silent");
    const auto shift = d.go(20, [](Physics& c, int) { c.gear = 2; });
    require(shift.most.low > 0.1f && shift.most.low < 0.3f && shift.last.low < 0.01f, "a gear change is a short, soft thump");

    const auto gravel = d.go(30, [](Physics& c, int) { c.rough = {0.6f, 0.6f, 0.6f, 0.6f}; });
    require(gravel.most.high > 0.2f && gravel.most.low < 0.01f, "gravel belongs to the light motor");
    require(gravel.most.high > gravel.least.high, "gravel is no even hum");
    d.go(1, [](Physics& c, int) { c.rough = {}; });

    const auto curb = d.go(1, [](Physics& c, int) { c.compression[1] += 0.06f; });
    require(curb.most.low > 0.5f && curb.most.high == 0, "a curb hits the heavy motor");
    require(d.go(30).last.low < 0.01f, "a curb does not fade");
    const auto weight = d.go(30, [](Physics& c, int) { for (float& spring : c.compression) spring += 0.002f; });
    require(weight.most.low < 0.01f, "weight moving forward is not a blow");

    const auto lockup = d.go(20, [](Physics& c, int) { c.throttle = 0; c.brake = 1; c.slip[0] = c.slip[1] = -0.9f; });
    require(lockup.most.left > 0.8f && lockup.most.right == 0, "a locked wheel belongs to the left trigger");
    const auto abs = d.go(20, [](Physics& c, int) { c.slip = {}; c.abs = true; });
    require(abs.most.left > 0.4f && abs.least.left < 0.2f && abs.most.high > 0.4f, "ABS does not pulse");
    d.go(1, [](Physics& c, int) { c.brake = 0; c.abs = false; });

    const auto crash = d.go(1, [](Physics& c, int) { c.wall = 15; });
    require(crash.most.low > 0.95f, "a crash is not the strongest blow");
    const auto after = d.go(45, [](Physics& c, int) { c.wall = 0; });
    require(after.last.low < 0.01f, "a crash does not fade");
}
void slide_ramps() {
    float last = -1;
    for (int i = 0; i <= 20; ++i) {
        Synth synth;
        Physics car;
        car.speed = 30;
        car.slide[0] = float(i) / 20;
        const float high = synth.advance(car, step).high;
        require(high > last, "the light motor does not grow with the slide");
        last = high;
    }
    Synth synth;
    Physics car;
    car.slide[0] = 1;
    require(synth.advance(car, step).high == 0, "a standing car slides");
}
void bad_numbers() {
    const float nan = std::numeric_limits<float>::quiet_NaN(), infinite = std::numeric_limits<float>::infinity();
    for (const float bad : {nan, infinite, -infinite}) {
        Drive d;
        d.go(3);
        d.go(3, [&](Physics& c, int) { c = {bad, bad, bad, bad, {bad, bad}, {bad, bad, bad, bad}, {bad, bad, bad, bad}, {bad, bad, bad, bad}, bad, bad, 1, true}; });
        const auto after = d.go(60, [](Physics& c, int) { c = {}; c.speed = 20; });
        require(after.last == Motors{}, "a bad number stays");
    }
    require(Synth().advance({}, 0) == Motors{}, "no time passed");
}
void leases() {
    const Feedback loud{{1, 1, 1, 1}, {1, 1, 1}, true};
    publish(1, loud);
    require(read(1).motors == loud.motors && read(1).driving && !read(0).driving, "ports are not apart");
    silence(1);
    require(!read(1).driving && read(1).motors == Motors{} && read(1).force.torque == 0, "a pause leaves something on");
    publish(1, loud);
    std::this_thread::sleep_for(std::chrono::milliseconds(lease_ms + 30));
    require(!read(1).driving && read(1).motors == Motors{}, "feedback outlives its lease");
    publish(-1, loud);
    publish(4, loud);
    require(!read(-1).driving && !read(4).driving, "a port that does not exist");
}
void triggers() {
    const auto off = dualsense_triggers(0, 0, 0);
    require(off[0] == 0x0C && off[10] == 0 && off[21] == 0, "silence must give both triggers back");
    const auto held = dualsense_triggers(0.5f, 0, 1);
    require(held[10] == 6 && held[21] == 1 && held[23] == 128, "the wrong trigger resists");
    require(dualsense_triggers(0.5f, 1, 0)[21] == 6, "a locked wheel must shake the brake");
}
}
int main() {
    try {
        timeline();
        slide_ramps();
        bad_numbers();
        leases();
        triggers();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
    std::puts("haptics tests passed");
}
