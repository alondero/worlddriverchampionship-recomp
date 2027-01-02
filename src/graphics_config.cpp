#include "graphics_config.h"
#include "race_telemetry.h"
#include "replay_director.h"
#include "log.h"
#include "display_rate.h"
#include "game_visibility.h"
#include "game_framerate.h"
#include "game_laps.h"
#include "json/json.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <sstream>
#include <cstdio>
#include <fstream>
#include <mutex>
#include <stdexcept>
#include <type_traits>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace wdc::graphics {
namespace {
std::mutex mutex;
Settings current;
// Set by the SDL main thread while a command-line mode is active.
std::optional<bool> saved_fullscreen;
std::filesystem::path file;

void publish(const Settings& s) {
    visibility::configure(s.full_car_detail, s.full_track_detail, s.draw_distance);
    framerate::configure(s.frame_rate == FrameRateMode::Display ||
        (s.frame_rate == FrameRateMode::Custom && s.custom_rate > 30));
    laps::configure(s.quick_race_laps);
    split_screen::chosen.store(s.split_layout, std::memory_order_relaxed);
    visibility::split_detail.store(s.split_detail, std::memory_order_relaxed);
    camera::modern::configure(s.camera);
    race_config::configure(s.race);
    audio::configure(s.audio);
    saves::configure(s.saves);
    menu_modern::configure(s.menus);
    director::enabled.store(s.replay_director, std::memory_order_relaxed);
    telemetry::replaces_panel.store(s.hud_style != HudStyle::Classic, std::memory_order_relaxed);
}

// The settings of the HUD, the cameras, races and performance, by their keys in
// the file. Choices are stored as numbers.
template <typename Integer, typename Switch>
void each_setting(Settings& s, Integer integer, Switch on) {
    const auto choice = [&](const char* key, auto& value) {
        int number = int(value);
        integer(key, number);
        value = std::remove_reference_t<decltype(value)>(std::clamp(number, 0, 255));
    };
    integer("anisotropic_filtering", s.anisotropy);
    on("texture_packs", s.texture_packs);
    integer("dynamic_least", s.dynamic_least);
    integer("dynamic_most", s.dynamic_most);
    integer("dynamic_budget", s.dynamic_budget);
    choice("hud_style", s.hud_style);
    choice("hud_units", s.hud_units);
    on("hud_radar", s.hud_radar);
    on("hud_delta", s.hud_delta);
    on("hud_telemetry_bars", s.hud_telemetry_bars);
    choice("performance_overlay", s.performance_overlay);
    choice("renderer", s.renderer);
    integer("modern_samples", s.modern.samples);
    choice("modern_shadows", s.modern.shadows);
    on("modern_occlusion", s.modern.occlusion);
    on("modern_reflections", s.modern.reflections);
    integer("fov_offset", s.camera.fov_offset);
    integer("speed_fov", s.camera.speed_fov);
    integer("chase_distance", s.camera.chase_distance);
    integer("chase_height", s.camera.chase_height);
    integer("chase_pitch", s.camera.chase_pitch);
    integer("chase_stiffness", s.camera.chase_stiffness);
    integer("camera_sway", s.camera.sway);
    integer("camera_shake", s.camera.shake);
    choice("mirror", s.camera.mirror);
    choice("mirror_size", s.camera.mirror_size);
    integer("mirror_fov", s.camera.mirror_fov);
    on("mirror_detail", s.camera.mirror_detail);
    choice("split_layout", s.split_layout);
    on("split_detail", s.split_detail);
    integer("weather", s.race.weather);
    integer("rival_pace", s.race.pace);
    on("catch_up", s.race.catch_up);
    choice("countdown", s.race.countdown);
    on("mirrored_course", s.race.mirrored);
    choice("post_processing", s.post.preset);
    integer("bloom_intensity", s.post.bloom);
    choice("tone_mapping", s.post.tone_mapping);
    integer("motion_blur_strength", s.post.motion_blur);
    integer("color_grading", s.post.grading);
    integer("sharpening", s.post.sharpening);
    integer("vignette", s.post.vignette);
    choice("audio_engine", s.audio.engine);
    integer("master_volume", s.audio.master);
    integer("music_volume", s.audio.music);
    integer("engine_volume", s.audio.engines);
    integer("effects_volume", s.audio.effects);
    on("native_saves", s.saves.native);
    choice("auto_ghost", s.saves.auto_ghost);
    on("save_replays", s.saves.replays);
    on("fast_results", s.saves.fast_results);
    integer("career_points", s.saves.points);
    choice("menu_speed", s.menus.speed);
    on("showroom", s.menus.showroom);
    on("replay_director", s.replay_director);
}

// The older settings, for those who need all of them.
template <typename Integer, typename Switch>
void each_picture_setting(Settings& s, Integer integer, Switch on) {
    integer("resolution", s.resolution);
    integer("aspect", s.aspect);
    integer("hud", s.hud);
    integer("samples", s.samples);
    integer("filtering", s.filtering);
    integer("precision", s.precision);
    on("fullscreen", s.fullscreen);
    on("full_car_detail", s.full_car_detail);
    on("full_track_detail", s.full_track_detail);
    integer("draw_distance", s.draw_distance);
    integer("quick_race_laps", s.quick_race_laps);
}
double stored_rate(const Settings& s) {
    return s.frame_rate == FrameRateMode::Display ? -1 : s.frame_rate == FrameRateMode::Custom ? s.custom_rate : 0;
}

// recomplauncher.json can only give its values as text, so a launcher may store
// "4" or "true" here. Every setting is a number or a switch; read those as such
// and leave other text for the checks in load to refuse.
void unquote_values(nlohmann::json& settings) {
    for (auto& value : settings) {
        if (!value.is_string()) continue;
        auto parsed = nlohmann::json::parse(value.get<std::string>(), nullptr, false);
        if (parsed.is_number() || parsed.is_boolean()) value = std::move(parsed);
    }
}
}
Settings normalize(Settings s) {
    if (s.draw_distance != visibility::unlimited_draw_distance)
        s.draw_distance = std::clamp(s.draw_distance, 1, 8);
    s.resolution = std::clamp(s.resolution, dynamic_resolution, 8);
    s.dynamic_least = std::clamp(s.dynamic_least, 1, 8);
    s.dynamic_most = std::clamp(s.dynamic_most, s.dynamic_least, 8);
    s.dynamic_budget = std::clamp(s.dynamic_budget, 50, 95);
    if (s.hud_style < HudStyle::Classic || s.hud_style > HudStyle::Minimal) s.hud_style = HudStyle::Classic;
    if (s.hud_units < HudUnits::Game || s.hud_units > HudUnits::Imperial) s.hud_units = HudUnits::Game;
    if (s.performance_overlay < PerformanceOverlay::Off || s.performance_overlay > PerformanceOverlay::Detailed)
        s.performance_overlay = PerformanceOverlay::Off;
    if (s.renderer < Renderer::Classic || s.renderer > Renderer::Modern) s.renderer = Renderer::Classic;
    if (s.modern.samples != 1 && s.modern.samples != 2 && s.modern.samples != 4 && s.modern.samples != 8) s.modern.samples = render3d::Choices{}.samples;
    if (s.modern.shadows < render3d::Shadows::Off || s.modern.shadows > render3d::Shadows::High) s.modern.shadows = render3d::Choices{}.shadows;
    s.camera = camera::modern::normalize(s.camera);
    s.race = race_config::normalize(s.race);
    s.post = postfx::normalize(s.post);
    s.audio = audio::normalize(s.audio);
    s.saves = saves::normalize(s.saves);
    s.menus = menu_modern::normalize(s.menus);
    if (s.split_layout < split_screen::Layout::Auto || s.split_layout > split_screen::Layout::SideBySide) s.split_layout = split_screen::Layout::Auto;
    if (s.aspect < 0 || s.aspect > 1) s.aspect = 1;
    if (s.hud < 0 || s.hud > 2) s.hud = 1;
    if (s.frame_rate < FrameRateMode::Original || s.frame_rate > FrameRateMode::Custom) s.frame_rate = Settings{}.frame_rate;
    const bool valid_rate = std::isfinite(s.custom_rate) && s.custom_rate >= 30 &&
        s.custom_rate <= render::DisplayRate::max_hz;
    if (!valid_rate) {
        s.custom_rate = 60;
        if (s.frame_rate == FrameRateMode::Custom) s.frame_rate = Settings{}.frame_rate;
    } else {
        s.custom_rate = std::round(s.custom_rate * 1000) / 1000;
    }
    if (s.samples != 1 && s.samples != 2 && s.samples != 4 && s.samples != 8) s.samples = 1;
    s.anisotropy = s.anisotropy < 2 ? 1 : std::bit_floor(unsigned(std::min(s.anisotropy, 16)));
    if (s.filtering < 0 || s.filtering > 2) s.filtering = 1;
    if (s.precision < 0 || s.precision > 2) s.precision = 0;
    if (!laps::supported(s.quick_race_laps)) s.quick_race_laps = 0;
    return s;
}
Settings snapshot() {
    std::lock_guard lock(mutex);
    return current;
}
bool windowed_with_saved_fullscreen() {
    std::lock_guard lock(mutex);
    return !current.fullscreen && saved_fullscreen.value_or(false);
}
void load(const std::filesystem::path& path, std::optional<bool> initial_fullscreen) {
    file = path;
    Settings s;
    try {
        std::ifstream in(file);
        if (in) {
            auto j = nlohmann::json::parse(in);
            if (j.is_object()) unquote_values(j);
            if (!j.is_object() || (j.value("version", 1) != 1 && j.value("version", 1) != 2))
                throw std::runtime_error("unsupported graphics settings format");
            auto integer = [&](const char* key, int& value) {
                if (j.contains(key)) {
                    if (!j.at(key).is_number_integer()) throw std::runtime_error(key);
                    if (j.at(key).is_number_unsigned() && j.at(key).get<uint64_t>() > 10000)
                        throw std::runtime_error(key);
                    const auto number = j.at(key).get<int64_t>();
                    if (number < -10000 || number > 10000) throw std::runtime_error(key);
                    value = int(number);
                }
            };
            integer("resolution", s.resolution); integer("aspect", s.aspect);
            integer("hud", s.hud);
            double file_rate = 0; // a file without a rate is from a player that had 30 fps
            if (j.contains("rate")) {
                if (!j.at("rate").is_number()) throw std::runtime_error("rate");
                file_rate = j.at("rate").get<double>();
            }
            double inactive_custom_rate = 60;
            if (j.contains("custom_rate")) {
                if (!j.at("custom_rate").is_number()) throw std::runtime_error("custom_rate");
                inactive_custom_rate = j.at("custom_rate").get<double>();
            }
            integer("samples", s.samples);
            integer("filtering", s.filtering); integer("precision", s.precision);
            s.fullscreen = j.value("fullscreen", false);
            s.full_car_detail = j.value("full_car_detail", false);
            s.full_track_detail = j.value("full_track_detail", false);
            integer("draw_distance", s.draw_distance);
            integer("quick_race_laps", s.quick_race_laps);
            each_setting(s, integer, [&](const char* key, bool& value) { value = j.value(key, value); });
            // Version 1 forcibly disabled widescreen, including saved 0 values.
            // Upgrade those preferences to the working camera-aware default.
            if (j.value("version", 1) == 1) s.aspect = 1;

            // Older players had two switches beside "rate". Without either it only
            // repeated pictures; now it draws them. native_60fps was a way of its
            // own to draw 60, which interpolate_races took the place of.
            if (file_rate != 0 && file_rate != -1 &&
                (!std::isfinite(file_rate) || file_rate < 30 || file_rate > render::DisplayRate::max_hz))
                file_rate = -1; // the default
            const bool native_60 = j.value("native_60fps", false) &&
                (file_rate == 0 || !j.value("interpolate_races", false));
            s.frame_rate = native_60 ? FrameRateMode::Custom : file_rate == -1 ? FrameRateMode::Display :
                file_rate != 0 ? FrameRateMode::Custom : FrameRateMode::Original;
            s.custom_rate = native_60 ? 60 : file_rate > 0 ? file_rate : inactive_custom_rate;
        } else if (std::filesystem::exists(file)) {
            throw std::runtime_error("cannot read settings");
        }
        s = normalize(s);
    } catch (const std::exception& e) {
        wdc::log(wdc::LogLevel::Warn, "[wdc] graphics settings: %s; using defaults\n", e.what());
        s = Settings{};
    }
    std::lock_guard lock(mutex);
    saved_fullscreen.reset();
    if (initial_fullscreen.has_value()) {
        saved_fullscreen = s.fullscreen;
        s.fullscreen = *initial_fullscreen;
    }
    current = s;
    publish(s);
}
void fallback_to_windowed() {
    auto fallback = snapshot();
    fallback.fullscreen = false;
    if (saved_fullscreen.has_value()) {
        std::lock_guard lock(mutex);
        current = fallback;
    } else {
        apply(fallback);
    }
}
std::string settings_json(const Settings& s) {
    nlohmann::json j = {{"version", 2}, {"resolution", s.resolution},
        {"aspect", s.aspect}, {"samples", s.samples},
        {"filtering", s.filtering}, {"precision", s.precision}, {"fullscreen", s.fullscreen},
        {"hud", s.hud},
        {"full_car_detail", s.full_car_detail}, {"full_track_detail", s.full_track_detail},
        {"draw_distance", s.draw_distance}, {"quick_race_laps", s.quick_race_laps},
        {"custom_rate", s.custom_rate}};
    Settings copy = s;
    each_setting(copy, [&](const char* key, int& value) { j[key] = value; }, [&](const char* key, bool& value) { j[key] = value; });
    const double rate = stored_rate(s);
    j["rate"] = rate == std::trunc(rate) ? nlohmann::json(int(rate)) : nlohmann::json(rate);
    return j.dump(2);
}
std::map<std::string, double> values(const Settings& settings) {
    std::map<std::string, double> all{{"rate", stored_rate(settings)}, {"custom_rate", settings.custom_rate}};
    Settings copy = settings;
    const auto read = [&](const char* key, auto& value) { all[key] = double(value); };
    each_picture_setting(copy, read, read);
    each_setting(copy, read, read);
    return all;
}
void set_value(Settings& s, const std::string& key, double value) {
    if (!std::isfinite(value)) return;
    if (key == "custom_rate") {
        s.custom_rate = value;
    } else if (key == "rate") {
        s.frame_rate = value < 0 ? FrameRateMode::Display : value > 0 ? FrameRateMode::Custom : FrameRateMode::Original;
        if (value > 0) s.custom_rate = value;
    }
    const auto integer = [&](const char* name, int& to) { if (key == name) to = int(std::lround(std::clamp(value, -10000.0, 10000.0))); };
    const auto on = [&](const char* name, bool& to) { if (key == name) to = value != 0; };
    each_picture_setting(s, integer, on);
    each_setting(s, integer, on);
}
bool apply(Settings s, bool reset_window_mode) {
    s = normalize(s);
    {
        std::lock_guard lock(mutex);
        if (current.fullscreen != s.fullscreen || reset_window_mode) saved_fullscreen.reset();
        current = s;
    }
    publish(s);
    try {
        if (file.empty()) throw std::runtime_error("settings path is not configured");
        s.fullscreen = saved_fullscreen.value_or(s.fullscreen);
        auto temporary = file;
        temporary += ".tmp";
        std::ofstream out(temporary, std::ios::trunc);
        out << settings_json(s) << '\n';
        out.close();
        if (!out) throw std::runtime_error("cannot write settings");
        // Replace only after a complete write, keeping the previous file on failure.
#ifdef _WIN32
        if (!MoveFileExW(temporary.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            throw std::runtime_error("cannot replace settings");
#else
        std::filesystem::rename(temporary, file);
#endif
        return true;
    } catch (const std::exception& e) {
        wdc::log(wdc::LogLevel::Error, "[wdc] could not save graphics settings: %s\n", e.what());
        return false;
    }
}
Settings cycle_frame_rate(Settings settings) {
    settings.frame_rate = FrameRateMode((int(settings.frame_rate) + 1) % 3);
    return settings;
}
std::string describe(const Settings& s) {
    std::ostringstream rate;
    switch (s.frame_rate) {
    case FrameRateMode::Original: rate << "30 fps"; break;
    case FrameRateMode::Display: rate << "Screen's frame rate"; break;
    case FrameRateMode::Custom: rate << s.custom_rate << " fps"; break;
    }
    return (s.resolution == dynamic_resolution ? "Dynamic resolution" : s.resolution ? std::to_string(s.resolution) + "x" : "Auto resolution") +
        (s.aspect == 0 ? " | 4:3" : " | Window aspect") +
        " | " + rate.str() +
        " | AA " + std::to_string(s.samples) + "x";
}
}
