// The force on a steering wheel, and what its axes mean. No ROM or SDL.
#include "wheel_ffb.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <limits>
#include <stdexcept>

using namespace wdc;
namespace {
void require(bool condition, const char* message) { if (!condition) throw std::runtime_error(message); }
bool near(float a, float b, float by = 0.001f) { return std::fabs(a - b) < by; }

// A car that turns with its front wheels at `angle` to the left: the tires
// push it to the left, up to what they can.
wheel::Steering turning(float angle, float speed = 30) {
    wheel::Steering s;
    s.angle = angle;
    s.speed = speed;
    const float demand = std::fabs(angle * 20), used = demand > 3 ? 0.8f : demand < 1 ? demand : 1.0f;
    for (size_t i = 0; i < 2; ++i) {
        s.tires.available[i] = 4000;
        s.tires.demand[i] = demand;
        s.tires.lateral[i] = std::copysign(4000 * used, angle);
    }
    return s;
}
void aligning() {
    for (const float angle : {0.01f, 0.04f, 0.1f, 0.3f}) {
        const float left = wheel::aligning_torque(turning(angle)), right = wheel::aligning_torque(turning(-angle));
        require(left < 0 && near(right, -left), "the force does not turn the wheels straight");
        require(std::fabs(left) <= 1, "the force left its range");
    }
    require(std::fabs(wheel::aligning_torque(turning(0.15f))) < std::fabs(wheel::aligning_torque(turning(0.05f))), "steering does not go light when the tires slide");
    require(wheel::aligning_torque(turning(0.1f, 0)) == 0, "a standing car turns the wheel");
    require(wheel::aligning_torque(turning(0)) == 0, "driving straight pulls");
    auto air = turning(0.1f);
    air.tires.available = {};
    require(wheel::aligning_torque(air) == 0, "wheels in the air pull");
    auto jolt = turning(0);
    jolt.jolt = 0.5f;
    require(wheel::force_for(jolt).torque > 0, "a jolt is not felt");
}
void bad_numbers() {
    for (const float bad : {std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity(), 1e38f}) {
        const wheel::Steering s{{{bad, bad}, {bad, bad}, {bad, bad}}, bad, bad, bad};
        const auto force = wheel::force_for(s);
        for (const float value : {force.torque, force.spring, force.damper}) require(std::isfinite(value) && std::fabs(value) <= 1, "a bad number got through");
        wheel::Filter filter;
        filter.advance(bad, 0.01f);
        require(std::isfinite(filter.advance(0, 0.01f)), "the filter kept a bad number");
        const float out = wheel::shaped(bad, {bad, bad, false});
        require(std::isfinite(out) && std::fabs(out) <= 1, "a bad setting got through");
    }
}
void device_force() {
    wheel::Filter filter;
    const float first = filter.advance(1, 0.005f);
    require(first > 0 && first < 0.25f, "the filter lets a step through");
    float value = first;
    for (int i = 0; i < 60; ++i) value = filter.advance(1, 0.005f);
    require(value > 0.99f && value <= 1, "the filter does not arrive");
    filter.reset();
    require(filter.advance(0, 0.005f) == 0, "a reset leaves a force");

    require(wheel::shaped(0, {1, 0.3f, false}) == 0, "no force became one");
    require(near(wheel::shaped(0.5f, {0.5f, 0, false}), 0.25f) && near(wheel::shaped(0.5f, {0.5f, 0, true}), -0.25f), "gain or direction");
    require(near(wheel::shaped(-0.1f, {1, 0.2f, false}), -0.28f) && wheel::shaped(1, {1, 0.2f, false}) == 1, "the least force");
    require(wheel::shaped(1, {0, 0.2f, false}) == 0, "no gain still pulls");
    float last = -2;
    for (int i = -100; i <= 100; ++i) {
        const float now = wheel::shaped(float(i) / 100, {0.8f, 0.1f, false});
        require(now >= last, "the force does not grow evenly");
        last = now;
    }
}
void axes() {
    const wheel::Axis steering{"", 0, 32767, -32768};
    require(wheel::steer(steering, -32768, 900, 900) == -1 && wheel::steer(steering, 32767, 900, 900) == 1 && near(wheel::steer(steering, 0, 900, 900), 0), "steering direction");
    require(near(wheel::steer(steering, 8192, 900, 450), 0.5f) && wheel::steer(steering, 20000, 900, 450) == 1, "rotation");
    require(near(wheel::steer(steering, 32767, 270, 540), 0.5f), "a wheel that turns less than asked");
    const wheel::Axis throttle{"", 2, 32767, -32768};
    require(wheel::pedal(throttle, 32767) == 0 && wheel::pedal(throttle, -32768) == 1 && near(wheel::pedal(throttle, 0), 0.5f) && wheel::pedal({}, 5) == 0, "pedal");

    wheel::Axis found;
    require(!wheel::found_axis(0, 3000, found, true) && wheel::found_axis(100, -15000, found, true) && found.low == 32767 && found.high == -32768, "learning to steer");
    require(!wheel::found_axis(32767, 20000, found, false) && wheel::found_axis(32767, 5000, found, false) && found.low == 32767 && found.high == -32768, "learning a pedal");
    require(wheel::found_axis(0, 30000, found, false) && found.low == 0 && found.high == 32767, "learning half an axis");
    require(wheel::usual_bindings(3).brake.index == 2 && wheel::usual_bindings(4).throttle.index == 2 && wheel::usual_bindings(1).throttle.index == -1, "usual layouts");
}
void files() {
    const auto file = std::filesystem::temp_directory_path() / "wdc-wheel-test.json";
    auto wanted = wheel::usual_bindings(4);
    wanted.brake = {"abc", 5, 0, 32767};
    wanted.buttons[3] = 7;
    wheel::Bindings read;
    require(wheel::save(file, wanted) && wheel::load(file, read) && read == wanted, "the layout did not survive its file");
    for (const char* text : {"", "{", "[]", "{\"steering\":5}", "{\"steering\":{\"device\":1}}"}) {
        std::ofstream(file) << text;
        require(!wheel::load(file, read) && read == wanted, "a broken file changed the layout");
    }
    std::filesystem::remove(file);
    require(!wheel::load(file, read), "no file is a layout");
}
}
int main() {
    try {
        aligning();
        bad_numbers();
        device_force();
        axes();
        files();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
    std::puts("steering wheel tests passed");
}
