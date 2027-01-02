#undef NDEBUG
#include "experience_preset.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>

using namespace wdc;
using presets::Preset;

namespace {
// A setting that a new feature adds must be put in the table or be named personal.
void covers_every_setting() {
    std::set<std::string> known;
    for (const auto& entry : presets::registry()) {
        assert(known.insert(presets::key_of(entry)).second);
        if (entry.config == std::string(presets::graphics_config)) assert(graphics::values({}).contains(entry.option));
    }
    for (const char* personal : presets::personal_settings()) assert(known.insert(std::string("graphics/") + personal).second);
    for (const auto& [key, value] : graphics::values({})) {
        if (!known.contains("graphics/" + key)) std::cerr << "no preset for " << key << '\n';
        assert(known.contains("graphics/" + key));
    }
}

void applies_and_identifies() {
    for (const Preset preset : {Preset::Authentic, Preset::Modern, Preset::Handheld}) {
        auto wanted = presets::values(preset);
        graphics::Settings settings;
        settings.fullscreen = true;
        settings.custom_rate = 75;
        presets::write(settings, wanted);
        assert(settings.fullscreen && settings.custom_rate == (preset == Preset::Handheld ? 60 : 75)); // else the player's own
        presets::read(settings, wanted);                            // nothing was clamped away
        assert(presets::identify(wanted) == preset);
        wanted["graphics/mirror_fov"] += 5;
        assert(presets::identify(wanted) == Preset::Custom);
    }
    auto missing = presets::values(Preset::Modern);
    missing.erase("graphics/hud");
    assert(presets::identify(missing) == Preset::Custom);
    assert(presets::values(Preset::Custom).empty());
}

// Authentic has to leave everything of the port that changes a race stock.
void authentic_is_stock() {
    graphics::Settings settings;
    presets::write(settings, presets::values(Preset::Modern));
    presets::write(settings, presets::values(Preset::Authentic));
    assert(settings.camera == camera::modern::Tuning{} && settings.race == race_config::Choices{});
    assert(settings.hud_style == graphics::HudStyle::Classic && settings.frame_rate == graphics::FrameRateMode::Original);
    assert(settings.aspect == 0 && settings.draw_distance == 1 && !settings.full_car_detail && !settings.full_track_detail);
}

// Handheld asks less of the machine than Modern, and plays the same.
void handheld_is_lighter() {
    auto modern = presets::values(Preset::Modern);
    const auto handheld = presets::values(Preset::Handheld);
    assert(modern.size() == handheld.size());               // only settings that the table has
    for (const auto& entry : presets::handheld()) {
        const std::string key = std::string("graphics/") + entry.option;
        assert(modern.at(key) == -1 || entry.value <= modern.at(key));
        modern.at(key) = entry.value;
    }
    assert(modern == handheld);
    graphics::Settings settings;
    presets::write(settings, handheld);
    assert(settings.frame_rate == graphics::FrameRateMode::Custom && settings.custom_rate == 60 && settings.aspect == 1);
}

void keeps_the_custom_set() {
    const auto file = std::filesystem::temp_directory_path() / "wdc-experience-test.json";
    std::filesystem::remove(file);
    assert(presets::load_custom(file).empty());
    auto values = presets::values(Preset::Modern);
    values["graphics/fov_offset"] = 11;
    assert(presets::save_custom(file, values) && presets::load_custom(file) == values);
    std::ofstream(file, std::ios::trunc) << R"({"version":1,"custom":{"graphics/fov_offset":"wide","graphics/hud":2,"other/thing":1}})";
    assert(presets::load_custom(file) == (presets::Values{{"graphics/hud", 2}}));
    std::ofstream(file, std::ios::trunc) << "[1,";
    assert(presets::load_custom(file).empty());
    std::filesystem::remove(file);
}
}

int main() {
    covers_every_setting();
    applies_and_identifies();
    authentic_is_stock();
    handheld_is_lighter();
    keeps_the_custom_set();
    std::cout << "experience preset tests passed\n";
}
