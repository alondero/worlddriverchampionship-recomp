#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>

// How a race is set up beyond the menus: its weather, its opponents, its start
// and which way round the course lies. Stock values are the ROM's.
namespace wdc::race_config {
inline constexpr int weathers = 6, course_weather = 0; // 1 to 6: a record of the ROM's table, plus one
inline constexpr int rain_by_day = 7, rain_by_night = 8;  // the ROM's day and night, and this port's rain
inline constexpr bool rains(int weather) { return weather == rain_by_day || weather == rain_by_night; }
inline constexpr int least_pace = 70, most_pace = 130, pace_step = 5;
enum class Countdown : uint8_t { Full, Short, Instant };

struct Choices {
    int weather = course_weather;
    int pace = 100;                 // percent, of the computer drivers
    bool catch_up = true;           // the ROM's drivers wait for a player far behind and hurry after one ahead
    Countdown countdown = Countdown::Full;
    bool mirrored = false;          // Quick Races
    bool operator==(const Choices&) const = default;
};
inline Choices normalize(Choices c) {
    if (c.weather < 0 || c.weather > rain_by_night) c.weather = course_weather;
    c.pace = std::clamp((c.pace + pace_step / 2) / pace_step * pace_step, least_pace, most_pace);
    if (c.countdown > Countdown::Instant) c.countdown = Countdown::Full;
    return c;
}

// The clock a race's start begins with, seconds. The cars go when it falls below 1.
inline float countdown_seconds(Countdown countdown) {
    return countdown == Countdown::Instant ? 1.0f : countdown == Countdown::Short ? 4.0f : 7.0f;
}

// SDL thread: publishes the choices. A race takes pace, catching up and countdown
// when it loads (src/race_rules.h); weather and the mirrored course when its
// scene or setup is made.
void configure(Choices choices);
Choices chosen();

// The weather a race loads with, game thread. `authored` is the course's own,
// 0 to 5. Scenes without a race keep it.
int32_t weather(int32_t authored, int32_t race_kind);
// The same for one value of Choices::weather.
inline int32_t weather_of(int32_t authored, int choice) {
    constexpr int32_t day = 0, night = 2;
    return choice == course_weather ? authored : choice == rain_by_day ? day : choice == rain_by_night ? night : choice - 1;
}

// What the port adds to a course's picture when a race has another weather than
// the course was made for. The ROM's weather only turns lamps, the sun and the
// course's own fog map on; the daylight is painted into the course. So the
// fog's color and its table (src/game_scene_fog.cpp), which also reach the sky
// and the cars, bring the night, the morning haze and a fog without a map.
struct Air {
    bool night = false, morning = false, fog = false, rain = false;
    bool dark = false;              // it is night, also where the course was painted for it
    bool any() const { return night || morning || fog || rain; }
    bool operator==(const Air&) const = default;
};
// Weather numbers: day, night and morning, each followed by the same with fog.
inline Air air(int32_t authored, int32_t used, bool rain = false) {
    const int32_t time = used >> 1;
    if (authored == used || used < 0 || used >= weathers) return {.rain = rain, .dark = time == 1};
    const bool other_time = time != authored >> 1;
    return {other_time && time == 1, other_time && time == 2, (used & 1) != 0, rain, time == 1};
}
struct Tint { uint8_t red, green, blue; };
inline Tint air_color(const Air& a) {
    if (a.night) return a.fog ? Tint{20, 25, 40} : Tint{7, 10, 24};
    if (a.rain) return a.dark ? Tint{20, 25, 40} : Tint{118, 126, 136};
    if (a.morning) return a.fog ? Tint{206, 178, 160} : Tint{214, 158, 118};
    return {172, 180, 188};
}
// How much of that color covers what is this many metres away, 0 to 255. The
// night is thinnest around the car, where its lamps reach.
inline uint8_t air_amount(const Air& a, float metres) {
    const auto rises = [&](float low, float high, float distance) { return low + (high - low) * (1.0f - std::exp(-metres / distance)); };
    const float light = a.night ? rises(0.26f, 0.86f, 55.0f) : a.morning ? rises(0.06f, 0.34f, 220.0f) : 0.0f;
    const float fog = a.fog ? rises(0.0f, 0.96f, 170.0f) : 0.0f;
    const float rain = a.rain ? rises(a.dark ? 0.0f : 0.14f, 0.8f, 260.0f) : 0.0f;
    return uint8_t(std::lround(255.0f * (1.0f - (1.0f - light) * (1.0f - fog) * (1.0f - rain))));
}
// career_setup_quick_race (src/game_race_setup.cpp), game thread.
bool mirrored_quick_race();

// Restart without the pause menu. SDL thread asks; the game thread takes the
// request once (src/game_pause_menu.cpp), and a new race drops an old one.
void request_restart();
bool take_restart_request();
}
