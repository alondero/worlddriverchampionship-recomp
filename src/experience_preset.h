#pragma once
#include "graphics_config.h"
#include <filesystem>
#include <map>
#include <span>
#include <string>

// One choice for how much of the game is modern. Every setting that changes how
// the game looks or plays has a row in one table with its value in each preset;
// a new feature adds its row there. Anything else the player has is `Custom`,
// and the last such set is kept, so that a look at a preset loses nothing.
namespace wdc::presets {
enum class Preset { Authentic, Modern, Custom, Handheld };

inline constexpr const char* graphics_config = "graphics";          // keys of graphics.json
inline constexpr const char* driving_config = "driving-controls";   // options of driving-controls.json

// Switches are 0 or 1 and choices their number.
struct Entry {
    const char* config;
    const char* option;
    double authentic, modern;
};
std::span<const Entry> registry();
// What Handheld has other than Modern: less work for a small graphics chip and a
// battery. The screen's own shape is used, such as 16:10.
struct HandheldEntry { const char* option; double value; };
std::span<const HandheldEntry> handheld();
// Settings that no preset touches: they describe the player's screen, units or
// devices, not the game. Keys of graphics.json.
std::span<const char* const> personal_settings();

// The table's settings, "config/option" to value.
using Values = std::map<std::string, double>;
std::string key_of(const Entry& entry);
Values values(Preset preset);       // of any but Custom
Preset identify(const Values& current);
// The table's graphics settings in `settings`.
void read(const graphics::Settings& settings, Values& values);
void write(graphics::Settings& settings, const Values& values);

// The kept custom set, in experience-profile.json. A file that cannot be read,
// or an entry that is not a number, counts as missing.
Values load_custom(const std::filesystem::path& file);
bool save_custom(const std::filesystem::path& file, const Values& values);
}
