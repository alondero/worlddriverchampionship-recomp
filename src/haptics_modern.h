#pragma once
#include <array>
#include <cstdint>

// What a gamepad's motors do with Enhanced rumble, and what a wheel's motor
// does. The game thread makes it from the cars' physics after each step
// (src/haptics_telemetry.cpp), and the SDL thread sends it on. Host state only.
// Metres, seconds and radians.
namespace wdc::haptics {
enum class Mode { Original, Enhanced }; // the Rumble Pak's pulses; the motors below

// One player's car after a step.
struct Physics {
    float speed = 0;
    float engine = 0;                       // speed of the engine as a share of its limiter's
    float throttle = 0, brake = 0;          // 0 to 1
    std::array<float, 2> slide{};           // front and rear axle: 0 within the tires' grip, 1 sliding fully
    std::array<float, 4> compression{};     // of the springs
    std::array<float, 4> rough{};           // ground under each wheel, 0 smooth to 1 the roughest; 0 in the air
    std::array<float, 4> slip{};            // slip ratio: below 0 a wheel turns slower than the road
    float wall = 0;                         // closing speed of a hit
    float scrape = 0;                       // change of speed by another car
    int gear = 0;
    bool abs = false;                       // it held a wheel in this step
};
// Each 0 to 1: the heavy and the light motor, and those in the left and right trigger.
struct Motors {
    float low = 0, high = 0, left = 0, right = 0;
    bool operator==(const Motors&) const = default;
};
class Synth {
public:
    void reset() { *this = {}; }
    Motors advance(const Physics& now, float seconds);
private:
    bool begun_ = false;
    std::array<float, 4> compression_{};
    int gear_ = 0;
    float hit_ = 0, bump_ = 0, shift_ = 0, phase_ = 0;
    bool beat_ = false;
};

// What a wheel's motor does. `torque` is -1 to 1, to the left above 0.
struct Force { float torque = 0, spring = 0, damper = 0; };
struct Feedback {
    Motors motors;
    Force force;
    bool driving = false;                   // a person drives this car now
};
// A step's feedback for a port lasts this long, so a game that stops, or a race
// that ends, leaves no motor running.
inline constexpr uint64_t lease_ms = 150;
void publish(int port, const Feedback& feedback);   // game thread
void silence(int port);                             // any thread
Feedback read(int port);                            // any thread; nothing once the lease is over

// The bytes for SDL_GameControllerSendEffect that let a DualSense's triggers
// resist. `brake` is the left trigger's resistance and `slip` how much it or the
// right one shakes, 0 to 1 each. All 0 gives the triggers back.
std::array<uint8_t, 47> dualsense_triggers(float brake, float left_slip, float right_slip);
}
