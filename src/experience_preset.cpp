#include "experience_preset.h"
#include "log.h"
#include "json/json.hpp"
#include <cmath>
#include <cstring>
#include <fstream>

namespace wdc::presets {
namespace {
constexpr auto g = graphics_config, d = driving_config;
constexpr Entry table[] = {
    // Picture
    {g, "resolution", 1, graphics::dynamic_resolution},
    {g, "aspect", 0, 1},
    {g, "hud", 0, 1},
    {g, "rate", 0, -1},
    {g, "samples", 1, 4},
    {g, "filtering", 1, 1},
    {g, "anisotropic_filtering", 1, 16},
    {g, "texture_packs", 0, 1},
    {g, "precision", 0, 0},
    {g, "post_processing", 0, 1},
    {g, "full_car_detail", 0, 1},
    {g, "full_track_detail", 0, 1},
    {g, "draw_distance", 1, 2},
    {g, "renderer", 0, 0}, // the modern one is a choice of its own: it needs a faster card
    // Sound
    {g, "audio_engine", 0, 1},
    // Race panel
    {g, "hud_style", 0, 1},
    {g, "hud_radar", 1, 1},
    {g, "hud_delta", 1, 1},
    {g, "hud_telemetry_bars", 0, 1},
    // Cameras
    {g, "fov_offset", 0, 4},
    {g, "speed_fov", 0, 60},
    {g, "chase_distance", 100, 100},
    {g, "chase_height", 0, 0},
    {g, "chase_pitch", 0, 0},
    {g, "chase_stiffness", 100, 130},
    {g, "camera_sway", 0, 40},
    {g, "camera_shake", 0, 50},
    {g, "mirror", 0, 1},
    {g, "mirror_size", 1, 1},
    {g, "mirror_fov", 0, 0},
    {g, "mirror_detail", 0, 1},
    {g, "split_layout", 1, 0},
    {g, "split_detail", 0, 1},
    // Menus
    {g, "menu_speed", 0, 1},
    {g, "showroom", 0, 1},
    // Replays
    {g, "replay_director", 0, 1},
    // Races
    {g, "quick_race_laps", 0, 0},
    {g, "weather", 0, 0},
    {g, "rival_pace", 100, 100},
    {g, "catch_up", 1, 1},
    {g, "countdown", 0, 0},
    {g, "mirrored_course", 0, 0},
    // Driving
    {d, "handling", 0, 0},
    {d, "abs", 0, 1},
    {d, "traction_control", 0, 1},
    {d, "stability_control", 0, 1},
    {d, "steering_linearity", 1, 1.3},
    {d, "speed_sensitivity", 1, 1},
    {d, "haptics", 0, 1},
    {d, "throttle_mode", 0, 1},
    {d, "brake_mode", 0, 1},
};
constexpr HandheldEntry handheld_table[] = {
    {"resolution", graphics::dynamic_resolution},
    {"rate", 60},
    {"samples", 2},
    {"anisotropic_filtering", 8},
    {"post_processing", 0},
    {"full_track_detail", 0},
    {"draw_distance", 1},
    {"mirror_detail", 0},
};
constexpr const char* personal[] = {"fullscreen", "custom_rate", "hud_units", "performance_overlay",
    "modern_samples", "modern_shadows", "modern_occlusion", "modern_reflections",
    "dynamic_least", "dynamic_most", "dynamic_budget", "bloom_intensity", "tone_mapping",
    "motion_blur_strength", "color_grading", "sharpening", "vignette",
    "master_volume", "music_volume", "engine_volume", "effects_volume",
    "native_saves", "auto_ghost", "save_replays", "fast_results", "career_points"};
}

std::span<const Entry> registry() { return table; }
std::span<const char* const> personal_settings() { return personal; }
std::span<const HandheldEntry> handheld() { return handheld_table; }
std::string key_of(const Entry& entry) { return std::string(entry.config) + "/" + entry.option; }

Values values(Preset preset) {
    Values result;
    if (preset != Preset::Custom)
        for (const Entry& entry : table) result[key_of(entry)] = preset == Preset::Authentic ? entry.authentic : entry.modern;
    if (preset == Preset::Handheld)
        for (const auto& entry : handheld_table) result[std::string(graphics_config) + "/" + entry.option] = entry.value;
    return result;
}
Preset identify(const Values& current) {
    const auto matches = [&](Preset preset) {
        for (const auto& [key, value] : values(preset)) {
            const auto found = current.find(key);
            if (found == current.end() || std::fabs(found->second - value) > 1e-6) return false;
        }
        return true;
    };
    for (const Preset preset : {Preset::Authentic, Preset::Modern, Preset::Handheld}) if (matches(preset)) return preset;
    return Preset::Custom;
}

void read(const graphics::Settings& settings, Values& values) {
    const auto all = graphics::values(settings);
    for (const Entry& entry : table)
        if (!std::strcmp(entry.config, graphics_config)) values[key_of(entry)] = all.at(entry.option);
}
void write(graphics::Settings& settings, const Values& values) {
    for (const Entry& entry : table) {
        if (std::strcmp(entry.config, graphics_config)) continue;
        if (const auto found = values.find(key_of(entry)); found != values.end())
            graphics::set_value(settings, entry.option, found->second);
    }
    settings = graphics::normalize(settings);
}

Values load_custom(const std::filesystem::path& file) {
    Values result;
    std::ifstream in(file);
    if (!in) return result;
    const auto json = nlohmann::json::parse(in, nullptr, false);
    if (!json.is_object() || !json.contains("custom") || !json["custom"].is_object()) {
        wdc::log(wdc::LogLevel::Warn, "[wdc] the saved custom settings cannot be read\n");
        return result;
    }
    for (const Entry& entry : table) {
        const auto found = json["custom"].find(key_of(entry));
        if (found != json["custom"].end() && found->is_number() && std::isfinite(found->get<double>()))
            result[key_of(entry)] = found->get<double>();
    }
    return result;
}
bool save_custom(const std::filesystem::path& file, const Values& values) {
    auto temporary = file;
    temporary += ".tmp";
    {
        std::ofstream out(temporary, std::ios::trunc);
        out << nlohmann::json{{"version", 1}, {"custom", values}}.dump(2) << '\n';
        out.close();
        if (!out) return false;
    }
    std::error_code error;
    std::filesystem::rename(temporary, file, error);
    if (error) wdc::log(wdc::LogLevel::Error, "[wdc] could not save the custom settings: %s\n", error.message().c_str());
    return !error;
}
}
