#pragma once
#include "librecomp/config.hpp"
namespace wdc::ui {
// Visible tabs, in the order create_settings adds them.
enum class SettingsTab { Graphics, Race, Driving, Controls, Cheats };
inline constexpr const char* graphics_page_id = "graphics-page";
// Called only before renderer startup or on the presentation thread.
void create_settings();
void create_driving_settings();
void refresh_settings();
// Graphics waits for Apply; the other tabs change at once. Controls is ignored.
void stage_defaults(SettingsTab tab);
// Opponent cars. The switch and every pick save and publish as they change.
recomp::config::Config& custom_grid_config();
// Read custom-grid.json, including files from before the switch existed.
bool load_custom_grid();
}
