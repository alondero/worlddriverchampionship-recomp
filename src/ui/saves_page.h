#pragma once
#include "ghost_format.h"
#include "settings_page.h"
#include <filesystem>
#include <functional>
#include <string>

// The Saves tab: drivers, ghosts and replays of src/native_saves.h. Presentation thread.
namespace wdc::ui {
// What the lists do with the running game; src/game_native_saves.h. Set before
// the first picture. Any may be empty, as in tests.
struct SavesActions {
    std::function<std::string()> active_profile, waiting_profile;
    std::function<void(const std::string&)> continue_profile;
    std::function<std::string(ghosts::Kind, const std::string&, bool watch)> play; // what is wrong, or nothing
    std::function<void()> leave_settings;   // back to the game
    std::filesystem::path controller_pak;
    std::function<void(const std::filesystem::path&)> open_folder;
};
inline SavesActions saves_actions;
// `config` holds the options that are kept in graphics.json.
// Main thread. Takes files that were dropped on the window; the page says how it went.
std::string import_races(const std::vector<std::filesystem::path>& files);
PageLayout saves_page(recomp::config::Config& config);
void close_saves();
}
