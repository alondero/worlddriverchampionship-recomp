#pragma once
#include "experience_preset.h"
#include "librecomp/config.hpp"
namespace wdc::ui {
// Visible tabs, in the order create_settings adds them.
enum class SettingsTab { Graphics, View, Audio, Race, Online, Garage, Mods, Saves, Driving, Controls, Cheats };
inline constexpr const char* graphics_page_id = "graphics-page";
inline constexpr const char* race_page_id = "race-page";
inline constexpr const char* online_page_id = "online-page";
inline constexpr const char* saves_page_id = "saves-page";
// Called only before renderer startup or on the presentation thread.
void create_settings();
void create_driving_settings();
void refresh_settings();
// Authentic, Modern, Handheld or the player's own settings, see src/experience_preset.h.
// Takes effect at once on every tab and drops unapplied Graphics edits.
void choose_experience(presets::Preset preset);
presets::Preset current_experience();
// Graphics waits for Apply; the other tabs change at once. Controls is ignored.
void stage_defaults(SettingsTab tab);
// Opponent cars. The switch and every pick save and publish as they change.
recomp::config::Config& custom_grid_config();
// Read custom-grid.json, including files from before the switch existed.
bool load_custom_grid();
}
