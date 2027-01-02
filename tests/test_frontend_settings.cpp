#include "game_cheats.h"
#include "game_grid.h"
#include "experience_preset.h"
#include "ui/mods_page.h"
#include "graphics_config.h"
#include "ui/frontend_settings.h"
#include "ui/overlay_state.h"
#include "recompui/config.h"
#include "librecomp/game.hpp"
#include "recomp.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <optional>
#include <stdexcept>
#include "game_netplay.h"
namespace wdc::netrace { Status status() { return {}; } void leave() {} } // no game here

SDL_Window* window = nullptr;
std::vector<recomp::GameEntry> supported_games;
static std::optional<wdc::graphics::Settings> requested;
static bool reset_window_mode_requested;
namespace wdc::ui {
void request_settings(graphics::Settings settings, bool reset_window_mode) {
    requested = settings;
    reset_window_mode_requested = reset_window_mode;
}
graphics::Settings requested_settings() { return requested ? *requested : graphics::snapshot(); }
}
static void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
static std::string read(const std::filesystem::path& path) {
    std::ifstream in(path);
    return {std::istreambuf_iterator<char>(in), {}};
}
int main() {
    const auto dir = std::filesystem::temp_directory_path() /
        ("wdc-frontend-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directory(dir);
    try {
        const auto path = dir / "graphics.json";
        recomp::register_config_path(dir);
        wdc::graphics::load(path);
        wdc::graphics::Settings initial;
        initial.resolution = 5; initial.frame_rate = wdc::graphics::FrameRateMode::Custom; initial.custom_rate = 165; initial.samples = 4;
        initial.filtering = 2; initial.precision = 2;
        require(wdc::graphics::apply(initial), "cannot seed settings");
        const auto original_file = read(path);
        // A hand-written cheats file must not enable anything at startup.
        { std::ofstream file(dir / "cheats.json");
          file << R"({"unlock_tracks":true,"unlock_gt1_cars":true,"unlock_gt2_cars":true})"; }
        const auto stale_cheats = read(dir / "cheats.json");
        { std::ofstream file(dir / "custom-grid.json");
          file << R"({"opponent_1_car":"34","opponent_1_color":"2","opponent_2_car":"35","opponent_2_color":3})"; }
        wdc::ui::create_settings();
        recompui::config::finalize();
        {
            std::vector<uint8_t> memory(8 * 1024 * 1024);
            auto* rdram = memory.data();
            constexpr int32_t config = int32_t(0x80092360);
            MEM_W(0, config) = 1;
            MEM_W(4, config) = 3;
            MEM_W(0x84, config) = 3;
            MEM_W(0x48, config) = 2;
            MEM_W(0x4C, config) = 1;
            MEM_W(0x50, config) = 0;
            MEM_W(0x0C, config) = 11;
            MEM_W(0x2C, config) = 1;
            wdc_apply_custom_grid(rdram);
            require(MEM_W(0x10, config) == 34 && MEM_W(0x30, config) == 2,
                "saved custom grid was not published");
            require(MEM_W(0x0C, config) == 11 && MEM_W(0x2C, config) == 1,
                "invalid custom grid choices did not fall back to game selection");
            require(read(dir / "custom-grid.json").find("\"enabled\"") == std::string::npos ||
                read(dir / "custom-grid.json").find("\"enabled\": true") != std::string::npos,
                "a grid saved before the switch existed was turned off");
            // The switch saves and publishes by itself and keeps the picks.
            auto& grid = wdc::ui::custom_grid_config();
            const auto saved_grid = [&](const char* name = "custom-grid.json") {
                return nlohmann::json::parse(read(dir / name));
            };
            const auto applied_car = [&] {
                MEM_W(0x10, config) = 12;
                wdc_apply_custom_grid(rdram);
                return MEM_W(0x10, config);
            };
            grid.set_option_value("enabled", false);
            require(saved_grid()["enabled"] == false && saved_grid()["opponent_1_car"] == "34" &&
                saved_grid()["opponent_1_color"] == "2" && applied_car() == 12,
                "turning opponent cars off did not save at once or lost the picks");
            grid.set_option_value("enabled", true);
            require(saved_grid()["enabled"] == true && saved_grid()["opponent_1_car"] == "34" && applied_car() == 34,
                "turning opponent cars back on did not save at once or restore the picks");
            wdc::ui::stage_defaults(wdc::ui::SettingsTab::Race);
            // The backup is the file before the last save, so a second save
            // during the reset would leave a half-reset grid in it.
            require(saved_grid("custom-grid.json.bak")["enabled"] == true &&
                saved_grid("custom-grid.json.bak")["opponent_1_car"] == "34",
                "restoring defaults saved the custom grid more than once");
            MEM_W(0x10, config) = 12;
            MEM_W(0x30, config) = 1;
            wdc_apply_custom_grid(rdram);
            require(MEM_W(0x10, config) == 12 && MEM_W(0x30, config) == 1,
                "restoring defaults did not clear the custom grid");
            require(read(dir / "custom-grid.json").find("\"original\"") != std::string::npos,
                "restoring defaults did not save the custom grid");
            require(read(dir / "custom-grid.json").find("\"enabled\": false") != std::string::npos,
                "restoring defaults did not turn the custom grid off");
            // Files from before the switch existed.
            { std::ofstream file(dir / "custom-grid.json");
              file << R"({"opponent_1_car":"original","opponent_1_color":"original"})"; }
            require(wdc::ui::load_custom_grid() && !std::get<bool>(grid.get_option_value("enabled")),
                "an old grid without picks was turned on");
            { std::ofstream file(dir / "custom-grid.json"); file << R"({"opponent_1_car":"34"})"; }
            require(wdc::ui::load_custom_grid() && std::get<bool>(grid.get_option_value("enabled")) && applied_car() == 34,
                "an old grid with picks was turned off");
            wdc::ui::stage_defaults(wdc::ui::SettingsTab::Race);
            requested.reset(); // Race defaults also publish the lap count.
        }
        auto& cheats = recompui::config::get_config("cheats");
        require(cheats.external_storage && !cheats.requires_confirmation,
            "cheats must be immediate and session-only");
        require(read(dir / "cheats.json") == stale_cheats, "opening rewrote cheats.json");
        for (const auto& entry : wdc::cheats::catalog) {
            require(!wdc::cheats::enabled(entry.cheat) &&
                    !std::get<bool>(cheats.get_option_value(entry.id)),
                    "stale cheat file was applied");
            cheats.set_option_value(entry.id, true);
            require(wdc::cheats::enabled(entry.cheat), "cheat did not enable immediately");
            require(!cheats.is_dirty(), "cheat requires Apply");
            cheats.set_option_value(entry.id, false);
            require(!wdc::cheats::enabled(entry.cheat), "cheat did not disable immediately");
            wdc::cheats::set_enabled(entry.cheat, true);
            wdc::ui::refresh_settings();
            require(std::get<bool>(cheats.get_option_value(entry.id)), "cheat refresh lost live flag");
            cheats.set_option_value(entry.id, false);
        }
        const auto hawaii_disabled = [&] {
            return cheats.is_config_option_disabled(cheats.get_config_schema().options_by_id.at("unlock_hawaii"));
        };
        require(!hawaii_disabled(), "single locations must be available by default");
        wdc::cheats::set_enabled(wdc::cheats::Cheat::Tracks, true);
        cheats.set_option_value("unlock_tracks", true);
        require(hawaii_disabled(), "All tracks must rest the single-location switches");
        wdc::ui::stage_defaults(wdc::ui::SettingsTab::Controls);
        require(wdc::cheats::enabled(wdc::cheats::Cheat::Tracks) &&
                std::get<bool>(cheats.get_option_value("unlock_tracks")),
                "Controls reset cleared a cheat");
        for (const auto& entry : wdc::cheats::catalog) cheats.set_option_value(entry.id, true);
        wdc::ui::stage_defaults(wdc::ui::SettingsTab::Cheats);
        for (const auto& entry : wdc::cheats::catalog)
            require(!wdc::cheats::enabled(entry.cheat) &&
                !std::get<bool>(cheats.get_option_value(entry.id)), "Cheats reset left an option enabled");
        require(!wdc::cheats::enabled(wdc::cheats::Cheat::Tracks) &&
                !std::get<bool>(cheats.get_option_value("unlock_tracks")) &&
                !cheats.is_dirty(),
                "Cheats reset did not clear the session flag");
        require(cheats.save_config() && read(dir / "cheats.json") == stale_cheats,
            "cheat save rewrote the stale file");
        std::filesystem::remove(dir / "cheats.json");
        require(cheats.save_config() && !std::filesystem::exists(dir / "cheats.json"),
            "cheats unexpectedly persisted");
        auto& general = recompui::config::get_config(recompui::config::general::id);
        const auto& rumble_id = recompui::config::general::options::rumble_strength;
        require(recompui::config::general::has_rumble_strength_option() &&
            recompui::config::general::get_rumble_strength() == 25.0, "wrong rumble default");
        general.update_option_value(rumble_id, 63.0);
        require(general.save_config(), "rumble settings did not save");
        general.update_option_value(rumble_id, 0.0);
        require(general.load_config() && recompui::config::general::get_rumble_strength() == 63.0,
            "rumble strength did not survive reload");
        wdc::ui::stage_defaults(wdc::ui::SettingsTab::Driving);
        require(recompui::config::general::get_rumble_strength() == 25.0,
            "Driving reset did not restore rumble strength");
        auto& driving = recompui::config::get_config("driving-controls");
        require(!driving.external_storage && !driving.requires_confirmation, "Driving must use live native storage");
        require(std::get<uint32_t>(driving.get_option_value("throttle_mode")) == 0 &&
            std::get<uint32_t>(driving.get_option_value("brake_mode")) == 0 &&
            std::get<uint32_t>(driving.get_option_value("throttle_axis")) == 6 &&
            std::get<uint32_t>(driving.get_option_value("brake_axis")) == 5 &&
            std::get<double>(driving.get_option_value("throttle_deadzone")) == 0.05 &&
            std::get<double>(driving.get_option_value("brake_saturation")) == 1.0,
            "wrong Driving defaults");
        driving.update_option_value("throttle_mode", 1u);
        driving.update_option_value("brake_mode", 1u);
        driving.update_option_value("throttle_axis", 4u);
        driving.update_option_value("throttle_negative", true);
        driving.update_option_value("brake_deadzone", 0.1);
        require(driving.save_config(), "Driving save failed");
        driving.update_option_value("throttle_axis", 0u);
        require(driving.load_config() && std::get<uint32_t>(driving.get_option_value("throttle_axis")) == 4 &&
            std::get<bool>(driving.get_option_value("throttle_negative")) &&
            std::get<double>(driving.get_option_value("brake_deadzone")) == 0.1, "Driving settings did not survive reload");
        wdc::ui::stage_defaults(wdc::ui::SettingsTab::Driving);
        require(std::get<uint32_t>(driving.get_option_value("throttle_mode")) == 0 &&
            std::get<uint32_t>(driving.get_option_value("throttle_axis")) == 6 &&
            !std::get<bool>(driving.get_option_value("throttle_negative")) &&
            std::get<double>(driving.get_option_value("brake_deadzone")) == 0.05,
            "Driving reset did not follow live edit policy");
        require(driving.save_config() && std::filesystem::exists(dir / "driving-controls.json"), "Driving defaults did not save");
        auto& page = recompui::config::get_config("graphics");
        require(read(path) == original_file && !requested, "opening overwrote host graphics storage");
        require(page.external_storage && page.requires_confirmation, "settings must be staged and host-owned");
        require(std::get<uint32_t>(page.get_option_value("resolution")) == 5 &&
                std::get<double>(page.get_option_value("rate")) == 165, "custom host values were lost");
        const auto offers = [&](const char* id, uint32_t value) {
            const auto& choices = std::get<recomp::config::ConfigOptionEnum>(page.get_option(id).variant);
            return choices.find_option_from_value(value) != choices.options.end();
        };
        require(offers("resolution", 5) && !offers("resolution", 7) && offers("rate_mode", 2) && !offers("rate_mode", 3),
            "a saved value outside the short list is not selectable");
        page.update_option_value("resolution", uint32_t(8));
        page.update_option_value("fullscreen", uint32_t(1));
        require(page.is_dirty() && wdc::graphics::snapshot() == initial && !requested, "staged edit reached renderer");
        wdc::ui::refresh_settings();
        require(std::get<uint32_t>(page.get_temp_option_value("resolution")) == 8, "refresh discarded staged edit");
        page.revert_temp_config();
        require(!page.is_dirty() && !requested && read(path) == original_file, "Discard changed live settings");
        page.update_option_value("resolution", uint32_t(3));
        page.update_option_value("rate", double(144));
        page.update_option_value("samples", uint32_t(8));
        page.update_option_value("filtering", uint32_t(0));
        page.update_option_value("precision", uint32_t(1));
        page.update_option_value("aspect", uint32_t(0));
        page.update_option_value("hud", uint32_t(2));
        page.update_option_value("fullscreen", uint32_t(1));
        require(page.save_config() && requested.has_value(), "Apply did not hand settings to SDL");
        wdc::graphics::Settings expected{};
        expected.resolution = 3;
        expected.aspect = 0;
        expected.frame_rate = wdc::graphics::FrameRateMode::Custom;
        expected.custom_rate = 144;
        expected.samples = 8;
        expected.filtering = 0;
        expected.precision = 1;
        expected.fullscreen = true;
        expected.hud = 2;
        require(*requested == expected && read(path) == original_file, "Apply mapped settings incorrectly or wrote from UI thread");
        require(wdc::graphics::apply(*requested), "SDL-side publish failed");
        requested.reset();
        wdc::ui::refresh_settings();
        wdc::graphics::load(path);
        require(wdc::graphics::snapshot() == expected, "applied settings did not survive restart");
        // A fullscreen shortcut refreshes clean fields without losing another
        // option's uncommitted edit.
        page.update_option_value("samples", uint32_t(2));
        expected.fullscreen = false;
        require(wdc::graphics::apply(expected), "host shortcut failed");
        wdc::ui::refresh_settings();
        require(std::get<uint32_t>(page.get_option_value("fullscreen")) == 0 &&
                std::get<uint32_t>(page.get_temp_option_value("samples")) == 2, "host refresh lost staged edits");
        page.revert_temp_config();
        const struct {
            uint32_t choice;
            wdc::graphics::FrameRateMode mode;
            double custom_rate;
        } frame_rates[] = {
            {0, wdc::graphics::FrameRateMode::Original, 60},
            {1, wdc::graphics::FrameRateMode::Display, 60},
            {2, wdc::graphics::FrameRateMode::Custom, 144},
        };
        for (const auto& frame_rate : frame_rates) {
            auto baseline = wdc::graphics::Settings{};
            require(wdc::graphics::apply(baseline), "frame-rate baseline publish failed");
            wdc::ui::refresh_settings();
            page.load_config();
            requested.reset();
            page.update_option_value("rate_mode", frame_rate.choice);
            if (frame_rate.choice == 2)
                page.update_option_value("rate", 144.0);
            page.save_config();
            require(requested && requested->frame_rate == frame_rate.mode &&
                    requested->custom_rate == frame_rate.custom_rate, "race frame-rate mode mapping failed");
        }
        page.update_option_value("rate_mode", 2u);
        page.update_option_value("rate", 59.94);
        page.save_config();
        require(requested && requested->frame_rate == wdc::graphics::FrameRateMode::Custom &&
            requested->custom_rate == 59.94, "fractional rate lost at Apply");
        require(wdc::graphics::apply(*requested), "custom rate publish failed");
        wdc::ui::refresh_settings();
        page.load_config();
        requested.reset();
        page.update_option_value("rate_mode", 0u);
        page.save_config();
        require(requested && requested->frame_rate == wdc::graphics::FrameRateMode::Original &&
            requested->custom_rate == 59.94, "leaving the custom mode erased its target");
        require(wdc::graphics::apply(*requested), "original frame-rate publish failed");
        wdc::ui::refresh_settings();
        page.load_config();
        requested.reset();
        wdc::ui::stage_defaults(wdc::ui::SettingsTab::Graphics);
        require(page.save_config() && requested && *requested == wdc::graphics::Settings{},
            "graphics defaults differ from a new install's");
        // One detail choice stages the three settings behind it.
        requested.reset();
        page.load_config();
        const auto hidden = [&](const char* id) {
            return page.is_config_option_hidden(page.get_config_schema().options_by_id.at(id));
        };
        require(std::get<uint32_t>(page.get_option_value("detail")) == 0 && hidden("draw_distance") &&
            hidden("full_car_detail") && hidden("full_track_detail"), "original detail must hide its parts");
        page.update_option_value("detail", 1u);
        wdc::ui::refresh_settings();
        require(!requested && page.is_dirty() && !wdc::graphics::snapshot().full_car_detail,
            "staged detail reached game");
        page.revert_temp_config();
        require(!requested && !page.is_dirty() &&
            std::get<uint32_t>(page.get_temp_option_value("draw_distance")) == 1, "Discard published detail");
        page.update_option_value("detail", 2u);
        page.update_option_value("detail", 0u);
        require(!page.is_dirty(), "returning to the applied detail left staged edits");
        const struct { uint32_t choice; bool full; int distance; } details[] = {{1, true, 2}, {2, true, 8}, {0, false, 1}};
        for (const auto& detail : details) {
            requested.reset();
            page.update_option_value("detail", detail.choice);
            require(page.save_config() && requested && requested->full_car_detail == detail.full &&
                requested->full_track_detail == detail.full && requested->draw_distance == detail.distance,
                "detail choice mapped incorrectly");
            require(wdc::graphics::apply(*requested), "detail publish failed");
            wdc::ui::refresh_settings();
            require(!page.is_dirty() && std::get<uint32_t>(page.get_option_value("detail")) == detail.choice,
                "applied detail choice was not kept");
        }
        page.update_option_value("detail", 2u);
        page.update_option_value("detail", 3u);
        require(!hidden("draw_distance") && !hidden("full_car_detail") && !hidden("full_track_detail") &&
            std::get<uint32_t>(page.get_temp_option_value("draw_distance")) == 8,
            "Custom must reveal the parts, starting from the previous choice");
        page.update_option_value("full_track_detail", false);
        page.update_option_value("draw_distance", uint32_t(16));
        requested.reset();
        require(page.save_config() && requested, "custom detail Apply failed");
        auto enhanced = wdc::graphics::snapshot();
        enhanced.full_car_detail = true;
        enhanced.full_track_detail = false;
        enhanced.draw_distance = 16;
        require(*requested == enhanced && wdc::graphics::apply(*requested), "custom detail Apply overwrote graphics");
        wdc::graphics::load(path);
        page.load_config();
        require(wdc::graphics::snapshot() == enhanced && !page.is_dirty() &&
            std::get<uint32_t>(page.get_option_value("detail")) == 3 && !hidden("draw_distance"),
            "custom detail did not survive restart");

        // Laps change at once and share the host file with the graphics page.
        requested.reset();
        auto& race = recompui::config::get_config("race");
        race.load_config();
        require(race.external_storage && !race.requires_confirmation, "race settings must be live and host-owned");
        require(!requested && std::get<uint32_t>(race.get_option_value("quick_race_laps")) == 0,
            "opening the race page changed laps");
        page.update_option_value("resolution", 6u);
        race.set_option_value("quick_race_laps", 15u);
        enhanced.quick_race_laps = 15;
        require(requested && *requested == enhanced, "laps published a staged graphics edit or lost a setting");
        require(wdc::graphics::apply(*requested), "laps publish failed");
        requested.reset();
        wdc::ui::refresh_settings();
        require(!requested && std::get<uint32_t>(page.get_temp_option_value("resolution")) == 6,
            "refresh republished laps or lost a staged edit");
        enhanced.resolution = 6;
        require(page.save_config() && requested && *requested == enhanced && wdc::graphics::apply(*requested),
            "graphics Apply reset laps");
        requested.reset();
        wdc::graphics::load(path);
        require(wdc::graphics::snapshot() == enhanced, "race settings did not survive restart");
        wdc::ui::refresh_settings();
        wdc::ui::stage_defaults(wdc::ui::SettingsTab::Race);
        enhanced.quick_race_laps = 0;
        require(requested && *requested == enhanced && wdc::graphics::apply(*requested),
            "Race defaults changed graphics or kept laps");
        requested.reset();
        wdc::ui::stage_defaults(wdc::ui::SettingsTab::Graphics);
        require(page.is_dirty() && !requested && std::get<uint32_t>(page.get_temp_option_value("detail")) == 0 &&
            std::get<uint32_t>(page.get_temp_option_value("draw_distance")) == 1 &&
            !std::get<bool>(page.get_temp_option_value("full_car_detail")), "graphics defaults were not staged");
        page.revert_temp_config();
        require(!page.is_dirty() && wdc::graphics::snapshot() == enhanced, "discarding defaults changed game");

        // A startup window override is live and survives unrelated changes
        // without replacing the saved preference.
        auto window_override = wdc::graphics::snapshot();
        const bool stored_fullscreen = window_override.fullscreen;
        wdc::graphics::load(path, !stored_fullscreen);
        window_override = wdc::graphics::snapshot();
        require(window_override.fullscreen != stored_fullscreen, "startup window override was ignored");
        window_override.resolution = 4;
        require(wdc::graphics::apply(window_override), "unrelated setting could not be saved");
        require(wdc::graphics::snapshot().fullscreen != stored_fullscreen, "Apply dropped startup window mode");
        wdc::graphics::load(path);
        require(wdc::graphics::snapshot().fullscreen == stored_fullscreen, "Apply saved the startup override");

        // Restore defaults must stage a change when the launch already uses
        // the default mode but the saved preference is still fullscreen.
        wdc::graphics::Settings fullscreen_defaults;
        fullscreen_defaults.fullscreen = true;
        require(wdc::graphics::apply(fullscreen_defaults), "cannot seed fullscreen preference");
        wdc::graphics::load(path, false);
        page.load_config();
        requested.reset();
        const auto fullscreen_file = read(path);
        wdc::ui::stage_defaults(wdc::ui::SettingsTab::Graphics);
        require(page.is_dirty() && !requested && read(path) == fullscreen_file,
            "Restore defaults must stage a window-mode reset under --windowed");
        page.revert_temp_config();
        require(!page.is_dirty() && !requested && read(path) == fullscreen_file,
            "Discard should leave the saved window mode intact");
        page.update_option_value("resolution", 3u);
        require(page.save_config() && requested && !reset_window_mode_requested &&
            wdc::graphics::apply(*requested, reset_window_mode_requested), "Discard leaked into another Apply");
        wdc::graphics::load(path);
        require(wdc::graphics::snapshot().fullscreen, "Unrelated Apply after Discard cleared fullscreen");

        wdc::graphics::load(path, false);
        page.load_config();
        requested.reset();
        wdc::ui::stage_defaults(wdc::ui::SettingsTab::Graphics);
        require(page.save_config() && requested && reset_window_mode_requested && !requested->fullscreen &&
            wdc::graphics::apply(*requested, reset_window_mode_requested), "Apply did not commit the window-mode reset");
        wdc::graphics::load(path);
        require(!wdc::graphics::snapshot().fullscreen, "Restored window mode did not survive restart");
        page.load_config();
        requested.reset();
        wdc::ui::stage_defaults(wdc::ui::SettingsTab::Graphics);
        require(!page.is_dirty() && !requested, "Restore defaults staged a reset after it was already applied");

        {
            namespace presets = wdc::presets;
            using presets::Preset;
            const auto before = wdc::graphics::snapshot();
            auto& experience = recompui::config::get_config("experience");
            const auto shown = [&] { return Preset(std::get<uint32_t>(experience.get_option_value("experience"))); };
            const auto choose = [&](Preset preset) {
                requested.reset();
                experience.set_option_value("experience", uint32_t(preset));
                if (requested) require(wdc::graphics::apply(*requested), "a preset did not apply");
                requested.reset();
            };
            const auto profile = dir / "experience-profile.json";
            // Authentic from the start, so nothing custom was ever kept.
            auto authentic = before;
            presets::write(authentic, presets::values(Preset::Authentic));
            require(wdc::graphics::apply(authentic), "cannot apply Authentic");
            wdc::ui::refresh_settings();
            require(shown() == Preset::Authentic && !std::filesystem::exists(profile), "the settings are not Authentic");
            choose(Preset::Custom);
            require(shown() == Preset::Authentic && wdc::ui::current_experience() == Preset::Authentic,
                "Custom shows although nothing custom was kept");
            // A set of one's own comes back, also when its file cannot be written.
            auto own = authentic;
            own.camera.fov_offset = 11;
            require(wdc::graphics::apply(own), "cannot apply a custom set");
            wdc::ui::refresh_settings();
            require(shown() == Preset::Custom, "a changed setting does not show as Custom");
            std::filesystem::create_directory(dir / "experience-profile.json.tmp");
            choose(Preset::Modern);
            require(shown() == Preset::Modern && wdc::ui::current_experience() == Preset::Modern && !std::filesystem::exists(profile),
                "Modern was not chosen");
            choose(Preset::Handheld);
            require(shown() == Preset::Handheld && wdc::graphics::snapshot().custom_rate == 60, "Handheld was not chosen");
            choose(Preset::Custom);
            require(wdc::graphics::snapshot().camera.fov_offset == 11 && wdc::ui::current_experience() == Preset::Custom,
                "the custom set was lost with its file");
            require(wdc::graphics::apply(before), "cannot restore the settings");
            wdc::ui::refresh_settings();
            requested.reset();
        }

        {   // What the Mods page says, and a mod's view as the player's settings.
            wdc::mods::Mod mod;
            require(wdc::ui::describe_contents(mod).empty() && wdc::ui::describe_state(mod).empty(), "an empty mod is described");
            mod.provides.cars = {{0, "a.glb"}, {3, "b.glb"}};
            mod.provides.props = {{{1, 2}, {"tree.glb"}}, {{1, 3}, {"tree.glb"}}};
            mod.provides.camera = {{"fov_offset", 9}};
            mod.provides.hud = {{"hud_style", 1}};
            require(wdc::ui::describe_contents(mod) == "2 cars, 1 trackside model, cameras, a race display", "a mod's contents are wrong");
            mod.notes = {"A note."};
            require(wdc::ui::describe_state(mod).starts_with("Its models do not show") && wdc::ui::describe_state(mod).ends_with("\nA note."), "a mod's state is wrong");
            wdc::mods::set_models_drawn(true);
            require(wdc::ui::describe_state(mod) == "A note.", "a renderer with models was not noticed");
            mod.problem = "It needs another mod";
            require(wdc::ui::describe_state(mod) == "Not used. It needs another mod.", "a mod's problem is not shown");
            requested.reset();
            wdc::ui::use_view(mod);
            require(requested && requested->camera.fov_offset == 9 && requested->hud_style == wdc::graphics::HudStyle::Modern, "a mod's view was not used");
            requested.reset();
        }

        // An invalid host file must not be replaced just by loading the UI.
        { std::ofstream out(path); out << "{"; }
        requested.reset();
        wdc::graphics::load(path);
        page.load_config();
        require(read(path) == "{" && !requested, "frontend destroyed malformed host file");

        wdc::ui::OverlayState gate;
        require(!gate.captures_input(), "initial gate captures gameplay");
        gate.open();
        require(gate.captures_input(), "Open leaked guest input before rendering");
        gate.publish_capture(false); // Previous frame finished after the Open request.
        require(gate.captures_input(), "previous frame erased pending Open capture");
        require(gate.take_request() == wdc::ui::OverlayState::Request::Open && gate.captures_input(), "consuming Open leaked input");
        gate.publish_capture(true);
        gate.close();
        require(gate.captures_input(), "Close released input before rendering");
        gate.take_request();
        gate.publish_capture(true); // Dirty tab opened Apply/Discard.
        require(gate.captures_input(), "confirmation prompt leaked input");
        gate.publish_capture(false);
        require(!gate.captures_input(), "closing failed to release capture");
        gate.close(); gate.take_request(); gate.open(); gate.publish_capture(false);
        require(gate.captures_input(), "in-flight close erased a later open");
        std::filesystem::remove_all(dir);
        std::cout << "frontend settings tests passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        std::filesystem::remove_all(dir);
        return 1;
    }
}
