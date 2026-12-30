#pragma once
#include <algorithm>
#include <atomic>
#include <cstdint>

// How a race is set up beyond the menus: its weather, its opponents, its start
// and which way round the course lies. Stock values are the ROM's.
namespace wdc::race_config {
inline constexpr int weathers = 6, course_weather = 0; // 1 to 6: a record of the ROM's table, plus one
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
    if (c.weather < 0 || c.weather > weathers) c.weather = course_weather;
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
// career_setup_quick_race (src/game_race_setup.cpp), game thread.
bool mirrored_quick_race();

// Restart without the pause menu. SDL thread asks; the game thread takes the
// request once (src/game_pause_menu.cpp), and a new race drops an old one.
void request_restart();
bool take_restart_request();
}
