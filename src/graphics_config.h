#pragma once
#include "audio_config.h"
#include "game_camera_modern.h"
#include "game_menu_modern.h"
#include "game_race_config.h"
#include "game_split_screen.h"
#include "postfx_config.h"
#include "render3d_config.h"
#include "saves_config.h"
#include <filesystem>
#include <map>
#include <optional>
#include <string>

namespace wdc::graphics {
// How many pictures a second. A race takes 30 steps a second at each of them.
enum class FrameRateMode {
    Original, // the console's 30 at most
    Display,  // as many as the screen shows
    Custom,   // custom_rate
};

inline constexpr int dynamic_resolution = -1; // of Settings::resolution
// The race panel: the ROM's, the port's, or the port's with speed and gear only.
enum class HudStyle { Classic, Modern, Minimal };
enum class HudUnits { Game, Metric, Imperial }; // Game: as the ROM's own options say
enum class Renderer { Classic, Modern }; // who draws races: BOSS and RT64, or src/render3d.h
enum class PerformanceOverlay { Off, Compact, Detailed };

// Host-owned values. custom_rate is remembered while another mode is chosen.
struct Settings {
    int resolution = 0; // 0: automatic window integer scale; 1..8: native multiplier; -1: dynamic
    int aspect = 1; // 0: Original 4:3; 1: wider camera matching the window
    FrameRateMode frame_rate = FrameRateMode::Display;
    double custom_rate = 60;
    int samples = 1; // 1, 2, 4, 8
    int filtering = 1; // nearest, linear, pixel scaling (presentation filter)
    int precision = 0; // automatic, standard, high
    int anisotropy = 16; // texture samples along a slanted surface: 1 (off), 2, 4, 8, 16
    bool texture_packs = true; // use the packs that src/texture_packs.h lists
    bool fullscreen = false;
    int hud = 1; // 0: original; 1: clamp edge travel to 16:9; 2: full width
    split_screen::Layout split_layout = split_screen::Layout::Auto; // of two players
    bool split_detail = true; // tire marks, smoke and full models in both views
    bool full_car_detail = false;
    bool full_track_detail = false;
    int draw_distance = 1; // 1..8: far plane/section scale; 16: bounded Unlimited mode
    int quick_race_laps = 0; // 0: course default; else 1..10, 15, or 20. Next Arcade or Time Attack.
    // The dynamic resolution's bounds, native multipliers, and the share of a
    // picture's time that the GPU may take before it falls, percent.
    int dynamic_least = 1, dynamic_most = 4, dynamic_budget = 85;
    HudStyle hud_style = HudStyle::Classic;
    HudUnits hud_units = HudUnits::Game;
    bool hud_radar = true, hud_delta = true, hud_telemetry_bars = false; // of the modern HUD
    PerformanceOverlay performance_overlay = PerformanceOverlay::Off;
    Renderer renderer = Renderer::Classic;
    render3d::Choices modern;
    camera::modern::Tuning camera;
    race_config::Choices race;
    postfx::Choices post; // picture effects
    audio::Choices audio; // volumes, and who mixes
    saves::Choices saves; // saves, results and career points
    bool replay_director = true; // speeds, any moment and any car in replays
    menu_modern::Choices menus; // their speed, and the view of a car
    bool operator==(const Settings&) const = default;
};
Settings normalize(Settings settings);
// Load/save on SDL main thread. Renderer takes a locked copy at a frame boundary.
// Invalid files are preserved and defaults used; later explicit changes may save.
// Load selects the save path; apply without one fails before staging any write.
void load(const std::filesystem::path& path, std::optional<bool> initial_fullscreen = std::nullopt);
Settings snapshot();
bool windowed_with_saved_fullscreen();
void fallback_to_windowed();
bool apply(Settings settings, bool reset_window_mode = false); // publishes even if saving fails
std::string settings_json(const Settings& settings);
// Every setting by its key in the file: switches are 0 or 1, choices their
// number, and "rate" as the file stores it. A key that is not one is ignored.
std::map<std::string, double> values(const Settings& settings);
void set_value(Settings& settings, const std::string& key, double value); // not normalized
std::string describe(const Settings& settings);
Settings cycle_frame_rate(Settings settings);
}
