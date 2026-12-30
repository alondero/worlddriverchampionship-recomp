#pragma once
#include "game_assists.h"
#include "game_race_config.h"
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <string>

// What decides how a race goes and is not in the ROM's own race setup. The
// settings may change at any time; a race latches them while it loads. A
// recording holds only the pads' values, so its rules are kept beside it and
// used again when it is played: a replay or a ghost follows the race it was
// made in, whatever is chosen now. A recording without rules, such as those in
// the ROM, plays with the stock ones.
namespace wdc::race_rules {
struct Rules {
    assists::Tuning driving;
    int pace = 100;
    bool catch_up = true;
    race_config::Countdown countdown = race_config::Countdown::Full;
    bool operator==(const Rules&) const = default;
    bool stock() const { return *this == Rules{}; }
};

// Game thread. The race's rules, and the tuning of its first two cars: a ghost
// has its own.
struct Race {
    Rules rules;
    assists::Tuning cars[2];
    bool tuned = false;         // some car's is not the stock one
    bool repair_fog = false;    // src/game_scene_fog.cpp
    race_config::Air air;       // src/game_scene_fog.cpp
    bool ghost = false;         // a recording drives the second car, from this countdown on
    race_config::Countdown ghost_countdown = race_config::Countdown::Full;
};
inline Race race;
// Whether ABS or traction control held a wheel of the first car in its last
// sample. Written by the game thread, read by the HUD.
inline std::atomic<bool> abs_active{}, traction_active{};

// The tuning of the car whose physics record is at `physics`, or nothing for a
// stock one. A computer's car always has the ROM's handling. Game thread.
inline const assists::Tuning* tuning(uint8_t* rdram, gpr physics) {
    if (!race.tuned) return nullptr;
    using layout::Car;
    const uint32_t offset = uint32_t(physics) - Car::physics - globals::cars.address, number = offset / Car::bytes;
    if (offset % Car::bytes != 0 || number >= 2) return nullptr;
    const gpr car = ADD32(physics, -Car::physics);
    if (MEM_W(Car::computer_drives, car) != 0 || race.cars[number].stock()) return nullptr;
    return &race.cars[number];
}
inline float pace() { return float(race.rules.pace) * 0.01f; }

// SDL thread: the choice for the next race.
void configure(const assists::Tuning& tuning);

// Game thread, while a race loads (src/game_race_load.cpp).
void reset();                                                     // stock, before anything else
void begin_recording();                                           // the chosen rules
void begin_playback(const uint8_t* rdram, uint32_t recording, bool ghost); // those of the recording
// After a race's recording is closed: keeps its rules, unless they are stock.
void keep(const uint8_t* rdram, uint32_t recording);

// Where rules of recordings are kept between sessions. Main thread, before the
// game starts. A file that cannot be read is left alone and not replaced.
void open(const std::filesystem::path& file);

// For the HUD and the results: what differs from the ROM, or nothing.
std::string describe(const Rules& rules);
}
