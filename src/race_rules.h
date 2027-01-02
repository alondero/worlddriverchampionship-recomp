#pragma once
#include "game_assists.h"
#include "game_race_config.h"
#include "game_tuning.h"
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
    std::array<tuning::Setup, 2> setups; // of the players' cars
    int pace = 100;
    bool catch_up = true;
    race_config::Countdown countdown = race_config::Countdown::Full;
    bool wet = false;      // it rains: src/game_tires.cpp, src/game_car_forces.cpp
    bool own_plans = false; // of the two computer cars beside two players, which share one in the ROM
    bool operator==(const Rules&) const = default;
    bool stock() const { return *this == Rules{}; }
};

// Game thread. The race's rules, and the tuning of the cars that people may
// drive: the first two, or online all. A ghost has its own.
struct Race {
    Rules rules;
    assists::Tuning cars[8];
    tuning::Setup setups[8];    // a ghost has its own here too
    bool tuned = false;         // some car's is not the stock one
    race_config::Air air;       // src/game_scene_fog.cpp
    bool ghost = false;         // a recording drives the second car, from this countdown on
    bool ghost_wet = false;     // whether it rained when that recording was made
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
    if (offset % Car::bytes != 0 || number >= std::size(race.cars)) return nullptr;
    const gpr car = ADD32(physics, -Car::physics);
    if (MEM_W(Car::computer_drives, car) != 0 || race.cars[number].stock()) return nullptr;
    return &race.cars[number];
}
// The setup of the car whose physics record is at `physics`, or nothing for a
// stock one. Loader thread, while cars are put on the grid: nothing says yet who
// drives them, but only players' cars ever have one. Also the game thread, when a race restarts.
inline const tuning::Setup* setup(gpr physics) {
    using layout::Car;
    const uint32_t offset = uint32_t(physics) - Car::physics - globals::cars.address, number = offset / Car::bytes;
    if (offset % Car::bytes != 0 || number >= std::size(race.setups) || race.setups[number].stock()) return nullptr;
    return &race.setups[number];
}
// Whether the car whose physics record is at `physics` drives on a wet road: a
// ghost as in its own race. Game thread.
inline bool wet(gpr physics) {
    if (!race.ghost) return race.rules.wet;
    using layout::Car;
    return uint32_t(physics) - Car::physics - globals::cars.address == Car::bytes ? race.ghost_wet : race.rules.wet;
}
// What is left of a tire's grip on a wet road, and what the standing water holds a
// car back with: N for each (m/s)^2, about a fifth of the air's.
inline constexpr float wet_grip = 0.78f, water_drag = 0.1f;
// The computer's drivers aim at this share of their speed in the rain. Cornering
// speed goes with the root of the grip, 0.88; they also have straights.
inline constexpr float wet_pace = 0.9f;
inline float pace() { return float(race.rules.pace) * 0.01f * (race.rules.wet ? wet_pace : 1.0f); }
inline bool stock_pace() { return race.rules.pace == 100 && !race.rules.wet; }

// SDL thread: the choice for the next race.
void configure(const assists::Tuning& tuning);

// Game thread, while a race loads (src/game_race_load.cpp).
void reset();                                                     // stock, before anything else
// The players' car models, -1 for none, and the track.
struct Entry {
    std::array<int, 2> models{-1, -1};
    int track = -1;
};
void begin_recording(const Entry& entry = {});                    // the chosen rules
// An online race: what the host chose, and each driver's own aids and setup.
void begin_online(int pace, bool wet, const std::array<assists::Tuning, 8>& driving, const std::array<tuning::Setup, 8>& setups);
assists::Tuning configured();                                     // any thread: the last configure()
void begin_playback(const uint8_t* rdram, uint32_t recording, bool ghost); // those of the recording
// After a race's recording is closed: keeps its rules, unless they are stock.
void keep(const uint8_t* rdram, uint32_t recording);

// Where rules of recordings are kept between sessions. Main thread, before the
// game starts. A file that cannot be read is left alone and not replaced.
void open(const std::filesystem::path& file);

// Rules as the text that a file of a recording carries, empty for the stock ones,
// and the other way round. Text that is not such rules throws.
std::string to_text(const Rules& rules);
Rules from_text(const std::string& text);
// Game thread: a recording came from such a file, and is played with its rules.
void adopt(const uint8_t* rdram, uint32_t recording, const std::string& text);
// For the HUD and the results: what differs from the ROM, or nothing.
std::string describe(const Rules& rules);
}
