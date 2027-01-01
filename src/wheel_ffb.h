#pragma once
#include "haptics_modern.h"
#include <array>
#include <cstdint>
#include <filesystem>
#include <string>

// A steering wheel: what its motor does, and what its axes and buttons mean.
// No guest memory and no SDL.
namespace wdc::wheel {
// The front tires' forces in the last physics step, kept by tire_force
// (src/game_tires.cpp) for each car. Game thread only.
struct FrontAxle {
    std::array<float, 2> lateral{};     // N, to the left
    std::array<float, 2> available{};   // N, the most that the load and the ground allow
    std::array<float, 2> demand{};      // 1 asks for all of it, 3 slides
};
inline std::array<FrontAxle, 8> front_axles{};

struct Steering {
    FrontAxle tires;
    float angle = 0;                    // of the front wheels, radians to the left
    float speed = 0;                    // m/s
    float jolt = 0;                     // what the road does to the front wheels, to the left, -1 to 1
};
// Self-aligning torque: the tires' side forces act behind the steering axis, so
// they turn the wheels straight. The distance shrinks as the tires begin to
// slide, and the steering goes light. -1 to 1, to the left above 0. None at a
// standstill, where it would swing by itself.
float aligning_torque(const Steering& steering);
haptics::Force force_for(const Steering& steering);

// What the device gets for a force: smoothed, so it cannot swing up and down with
// each step, then the player's choices.
struct Tuning {
    float gain = 0.7f;                  // 0 to 1
    float least = 0;                    // the weakest force that turns the motor, 0 to 0.3
    bool reversed = false;
};
class Filter {
public:
    void reset() { value_ = 0; }
    float advance(float target, float seconds);
private:
    float value_ = 0;
};
float shaped(float torque, const Tuning& tuning);

// An axis of a device: `low` is where a pedal is free, or the wheel's furthest
// right; `high` a pedal pressed fully, or its furthest left. Raw SDL values.
struct Axis {
    std::string device;                 // GUID; empty for the wheel itself
    int index = -1;                     // -1 for none
    int low = 0, high = 0;
    bool operator==(const Axis&) const = default;
};
float pedal(const Axis& axis, int raw);                     // 0 to 1
// -1 to 1, to the right above 0. `range` is how far the wheel turns from stop to
// stop, and `rotation` how far it must for full lock both ways, in degrees.
float steer(const Axis& axis, int raw, float range, float rotation);

enum Button { A, B, Start, Z, R, L, button_count };
inline constexpr std::array<uint16_t, button_count> button_bits{0x8000, 0x4000, 0x1000, 0x2000, 0x10, 0x20};
struct Bindings {
    Axis steering, throttle, brake;
    std::array<int, button_count> buttons{0, 1, 9, -1, 4, 5}; // of the wheel, -1 for none
    bool operator==(const Bindings&) const = default;
};
// For a wheel that nobody has set up: the layout of most wheels, by the number of axes.
Bindings usual_bindings(int axes);
// wheel.json in the data folder. Nothing in it is an error: a bad file gives the usual layout.
bool load(const std::filesystem::path& file, Bindings& bindings);
bool save(const std::filesystem::path& file, const Bindings& bindings);

// Finds the axis that someone moves, from where all were at first.
// `left_or_pressed` is the direction they were asked for.
bool found_axis(int first, int now, Axis& axis, bool centered);
}
