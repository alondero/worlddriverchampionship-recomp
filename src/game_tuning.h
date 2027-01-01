#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <string>

// A player's setup of a car: how it differs from the ROM's. car_setup_dynamics
// (src/game_car_setup.cpp) applies it when a player's car is put on the grid. A
// race takes it over when it loads (src/race_rules.h), and a recording keeps it.
// SI units. Nothing here touches guest memory.
namespace wdc::tuning {
inline constexpr int models = 35, tracks = 10, gears = 7; // the tracks that have races

// Differences from the car's own values; 0 leaves it alone.
struct Setup {
    int front_spring = 0, rear_spring = 0, front_damper = 0, rear_damper = 0; // percent
    int ride_height = 0;                          // millimetres
    int front_downforce = 0, rear_downforce = 0;  // percent
    int final_drive = 0;                          // percent; more accelerates better, less goes faster
    std::array<int, gears> gear{};                // percent
    int brake_balance = 0;                        // percentage points to the front
    int brake_pressure = 0, steering_lock = 0;    // percent
    bool operator==(const Setup&) const = default;
    bool stock() const { return *this == Setup{}; }
};
// A setting's limits, and its key in files.
struct Setting {
    const char* id;
    int least, most;
    int Setup::* value;       // null for a gear
    int gear = -1;
    int& of(Setup& setup) const { return value ? setup.*value : setup.gear[std::size_t(gear)]; }
    int of(const Setup& setup) const { return value ? setup.*value : setup.gear[std::size_t(gear)]; }
};
std::span<const Setting> settings();
Setup normalize(Setup setup);

enum class Preset { Stock, Technical, Fast, Loose };
Setup preset(Preset preset);

// What a setup changes of a car, in the units of src/car_dynamics.h.
struct Car {
    std::array<float, 2> spring{}, damping{};     // front, rear
    std::array<float, 2> downforce{}, brake{};
    std::array<float, 2> wheel_height{};          // from the centre of mass, below 0
    float drag = 0, final_ratio = 0, steering_lock = 0;
    int gear_count = 0;
    std::array<float, gears> ratio{};
    std::array<float, gears - 1> shift{};         // rear wheel speed to leave each gear
};
// The car with the setup. Unchanged, bit for bit, where the setup is 0. Gears
// stay in order and are left at the engine speed at which the car left them.
// Downforce costs speed: a tenth of what it adds or takes off is drag.
Car apply(const Setup& setup, Car car);

inline constexpr float least_balance = 0.35f, most_balance = 0.75f;
// The front's share of the brakes, or of the downforce, 0 to 1.
float front_share(const std::array<float, 2>& axles);

struct Engine { float power = 0, speed = 0; };    // W, and where the engine has it in radians/second
struct Model { Car car; Engine engine; };
struct Summary {
    std::array<float, gears> top_speed{};         // m/s of each gear on asphalt without a slope, 0 without one
    float fastest = 0;
};
Summary summarize(const Car& car, const Engine& engine);
// The cars' own values, out of the verified USA cartridge (big-endian). Nothing for
// another image or model.
std::optional<Model> model(std::span<const uint8_t> rom, int number);

// The player's setups, kept in car-setups.json. Any thread. A file that cannot
// be read is put aside as car-setups.broken.json.
void open(const std::filesystem::path& data_dir);
inline constexpr int every_track = -1;
// For a race: the one for the track, or else the one for every track.
Setup setup_for(int model, int track);
// Exactly that one, if there is one.
std::optional<Setup> own_setup(int model, int track);
void set(int model, int track, const Setup& setup);
void forget(int model, int track);                // with every_track, all of the car's
void save();                                      // if something changed since

// The car the player raced last, for the settings to start with.
int last_model();
void raced(int model);
}
