#pragma once
#include "wheel_ffb.h"
#include <SDL.h>
#include <array>
#include <filesystem>
#include <functional>
#include <string>

// Steering wheels and pedals: joysticks that SDL has no gamepad layout for.
// All of it belongs to the SDL main thread, under input::mutex().
namespace wdc::wheel_device {
void open(const std::filesystem::path& bindings);   // where they are kept
void close();                                       // before SDL_Quit
// Opens what was plugged in and drops what is gone. Cheap when nothing changed.
void rescan();
void devices_changed();                             // at the next rescan

// The joystick that steers, or -1. Any port may have it, like a gamepad.
SDL_JoystickID active();
bool has_force();
struct Controls {
    float steering = 0, throttle = 0, brake = 0;    // to the right above 0
    uint16_t buttons = 0;                           // of an N64 controller, with the hat as its D-pad
};
Controls read(float range, float rotation);
// To the left above 0. Nothing but zeros stops the motor.
void drive(const haptics::Force& force);
// Instead of the motor, for a check without a wheel.
inline std::function<void(const haptics::Force&)> force_sink;

// Learning the layout: the next axis or button that moves is taken. The settings
// page asks from its own thread, so these are safe anywhere and never wait for
// input::mutex(): the SDL thread answers in its next rescan.
inline constexpr int steering_role = 0, throttle_role = 1, brake_role = 2, first_button_role = 3; // then by wheel::Button
inline constexpr int roles = first_button_role + wheel::button_count;
struct Status {
    std::string wheel;                              // its name, empty without one
    bool force = false;                             // its motor can be used
    std::array<std::string, roles> bound;
    int learning = -1;                              // a role, or -1
};
Status status();
void learn(int role);                               // -1 stops
void reset_bindings();
bool is_learning();                                 // SDL thread
}
