#pragma once
#include "audio_mixer_modern.h"
#include <algorithm>
#include <array>
#include <cmath>

// How a listener hears a sound in space. The rules are the ROM's
// (docs/reference/audio.md, "Sounds in space"), so a race keeps its balance;
// the sides and the Doppler shift have no steps.
namespace wdc::audio {
using Point3 = std::array<float, 3>; // world metres
struct Listener {
    Point3 position{}, moved{}, left{}; // `moved` since the last sample; `left` a unit vector
    bool cut = false;               // it jumped
    bool in_car = false;            // everything but the own car is a quarter quieter
    bool stereo = true;
};
struct Source {
    Point3 position{}, moved{};
    float volume = 0;               // 1 is full
    float range = 100;              // metres
    bool own = false;               // the listener's car
    bool shifts = true;             // with Doppler
};
struct Heard { float left = 0, right = 0, doppler = 1; bool audible = false; };

inline constexpr float speed_of_sound = 343.0f;

// `seconds` is the time between two samples of the positions.
inline Heard hear(const Listener& listener, const Source& source, float seconds) {
    const auto dot = [](const Point3& a, const Point3& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
    Point3 towards{};
    for (size_t i = 0; i < 3; ++i) towards[i] = source.position[i] - listener.position[i];
    const float distance = std::sqrt(dot(towards, towards));
    Heard heard;
    if (!(distance <= source.range)) return heard;
    heard.audible = true;
    for (float& axis : towards) axis = distance > 0 ? axis / distance : 0;
    float loud = source.volume * (1 - distance * distance / (source.range * source.range));
    if (listener.in_car && !source.own) loud *= 0.75f;
    // What is close is heard on both sides, and no side is ever quite silent.
    constexpr float one_sided = 0.85f, close = 4.0f;
    const float side = listener.stereo ? std::clamp(dot(listener.left, towards), -1.0f, 1.0f) * one_sided * std::min(distance / close, 1.0f) : 0;
    heard.left = std::min(loud * (1 + side), 1.0f);
    heard.right = std::min(loud * (1 - side), 1.0f);
    if (source.shifts && !listener.cut && seconds > 0) {
        const float source_speed = -dot(source.moved, towards) / seconds, own_speed = dot(listener.moved, towards) / seconds;
        const float below = 1 - source_speed / speed_of_sound;
        heard.doppler = below > 0.1f ? std::clamp((1 + own_speed / speed_of_sound) / below, 0.1875f, 3.0f) : 3.0f;
    }
    return heard;
}
}
