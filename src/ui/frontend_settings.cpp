#include "audio_packs.h"
#include "frontend.h"
#include "frontend_settings.h"
#include "settings_page.h"
#include "wheel_page.h"
#include "game_cheats.h"
#include "game_grid.h"
#include "game_names.h"
#include "garage_page.h"
#include "mods_page.h"
#include "hub_page.h"
#include "online_page.h"
#include "saves_page.h"
#include "game_visibility.h"
#include "log.h"
#include "pack_files.h"
#include "race_rules.h"
#include "texture_packs.h"
#include "librecomp/game.hpp"
#include "recompui/config.h"
#include "elements/ui_button.h"
#include "elements/ui_container.h"
#include "elements/ui_label.h"
#include "elements/ui_select.h"
#include "elements/ui_toggle.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace wdc::ui {
namespace {
using recomp::config::ConfigValueVariant;
constexpr const char* graphics_id = "graphics";
constexpr const char* reset_window_mode_id = "reset_window_mode";
constexpr const char* race_id = "race";
constexpr const char* saves_id = "saves";
constexpr const char* audio_id = "audio";
constexpr const char* view_id = "view";
constexpr const char* experience_id = "experience";
constexpr const char* driving_id = "driving-controls";
constexpr const char* cheats_id = "cheats";
constexpr const char* grid_id = "custom-grid";
constexpr const char* grid_enabled_id = "enabled";
constexpr const char* original_key = "original";
recomp::config::Config grid_config("Custom Grid", grid_id);
std::array<recompui::Select*, wdc::grid::opponent_count * 2> grid_selects{};
recompui::Element* grid_rows{};
// Set while refresh_settings copies host values into the pages, so option
// callbacks do not mistake that for a player's edit.
bool refreshing = false;
// Set while a reset changes several grid options, so it saves once at the end.
bool resetting_grid = false;

std::string grid_option_id(size_t opponent, const char* field) {
    return "opponent_" + std::to_string(opponent + 1) + "_" + field;
}

void publish_grid() {
    wdc::grid::Grid grid;
    const bool enabled = std::get<bool>(grid_config.get_option_value(grid_enabled_id));
    for (size_t i = 0; enabled && i < grid.size(); ++i) {
        grid[i].car = std::get<uint32_t>(grid_config.get_option_value(grid_option_id(i, "car")));
        grid[i].color = std::get<uint32_t>(grid_config.get_option_value(grid_option_id(i, "color")));
    }
    wdc::grid::set(grid);
}

recompui::Select* create_grid_select(recompui::ContextId context, recompui::Element* row,
                                    const std::string& id, float width) {
    using namespace recompui;
    const auto& choices = std::get<recomp::config::ConfigOptionEnum>(grid_config.get_option(id).variant);
    const auto selected = std::get<uint32_t>(grid_config.get_option_value(id));
    std::vector<SelectOption> options;
    for (const auto& choice : choices.options) options.emplace_back(choice.name, choice.key);
    auto* cell = context.create_element<Container>(row, FlexDirection::Column, JustifyContent::FlexStart);
    cell->set_width(width);
    auto* select = context.create_element<Select>(cell, options, choices.find_option_from_value(selected)->key);
    select->add_change_callback([id](SelectOption& option, int) {
        const auto& choices = std::get<recomp::config::ConfigOptionEnum>(grid_config.get_option(id).variant);
        const auto selection = choices.find_option_from_string(option.value)->value;
        if (std::get<uint32_t>(grid_config.get_option_value(id)) != selection) {
            grid_config.set_option_value(id, selection);
            grid_config.save_config();
        }
    });
    return select;
}

void show_grid_rows(bool show) {
    if (!grid_rows) return;
    grid_rows->set_enabled(show); // Also removes hidden rows from navigation.
    if (show) grid_rows->display_show(); else grid_rows->display_hide();
}

void create_grid_rows(recompui::ContextId context, recompui::Element* parent) {
    using namespace recompui;
    auto* content = context.create_element<Container>(parent, FlexDirection::Column, JustifyContent::FlexStart);
    content->set_padding_left(12);
    content->set_padding_right(12);
    content->set_gap(12);
    content->set_as_navigation_container(NavigationType::Vertical);
    for (size_t i = 0; i < wdc::grid::opponent_count; ++i) {
        auto* row = context.create_element<Container>(content, FlexDirection::Row, JustifyContent::FlexStart);
        row->set_gap(16);
        row->set_align_items(AlignItems::Center);
        row->set_as_navigation_container(NavigationType::Horizontal);
        auto* label = context.create_element<Label>(row, "Opponent " + std::to_string(i + 1), LabelStyle::Small);
        label->set_width(120);
        grid_selects[i * 2] = create_grid_select(context, row, grid_option_id(i, "car"), 300);
        grid_selects[i * 2 + 1] = create_grid_select(context, row, grid_option_id(i, "color"), 220);
    }
    grid_rows = content;
    show_grid_rows(std::get<bool>(grid_config.get_option_value(grid_enabled_id)));
}

void create_grid_settings() {
    std::vector<recomp::config::ConfigOptionEnumOption> cars{{wdc::grid::original, original_key, "Any car"}};
    for (uint32_t i = 0; i < car_names.size(); ++i) cars.emplace_back(i, std::to_string(i), car_names[i]);
    const std::vector<recomp::config::ConfigOptionEnumOption> colors{
        {wdc::grid::original, original_key, "Any color"},
        {0u, "0", "Default color"}, {1u, "1", "Color 2"}, {2u, "2", "Color 3"},
    };
    grid_config.add_bool_option(grid_enabled_id, "Choose opponent cars",
        "Pick the car and color of each computer driver in Quick Race and Championship. "
        "Opponent 1 starts nearest the front. Used from the next race you start or restart. "
        "Turning this off keeps your picks for later.", false);
    grid_config.add_option_change_callback(grid_enabled_id,
        [](ConfigValueVariant value, ConfigValueVariant, recomp::config::OptionChangeContext context) {
            if (context == recomp::config::OptionChangeContext::Load) return;
            if (!resetting_grid) grid_config.save_config(); // Also publishes the grid.
            show_grid_rows(std::get<bool>(value));
        });
    for (size_t i = 0; i < wdc::grid::opponent_count; ++i) {
        grid_config.add_enum_option(grid_option_id(i, "car"), "Car", "", cars, wdc::grid::original);
        grid_config.add_enum_option(grid_option_id(i, "color"), "Color", "", colors, wdc::grid::original);
    }
    grid_config.set_load_callback(publish_grid);
    grid_config.set_save_callback(publish_grid);
    load_custom_grid();
}

void sync(recomp::config::Config& page, const char* id, ConfigValueVariant value) {
    const auto index = page.get_config_schema().options_by_id.at(id);
    // A host shortcut can update a clean field while another field is staged.
    if (page.modified_options.contains(index) || page.get_option_value(id) == value) return;
    page.update_option_value(id, value);
    // Immediate tabs publish inside update_option_value. Applying them would
    // copy an empty staged value back over the live one.
    if (page.requires_confirmation) page.apply_option_value(id);
}
// One choice covers the three detail settings; Custom reveals them.
struct DetailPreset {
    bool cars, track;
    uint32_t distance;
    const char* summary;
};
constexpr uint32_t custom_detail = 3;
constexpr std::array<DetailPreset, custom_detail> detail_presets{{
    {false, false, 1, ""},
    {true, true, 2, "Full detail, 2x distance"},
    {true, true, 8, "Full detail, 8x distance"},
}};
uint32_t detail_preset(const graphics::Settings& s) {
    for (uint32_t i = 0; i < detail_presets.size(); ++i) {
        const auto& preset = detail_presets[i];
        if (preset.cars == s.full_car_detail && preset.track == s.full_track_detail &&
            preset.distance == uint32_t(s.draw_distance)) return i;
    }
    return custom_detail;
}
void on_detail_change(ConfigValueVariant value, ConfigValueVariant, recomp::config::OptionChangeContext context) {
    auto& page = recompui::config::get_config(graphics_id);
    const auto choice = std::get<uint32_t>(value);
    const bool preset = choice < detail_presets.size();
    page.update_option_enum_details("detail", preset ? detail_presets[choice].summary : "");
    if (refreshing || !preset || context != recomp::config::OptionChangeContext::Temporary) return;
    page.update_option_value("full_car_detail", detail_presets[choice].cars);
    page.update_option_value("full_track_detail", detail_presets[choice].track);
    page.update_option_value("draw_distance", detail_presets[choice].distance);
}
constexpr std::pair<const char*, int postfx::Choices::*> post_shares[] = {
    {"bloom_intensity", &postfx::Choices::bloom}, {"motion_blur_strength", &postfx::Choices::motion_blur},
    {"color_grading", &postfx::Choices::grading}, {"sharpening", &postfx::Choices::sharpening},
    {"vignette", &postfx::Choices::vignette}};
void apply_graphics() {
    auto& page = recompui::config::get_config(graphics_id);
    auto integer = [&](const char* id) { return int(std::get<uint32_t>(page.get_option_value(id))); };
    auto settings = requested_settings();
    settings.resolution = integer("resolution");
    settings.dynamic_least = integer("dynamic_least");
    settings.dynamic_most = integer("dynamic_most");
    settings.dynamic_budget = int(std::get<double>(page.get_option_value("dynamic_budget")));
    settings.aspect = integer("aspect");
    settings.hud = integer("hud");
    settings.frame_rate = graphics::FrameRateMode(integer("rate_mode"));
    settings.custom_rate = std::get<double>(page.get_option_value("rate"));
    settings.samples = integer("samples");
    settings.filtering = integer("filtering");
    settings.precision = integer("precision");
    settings.anisotropy = integer("anisotropic_filtering");
    settings.texture_packs = std::get<bool>(page.get_option_value("texture_packs"));
    settings.renderer = graphics::Renderer(integer("renderer"));
    settings.modern.samples = integer("modern_samples");
    settings.modern.shadows = render3d::Shadows(integer("modern_shadows"));
    settings.modern.occlusion = std::get<bool>(page.get_option_value("modern_occlusion"));
    settings.modern.reflections = std::get<bool>(page.get_option_value("modern_reflections"));
    settings.post.preset = postfx::Preset(integer("post_processing"));
    settings.post.tone_mapping = postfx::ToneMapping(integer("tone_mapping"));
    for (const auto& [id, share] : post_shares) settings.post.*share = int(std::get<double>(page.get_option_value(id)));
    settings.fullscreen = integer("fullscreen") != 0;
    settings.full_car_detail = std::get<bool>(page.get_option_value("full_car_detail"));
    settings.full_track_detail = std::get<bool>(page.get_option_value("full_track_detail"));
    settings.draw_distance = integer("draw_distance");
    const bool reset_window_mode = std::get<bool>(page.get_option_value(reset_window_mode_id));
    sync(page, reset_window_mode_id, false);
    request_settings(settings, reset_window_mode);
}
// Settings that need no Apply. Their options have the keys of graphics.json,
// which the SDL host writes.
void sync_live_settings(const graphics::Settings& settings) {
    const auto all = graphics::values(settings);
    for (const char* id : {view_id, audio_id, race_id, saves_id}) {
        auto& page = recompui::config::get_config(id);
        for (const auto& option : page.get_config_schema().options) {
            const double value = all.at(option.id);
            switch (option.type) {
            case recomp::config::ConfigOptionType::Bool: sync(page, option.id.c_str(), value != 0); break;
            case recomp::config::ConfigOptionType::Enum: sync(page, option.id.c_str(), uint32_t(int32_t(value))); break;
            default: sync(page, option.id.c_str(), value); break;
            }
        }
    }
}
double number_of(const ConfigValueVariant& value) {
    if (const auto* on = std::get_if<bool>(&value)) return *on;
    if (const auto* choice = std::get_if<uint32_t>(&value)) return double(int32_t(*choice));
    if (const auto* number = std::get_if<double>(&value)) return *number;
    return 0;
}
void store_live_settings(recomp::config::Config& page) {
    page.external_storage = true; // Saved in graphics.json by the SDL host.
    for (const auto& option : page.get_config_schema().options)
        page.add_option_change_callback(option.id,
            [id = option.id](ConfigValueVariant value, ConfigValueVariant, recomp::config::OptionChangeContext context) {
                if (refreshing || context != recomp::config::OptionChangeContext::Permanent) return;
                auto settings = requested_settings();
                graphics::set_value(settings, id, number_of(value));
                request_settings(settings);
            });
}
// Handling and aids, for the next race. The pedals are read where they are used.
void publish_driving() {
    const auto& page = recompui::config::get_config(driving_id);
    const auto choice = [&](const char* id) { return std::get<uint32_t>(page.get_option_value(id)); };
    assists::Tuning tuning;
    tuning.handling = assists::Handling(choice("handling"));
    tuning.abs = assists::Level(choice("abs"));
    tuning.traction = assists::Level(choice("traction_control"));
    tuning.stability = assists::Level(choice("stability_control"));
    tuning.linearity = float(std::get<double>(page.get_option_value("steering_linearity")));
    tuning.speed_sensitivity = float(std::get<double>(page.get_option_value("speed_sensitivity")));
    race_rules::configure(assists::normalize(tuning));
}
presets::Values chosen_values(const graphics::Settings& settings) {
    presets::Values values;
    presets::read(settings, values);
    const auto& driving = recompui::config::get_config(driving_id);
    for (const auto& entry : presets::registry())
        if (entry.config == std::string_view(presets::driving_config))
            values[presets::key_of(entry)] = number_of(driving.get_option_value(entry.option));
    return values;
}
std::filesystem::path custom_file() { return recomp::get_config_path() / "experience-profile.json"; }
void seed_cheats() {
    auto& page = recompui::config::get_config(cheats_id);
    for (const auto& entry : wdc::cheats::catalog)
        sync(page, entry.id, wdc::cheats::enabled(entry.cheat));
}
}
recomp::config::Config& custom_grid_config() { return grid_config; }
bool load_custom_grid() {
    return grid_config.load_config([](nlohmann::json& json) {
        if (!json.is_object()) json = nlohmann::json::object();
        // Files from before the switch existed: keep any saved grid active.
        if (!json.contains(grid_enabled_id))
            json[grid_enabled_id] = std::ranges::any_of(json, [](const auto& choice) { return choice != original_key; });
        return true;
    });
}
void refresh_settings() {
    auto& page = recompui::config::get_config(graphics_id);
    const auto s = graphics::snapshot();
    refreshing = true;
    sync(page, "resolution", uint32_t(s.resolution));
    sync(page, "dynamic_least", uint32_t(s.dynamic_least));
    sync(page, "dynamic_most", uint32_t(s.dynamic_most));
    sync(page, "dynamic_budget", double(s.dynamic_budget));
    sync(page, "aspect", uint32_t(s.aspect));
    sync(page, "hud", uint32_t(s.hud));
    sync(page, "rate_mode", uint32_t(s.frame_rate));
    sync(page, "rate", s.custom_rate);
    sync(page, "samples", uint32_t(s.samples));
    sync(page, "filtering", uint32_t(s.filtering));
    sync(page, "precision", uint32_t(s.precision));
    sync(page, "anisotropic_filtering", uint32_t(s.anisotropy));
    sync(page, "texture_packs", s.texture_packs);
    sync(page, "renderer", uint32_t(s.renderer));
    sync(page, "modern_samples", uint32_t(s.modern.samples));
    sync(page, "modern_shadows", uint32_t(s.modern.shadows));
    sync(page, "modern_occlusion", s.modern.occlusion);
    sync(page, "modern_reflections", s.modern.reflections);
    sync(page, "post_processing", uint32_t(s.post.preset));
    sync(page, "tone_mapping", uint32_t(s.post.tone_mapping));
    for (const auto& [id, share] : post_shares) sync(page, id, double(s.post.*share));
    sync(page, "fullscreen", uint32_t(s.fullscreen));
    sync(page, "full_car_detail", s.full_car_detail);
    sync(page, "full_track_detail", s.full_track_detail);
    sync(page, "draw_distance", uint32_t(s.draw_distance));
    sync(page, "detail", detail_preset(s));
    sync_live_settings(s);
    // Not requested_settings(): the caller holds its lock, and nothing is pending then.
    sync(recompui::config::get_config(experience_id), experience_id, uint32_t(presets::identify(chosen_values(s))));
    refreshing = false;
    seed_cheats();
}
namespace {
void restore_defaults(recomp::config::Config& config) {
    for (const auto& option : config.get_config_schema().options) {
        const auto value = std::visit([](const auto& choice) -> ConfigValueVariant {
            return choice.default_value;
        }, option.variant);
        config.update_option_value(option.id, value);
    }
}
}
presets::Preset current_experience() { return presets::identify(chosen_values(requested_settings())); }
void choose_experience(presets::Preset preset) {
    // This session's own set, in case the file cannot be written.
    static presets::Values kept;
    const auto before = chosen_values(requested_settings());
    const auto was = presets::identify(before);
    if (was == presets::Preset::Custom && preset != presets::Preset::Custom) {
        kept = before;
        if (!presets::save_custom(custom_file(), before))
            wdc::log(wdc::LogLevel::Warn, "[wdc] the custom settings are only kept until the game closes\n");
    }
    auto wanted = presets::values(preset);
    if (preset == presets::Preset::Custom) wanted = kept.empty() ? presets::load_custom(custom_file()) : kept;
    if (wanted.empty()) { // nothing custom was ever kept: show what is in use
        const bool outer = std::exchange(refreshing, true);
        sync(recompui::config::get_config(experience_id), experience_id, uint32_t(was));
        refreshing = outer;
        return;
    }
    recompui::config::get_config(graphics_id).revert_temp_config();
    auto& driving = recompui::config::get_config(driving_id);
    for (const auto& entry : presets::registry()) {
        const auto found = wanted.find(presets::key_of(entry));
        if (entry.config != std::string_view(presets::driving_config) || found == wanted.end()) continue;
        if (driving.get_option(entry.option).type == recomp::config::ConfigOptionType::Enum)
            driving.update_option_value(entry.option, uint32_t(int32_t(found->second)));
        else driving.update_option_value(entry.option, found->second);
    }
    driving.save_config();
    publish_driving();
    auto settings = requested_settings();
    presets::write(settings, wanted);
    request_settings(settings);
}
void stage_defaults(SettingsTab tab) {
    namespace ui = recompui::config;
    switch (tab) {
    case SettingsTab::Graphics:
        restore_defaults(ui::get_config(graphics_id));
        // The displayed mode can already be Windowed while the saved mode is
        // Fullscreen. Stage the reset so it follows the usual Apply/Discard flow.
        if (graphics::windowed_with_saved_fullscreen())
            ui::get_config(graphics_id).update_option_value(reset_window_mode_id, true);
        break;
    case SettingsTab::View: restore_defaults(ui::get_config(view_id)); break;
    case SettingsTab::Audio: restore_defaults(ui::get_config(audio_id)); break;
    case SettingsTab::Race:
        restore_defaults(ui::get_config(race_id));
        resetting_grid = true;
        restore_defaults(grid_config);
        resetting_grid = false;
        for (auto* select : grid_selects) if (select) select->set_selection(original_key);
        grid_config.save_config();
        break;
    case SettingsTab::Online: break; // A group is no setting.
    case SettingsTab::Garage: reset_garage(); break;
    case SettingsTab::Mods: break; // Nothing has a default.
    case SettingsTab::Saves: restore_defaults(ui::get_config(saves_id)); break;
    case SettingsTab::Driving:
        restore_defaults(ui::get_config(ui::general::id));
        restore_defaults(ui::get_config(driving_id));
        break;
    case SettingsTab::Controls: break; // Has its own per-device reset.
    case SettingsTab::Cheats: restore_defaults(ui::get_config(cheats_id)); break;
    }
}
void create_driving_settings() {
    auto& driving = recompui::config::create_config_tab("Driving", driving_id, false);
    for (const auto& pedal : {std::string("throttle"), std::string("brake")}) {
        const std::string label = pedal == "throttle" ? "Throttle" : "Brake";
        driving.add_enum_option(pedal + "_mode", label,
            pedal == "throttle" ?
                "Button: full power or nothing, like the original game. Analog: squeeze the right trigger for as much power as you want. The normal button still works." :
                "Button: full braking or nothing, like the original game. Analog: squeeze the left trigger for as much braking as you want. The normal button still works.",
            {{0, "Digital", "Button"}, {1, "Analog"}}, 0u);
        driving.add_enum_option(pedal + "_axis", label + " input",
            "Which trigger or stick works this pedal. If it also does something else in the game, clear that binding in Controls.",
            {{0, "None"}, {5, "Left trigger (LT)", "Left trigger"}, {6, "Right trigger (RT)", "Right trigger"},
             {1, "Left stick X"}, {2, "Left stick Y"}, {3, "Right stick X"}, {4, "Right stick Y"}},
            pedal == "throttle" ? 6u : 5u);
        driving.add_bool_option(pedal + "_negative", label + ": reverse stick direction",
            "Use the other half of a stick's travel. Leave off for triggers.", false);
        driving.add_number_option(pedal + "_deadzone", label + " deadzone",
            "How far to press before the pedal responds. Raise it if the pedal acts on its own.", 0, 0.95, 0.01, 2, false, 0.05);
        driving.add_number_option(pedal + "_saturation", label + " full-press point",
            "How far to press for full power. Lower it if your trigger never quite reaches full.",
            0.05, 1, 0.01, 2, false, 1);
        for (const auto* suffix : {"_axis", "_negative", "_deadzone", "_saturation"})
            driving.add_option_hidden_dependency(pedal + suffix, pedal + "_mode", 0u);
    }
    driving.add_enum_option("haptics", "Rumble",
        "Original shakes like the console's Rumble Pak. Enhanced lets you feel the road, sliding tires, crashes and gear changes, "
        "in the triggers too if your controller has motors there.",
        {{0, "Original"}, {1, "Enhanced"}}, 0u);
    driving.add_number_option("wheel_rotation", "Turn for full lock",
        "How far you turn a steering wheel, from full left to full right, in degrees. Lower makes the steering quicker.", 270, 900, 10, 0, false, 540);
    driving.add_number_option("wheel_range", "Your wheel's range",
        "How far your wheel can turn from stop to stop, in degrees. It is set in the wheel's own software, and is 900 for most.", 180, 1440, 10, 0, false, 900);
    driving.add_number_option("wheel_gain", "Force feedback", "How strongly the wheel pulls. 0% turns its motor off.", 0, 100, 5, 0, true, 70);
    driving.add_number_option("wheel_least", "Weakest force",
        "Raise it if small forces do not move your wheel. Lower it if the wheel rattles in the middle.", 0, 30, 1, 0, true, 0);
    driving.add_bool_option("wheel_reverse", "Reverse the force", "Turn this on if the wheel pulls away from the middle instead of back to it.", false);
    driving.add_enum_option("keyboard_seat", "Keyboard in two-player races",
        "Automatic: whoever has no gamepad. With two gamepads it works player 1's car too. Everywhere else, every device works.",
        {{0, "Auto", "Automatic"}, {1, "Shared", "With player 1's gamepad"}, {2, "First", "Player 1"}, {3, "Second", "Player 2"}}, 0u);
    driving.add_bool_option("swap_players", "Swap the two players",
        "Gives player 1's controls to player 2 and the other way round.", false);
    driving.add_enum_option("handling", "Handling",
        "Authentic is the original game's car. Balanced makes a slide easier to feel and to catch, and straightens some of the original's rounding.",
        {{0, "Authentic"}, {1, "Balanced"}}, 0u);
    const std::vector<recomp::config::ConfigOptionEnumOption> levels{{0, "Off"}, {1, "Low"}, {2, "High"}};
    driving.add_enum_option("abs", "Anti-lock brakes",
        "Keeps the wheels turning under hard braking, so you can still steer. Low allows more slip than High.", levels, 0u);
    driving.add_enum_option("traction_control", "Traction control",
        "Holds back engine power when the driven wheels spin, most of all in corners.", levels, 0u);
    driving.add_enum_option("stability_control", "Stability control",
        "Helps to straighten the car when it starts to spin.", levels, 0u);
    driving.add_number_option("steering_linearity", "Steering curve",
        "1 is the original. Higher values make small stick movements gentler; full lock stays the same.", 1, 2.5, 0.1, 1, false, 1);
    driving.add_number_option("speed_sensitivity", "Steering at speed",
        "How much the steering lock shrinks as you go faster. 1 is the original; lower keeps more lock.", 0.7, 1.3, 0.05, 2, false, 1);
    for (const char* id : {"handling", "abs", "traction_control", "stability_control", "steering_linearity", "speed_sensitivity"})
        driving.add_option_change_callback(id, [](ConfigValueVariant, ConfigValueVariant, recomp::config::OptionChangeContext) { publish_driving(); });
    driving.set_load_callback(publish_driving);
}
namespace {
using EnumOptions = std::vector<recomp::config::ConfigOptionEnumOption>;
// Menus offer the useful values. A value saved by hand or by an older version
// stays selectable, so opening settings never hides or changes it.
EnumOptions with_saved(EnumOptions options, int saved, const std::string& suffix = {}) {
    const auto value = uint32_t(saved);
    if (std::ranges::none_of(options, [&](const auto& option) { return option.value == value; }))
        options.emplace_back(value, std::to_string(value) + suffix);
    return options;
}
void create_graphics_settings() {
    auto& page = recompui::config::create_config_tab("Graphics", graphics_id, true);
    const auto saved = graphics::snapshot();
    page.external_storage = true; // graphics.json remains owned by the SDL host.
    page.add_enum_option("fullscreen", "Window mode", "Play in a window or fill the screen. F11 switches at any time.",
        {{0, "Windowed"}, {1, "Fullscreen"}}, 0u);
    page.add_bool_option(reset_window_mode_id, "", "", false, /*hidden=*/true);
    page.add_enum_option("resolution", "Resolution",
        "How sharp the 3D picture is. Auto matches your window and suits most people. "
        "Dynamic lowers it by itself while the game would otherwise run slowly. "
        "1x is the original console's resolution. Lower this first if the game runs slowly.",
        with_saved({{0, "Auto"}, {uint32_t(graphics::dynamic_resolution), "Dynamic"}, {1, "1x"}, {2, "2x"}, {3, "3x"}, {4, "4x"}, {6, "6x"}, {8, "8x"}}, saved.resolution, "x"), 0u);
    EnumOptions multipliers;
    for (uint32_t i = 1; i <= 8; ++i) multipliers.emplace_back(i, std::to_string(i) + "x");
    page.add_enum_option("dynamic_least", "Dynamic: lowest", "Dynamic resolution never goes below this.", multipliers, 1u);
    page.add_enum_option("dynamic_most", "Dynamic: highest", "Dynamic resolution never goes above this. 4x suits a 1080p screen.", multipliers, 4u);
    page.add_number_option("dynamic_budget", "Dynamic: graphics time",
        "How much of each picture's time your graphics card may use before the resolution falls, in percent.", 50, 95, 5, 0, false, 85);
    for (const char* id : {"dynamic_least", "dynamic_most", "dynamic_budget"}) {
        std::vector<ConfigValueVariant> fixed{0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u};
        page.add_option_hidden_dependency(id, "resolution", fixed);
    }
    page.add_enum_option("aspect", "Aspect ratio",
        "Widescreen fills your window and shows more of the track at the sides. Original keeps the 4:3 picture.",
        {{1, "Window", "Widescreen"}, {0, "Original", "Original 4:3"}}, 1u);
    page.add_enum_option("hud", "HUD position",
        "Where the map, speedometer and lap times sit in widescreen. Standard moves them out towards the sides, "
        "but keeps them in easy view on very wide monitors. Screen edges pushes them all the way out. Centered keeps the original layout.",
        {{1, "16:9", "Standard"}, {2, "Full", "Screen edges"}, {0, "Original", "Centered"}}, 1u);
    page.add_option_hidden_dependency("hud", "aspect", 0u);

    using Rate = graphics::FrameRateMode;
    page.add_enum_option("rate_mode", "Frame rate",
        "How smooth the game looks. 30 fps is the original. Match screen draws a picture for every refresh of your screen. "
        "The game plays the same and at the same speed with each of them. Menus go up to 60 fps, from the next time they open.",
        {{Rate::Original, "Original", "30 fps"}, {Rate::Display, "Match screen"}, {Rate::Custom, "Custom"}},
        uint32_t(Rate::Display));
    // Whole numbers suit a slider. A saved fraction such as 59.94 keeps fine steps.
    const bool fraction = saved.custom_rate != std::round(saved.custom_rate);
    page.add_number_option("rate", "Custom frames per second",
        "The frame rate to aim for in races. Higher needs a faster computer.",
        30, std::max(360.0, std::ceil(saved.custom_rate)), fraction ? 0.001 : 1, fraction ? 3 : 0, false, 60);
    page.add_option_hidden_dependency("rate", "rate_mode", Rate::Original, Rate::Display);
    page.add_enum_option("samples", "Anti-aliasing",
        "Softens jagged edges (MSAA). Higher is smoother but needs more graphics power. Stays off if your graphics card does not support it.",
        {{1, "Off"}, {2, "2x"}, {4, "4x"}, {8, "8x"}}, 1u);
    page.add_enum_option("anisotropic_filtering", "Texture sharpness at an angle",
        "Keeps the road and signs clear where you see them at a slant, instead of shimmering (anisotropic filtering). "
        "Lower this if the game runs slowly.",
        {{1, "Off"}, {2, "2x"}, {4, "4x"}, {8, "8x"}, {16, "16x"}}, 16u);
    page.add_bool_option("texture_packs", "Use texture packs",
        "Replaces the original's textures with those of the packs below. Put packs in the texture-packs folder of your data folder.", true);

    page.add_enum_option("detail", "Track and car detail",
        "How much detail you see in the distance. Enhanced stops cars and track dropping detail and shows scenery further ahead. "
        "Maximum shows much more and needs a faster computer. Custom lets you set each part yourself.",
        {{0, "Original"}, {1, "Enhanced"}, {2, "Maximum"}, {custom_detail, "Custom"}}, 0u);
    page.add_option_change_callback("detail", on_detail_change);
    page.add_enum_option("draw_distance", "View distance",
        "How far ahead cars and scenery appear. Unlimited shows as much of the course as it can: it can be very slow and distant scenery may flicker.",
        with_saved({{1, "Original"}, {2, "2x"}, {4, "4x"}, {8, "8x"},
            {uint32_t(visibility::unlimited_draw_distance), "Unlimited"}}, saved.draw_distance, "x"), 1u);
    page.add_bool_option("full_car_detail", "Full car detail", "Distant cars keep their best-looking model.", false);
    page.add_bool_option("full_track_detail", "Full track detail",
        "Distant track and scenery keep their best-looking model. To see further ahead, raise View distance.", false);
    for (const auto* id : {"draw_distance", "full_car_detail", "full_track_detail"})
        page.add_option_hidden_dependency(id, "detail", 0u, 1u, 2u);

    page.add_enum_option("renderer", "Renderer",
        "Who draws the races. Classic is the console's picture at your resolution. Modern draws the same courses and cars anew: real light and shadow, "
        "reflections, lamps that light the road and no pop-in. It needs a faster graphics card. Menus stay as they are.",
        {{0, "Classic"}, {1, "Modern"}}, 0u);
    const render3d::Choices modern;
    page.add_enum_option("modern_samples", "Smooth edges", "Against jagged edges in the Modern renderer. More is smoother and slower.",
        {{1, "Off"}, {2, "2x"}, {4, "4x"}, {8, "8x"}}, uint32_t(modern.samples));
    page.add_enum_option("modern_shadows", "Shadows", "How sharp the shadows of the sun and the moon are.",
        {{0, "Off"}, {1, "Low"}, {2, "Medium"}, {3, "High"}}, uint32_t(modern.shadows));
    page.add_bool_option("modern_occlusion", "Soft shade", "Darkens corners and the ground under cars and trees.", modern.occlusion);
    page.add_bool_option("modern_reflections", "Live reflections", "Cars and wet roads mirror what is around them.", modern.reflections);
    for (const auto* id : {"modern_samples", "modern_shadows", "modern_occlusion", "modern_reflections"})
        page.add_option_hidden_dependency(id, "renderer", 0u);

    page.add_enum_option("post_processing", "Picture effects",
        "Adds glowing lights, richer colors and a feel of speed to races and replays. Balanced is subtle, Cinematic is strong. "
        "Races look best with the Modern race display, which is drawn on top of them.",
        {{0, "Off"}, {1, "Balanced"}, {2, "Cinematic"}, {3, "Custom"}}, 0u);
    const postfx::Choices effects;
    page.add_number_option("bloom_intensity", "Glow", "How much bright lights, the sun and reflections glow.", 0, 100, 5, 0, true, effects.bloom);
    page.add_enum_option("tone_mapping", "Color curve",
        "How bright parts fade to white. Film (ACES) has strong contrast, Soft (AgX) is gentler and keeps colors natural.",
        {{0, "Original"}, {1, "Film"}, {2, "Soft"}}, uint32_t(effects.tone_mapping));
    page.add_number_option("motion_blur_strength", "Speed blur", "Streaks at the edges of the screen above 80 mph. The middle stays sharp.", 0, 100, 5, 0, true, effects.motion_blur);
    page.add_number_option("color_grading", "Color mood", "Warm mornings, crisp days and cool nights.", 0, 100, 5, 0, true, effects.grading);
    page.add_number_option("sharpening", "Sharpening", "Brings out fine detail.", 0, 100, 5, 0, true, effects.sharpening);
    page.add_number_option("vignette", "Dark corners", "Darkens the corners of the picture a little.", 0, 100, 5, 0, true, effects.vignette);
    for (const auto* id : {"bloom_intensity", "tone_mapping", "motion_blur_strength", "color_grading", "sharpening", "vignette"})
        page.add_option_hidden_dependency(id, "post_processing", 0u, 1u, 2u);

    page.add_enum_option("filtering", "Final image scaling",
        "How the finished picture is fitted to your window. Smooth suits most people. Sharp keeps hard pixels. Pixel keeps pixels even in size.",
        {{1, "Linear", "Smooth"}, {0, "Nearest", "Sharp"}, {2, "Pixel"}}, 1u);
    page.add_enum_option("precision", "Color precision",
        "High can reduce color banding. This is not HDR. Takes effect after you restart the application.",
        {{0, "Auto"}, {1, "Standard"}, {2, "High"}}, 0u);
    page.update_option_enum_details("precision", "Needs restart");
    page.set_load_callback(refresh_settings);
    page.set_save_callback(apply_graphics);
}
EnumOptions weather_options() {
    // The ROM's weather records, see src/game_race_load.cpp.
    return {{0, "Course default", "Course"}, {1, "Day"}, {2, "Day fog"}, {3, "Night"}, {4, "Night fog"}, {5, "Morning"}, {6, "Morning fog"},
        {7, "Rain (Day)", "Rain day"}, {8, "Rain (Night)", "Rain night"}};
}
void create_race_settings() {
    auto& race = recompui::config::create_config_tab("Race", race_id, false);
    EnumOptions laps{{0, "Course default", "Default"}};
    for (const uint32_t count : {1, 2, 3, 4, 5, 10, 15, 20}) laps.emplace_back(count, std::to_string(count));
    race.add_enum_option("quick_race_laps", "Laps",
        "How long your next Arcade Race or Time Attack is. Default uses each track's own number. "
        "Winning an Arcade Race can only earn a car with Default or 2 to 5 laps. "
        "The track menu may still show the original number.",
        with_saved(laps, graphics::snapshot().quick_race_laps), 0u);
    race.add_bool_option("mirrored_course", "Mirrored course",
        "Flips the track of your next Quick Race left to right.", false);
    race.add_enum_option("weather", "Weather",
        "The light, fog and lamps of your next race. Default is what the track was made for. A track that was made for the night stays dark by day. "
        "Rain makes the road slippery: brake earlier. Drops, spray and wet reflections need the Modern renderer.",
        weather_options(), 0u);
    race.add_enum_option("countdown", "Countdown",
        "How long the start lights take. Instant goes at once.",
        {{0, "Full", "Original"}, {1, "Short"}, {2, "Instant"}}, 0u);
    race.add_number_option("rival_pace", "Rival pace",
        "How fast the computer drivers aim to go, in percent of the original. Changes how hard it is to win.", 70, 130, 5, 0, false, 100);
    race.add_bool_option("catch_up", "Rivals wait and catch up",
        "In the original, rivals ease off when you fall far behind and push when you get ahead. Turn this off for a straight fight.", true);
    race.add_enum_option("menu_speed", "Menu speed",
        "How fast the game's own menus change pages and cars. Fast takes half the time. Instant does not wait at all.",
        {{0, "Original"}, {1, "Fast", "Fast 2x"}, {2, "Instant"}}, 0u);
    race.add_bool_option("showroom", "Look around cars",
        "Where the menus show a car, drag with the mouse or push the right stick to look around it. The wheel or a click of the left stick comes closer. "
        "E or X revs the engine, V switches the headlights and B the brake lights. Cars are then chosen only with the left stick, the D-pad or the arrow keys.", false);
    race.add_bool_option("replay_director", "Direct replays",
        "Adds a bar to replays: go to any moment, play from 0.1x to 4x speed and follow any car. Turn this off for the original replay controls.", true);
    store_live_settings(race);
}
void create_saves_settings() {
    auto& saves = recompui::config::create_config_tab("Saves", saves_id, false);
    saves.add_bool_option("native_saves", "Save by itself",
        "Saves your career, track records and ghosts after each race, in files of their own. Turn this off to save only on the game's Controller Pak pages.", true);
    saves.add_enum_option("auto_ghost", "Ghost in Time Attack",
        "Races you against the fastest saved ghost of the track and number of laps.", {{0, "None"}, {1, "Fastest"}}, 1u);
    saves.add_bool_option("save_replays", "Save replays", "Keeps every finished Quick Race and two-player race to watch again.", true);
    for (const char* id : {"auto_ghost", "save_replays"}) saves.add_option_disable_dependency(id, "native_saves", false);
    saves.add_enum_option("career_points", "Career points",
        "How many career points a Championship race earns. More takes you up the ranking faster.", {{100, "Original"}, {150, "1.5x"}, {200, "2x"}}, 100u);
    saves.add_bool_option("fast_results", "Skip results at once",
        "One press of A after a race goes past every page of results.", false);
    store_live_settings(saves);
}
void create_view_settings() {
    auto& view = recompui::config::create_config_tab("View", view_id, false);
    view.add_enum_option("hud_style", "Race display",
        "Classic is the original's speedometer and map. Modern is drawn at your screen's own resolution, with more to see. "
        "Minimal shows only your speed and gear. Two-player races always use Classic.",
        {{0, "Classic"}, {1, "Modern"}, {2, "Minimal"}}, 0u);
    view.add_bool_option("hud_delta", "Live time difference", "Shows how far you are ahead of or behind your best lap, or the ghost you race.", true);
    view.add_bool_option("hud_radar", "Nearby cars", "Shows cars beside and behind you when they come close.", true);
    view.add_bool_option("hud_telemetry_bars", "Pedals and grip", "Shows your throttle, brake, steering and how close the tires are to sliding.", false);
    for (const char* id : {"hud_delta", "hud_radar", "hud_telemetry_bars"}) view.add_option_hidden_dependency(id, "hud_style", 0u, 2u);
    view.add_enum_option("hud_units", "Units", "For the Modern and Minimal display. Game option follows the original's own setting.",
        {{0, "Game option"}, {1, "km/h"}, {2, "mph"}}, 0u);
    view.add_option_hidden_dependency("hud_units", "hud_style", 0u);
    view.add_enum_option("performance_overlay", "Performance display",
        "Shows frames per second in the corner. Detailed adds a graph, the graphics card's time and the resolution in use. F12 switches at any time.",
        {{0, "Off"}, {1, "Compact"}, {2, "Detailed"}}, 0u);

    view.add_number_option("fov_offset", "Field of view", "Makes the view wider or narrower, in degrees. 0 is the original.", -15, 25, 1, 0, false, 0);
    view.add_number_option("speed_fov", "Widen with speed", "Opens the view as you go faster, for a stronger feel of speed.", 0, 100, 5, 0, true, 0);
    view.add_number_option("camera_sway", "Lean in corners", "The view moves and leans with the car in fast corners.", 0, 100, 5, 0, true, 0);
    view.add_number_option("camera_shake", "Shake on bumps", "The view shakes over kerbs and when you hit something.", 0, 100, 5, 0, true, 0);
    view.add_number_option("chase_distance", "Distance behind the car", "For the view from behind the car. 100% is the original.", 60, 160, 5, 0, true, 100);
    view.add_number_option("chase_height", "Height", "Raises or lowers the view from behind the car, in centimeters.", -60, 150, 5, 0, false, 0);
    view.add_number_option("chase_pitch", "Tilt", "Tilts the view from behind the car up or down, in degrees.", -10, 10, 1, 0, false, 0);
    view.add_number_option("chase_stiffness", "Follow speed", "How closely the view follows when the car turns. 100% is the original; lower swings out more.", 50, 300, 10, 0, true, 100);

    view.add_enum_option("mirror", "Rear-view mirror", "Original shows it on the hood view only.",
        {{0, "Original"}, {1, "Always"}, {2, "Off"}}, 0u);
    view.add_enum_option("mirror_size", "Mirror size", "", {{0, "Small"}, {1, "Medium"}, {2, "Large"}}, 1u);
    view.add_number_option("mirror_fov", "Mirror angle", "Shows more or less in the mirror, in degrees. 0 is the original.", -10, 30, 1, 0, false, 0);
    view.add_bool_option("mirror_detail", "Detailed mirror",
        "The mirror shows the scenery, cars and distance of the main view. Needs a faster computer. Fully used from the next race you load.", false);
    for (const char* id : {"mirror_size", "mirror_fov", "mirror_detail"}) view.add_option_hidden_dependency(id, "mirror", 2u);
    view.add_enum_option("split_layout", "Split screen",
        "How two players share the screen. Automatic puts the views side by side on a wide screen and one above the other otherwise.",
        {{0, "Auto", "Automatic"}, {1, "Stacked"}, {2, "SideBySide", "Side by side"}}, 0u);
    view.add_bool_option("split_detail", "Full detail for two players",
        "Shows tire marks, smoke, and cars and tracks in full in both views. The original leaves them out. Fully used from the next race you load.", true);
    store_live_settings(view);
}
void create_audio_settings() {
    auto& sound = recompui::config::create_config_tab("Audio", audio_id, false);
    sound.add_enum_option("audio_engine", "Audio engine",
        "Original is the console's own mix, which drops tires, crashes and rivals when much happens at once. "
        "Modern plays everything at once in full quality, with real echo in tunnels.",
        {{0, "Original"}, {1, "Modern"}}, 0u);
    sound.add_number_option("master_volume", "Overall volume", "How loud the whole game is.", 0, 100, 5, 0, true, 100);
    sound.add_number_option("music_volume", "Music", "On top of the volume in the game's own options.", 0, 100, 5, 0, true, 100);
    sound.add_number_option("engine_volume", "Engines", "Engines and gear changes of all cars.", 0, 100, 5, 0, true, 100);
    sound.add_number_option("effects_volume", "Effects", "Tires, crashes, scenery and menu sounds.", 0, 100, 5, 0, true, 100);
    store_live_settings(sound);
}
void create_experience_settings() {
    auto& page = recompui::config::create_config_tab("Experience", experience_id, false);
    page.external_storage = true; // Worked out from the other settings.
    page.add_enum_option(experience_id, "Experience",
        "Authentic plays and looks like the 1999 game. Modern turns on the sharper picture, new race display, livelier cameras and driving aids. "
        "Handheld is Modern for a small screen and a battery, such as a Steam Deck. Your own changes become Custom, which is kept while you look at the others. Changes everything at once, on every tab.",
        {{uint32_t(presets::Preset::Authentic), "Authentic"}, {uint32_t(presets::Preset::Modern), "Modern"}, {uint32_t(presets::Preset::Handheld), "Handheld"},
         {uint32_t(presets::Preset::Custom), "Custom"}}, uint32_t(presets::Preset::Custom));
    page.add_option_change_callback(experience_id,
        [](ConfigValueVariant value, ConfigValueVariant, recomp::config::OptionChangeContext context) {
            if (refreshing || context != recomp::config::OptionChangeContext::Permanent) return;
            choose_experience(presets::Preset(std::get<uint32_t>(value)));
        });
}
constexpr std::initializer_list<const char*> location_ids{
    "unlock_hawaii", "unlock_les_gets", "unlock_las_vegas", "unlock_new_zealand", "unlock_lisbon",
    "unlock_rome", "unlock_sydney", "unlock_zurich", "unlock_kyoto", "unlock_black_forest"};
void create_cheat_settings() {
    auto& cheats = recompui::config::create_config_tab("Cheats", cheats_id, false);
    cheats.external_storage = true; // Session-only: never load or write cheats.json.
    cheats.set_load_callback(seed_cheats);
    for (const auto& entry : wdc::cheats::catalog) {
        cheats.add_bool_option(entry.id, entry.name, entry.description, false);
        cheats.add_option_change_callback(entry.id,
            [cheat = entry.cheat](ConfigValueVariant value, ConfigValueVariant, recomp::config::OptionChangeContext context) {
                if (context == recomp::config::OptionChangeContext::Permanent)
                    wdc::cheats::set_enabled(cheat, std::get<bool>(value));
            });
    }
    // All tracks already covers each location, so those switches rest while it is on.
    std::vector<ConfigValueVariant> all_tracks{true};
    for (const auto* id : location_ids) cheats.add_option_disable_dependency(id, "unlock_tracks", all_tracks);
}

// Pages: what the player sees. Storage stays with the configs above.
std::vector<PageOption> options(recomp::config::Config& config, std::initializer_list<const char*> ids) {
    std::vector<PageOption> result;
    for (const auto* id : ids) result.push_back({&config, id});
    return result;
}
// Pressing a button changes the list at once, so the rows stay and take new texts.
void create_pack_rows(recompui::ContextId context, recompui::Element* parent) {
    using namespace recompui;
    struct Row { Container* row; Label* label; Toggle* toggle; std::string name; };
    texture_packs::rescan();
    auto* content = context.create_element<Container>(parent, FlexDirection::Column, JustifyContent::FlexStart);
    content->set_padding_left(12);
    content->set_padding_right(12);
    content->set_gap(8);
    content->set_as_navigation_container(NavigationType::Vertical);
    const auto found = texture_packs::packs();
    auto* hint = context.create_element<Label>(content, found.empty() ?
        "No texture packs found. Put a folder or .rtz file in " + texture_packs::directory().string() :
        std::string("The first pack wins where two replace the same texture. These buttons need no Apply."), LabelStyle::Small);
    hint->set_color(theme::color::TextA80);
    auto rows = std::make_shared<std::vector<Row>>();
    const auto show = [rows] {
        const auto packs = texture_packs::packs();
        for (size_t i = 0; i < rows->size() && i < packs.size(); ++i) {
            auto& row = (*rows)[i];
            row.name = packs[i].name;
            row.label->set_text(packs[i].name + (packs[i].problem.empty() ? "" : " - " + packs[i].problem));
            if (row.toggle->is_checked() != packs[i].enabled) row.toggle->set_checked(packs[i].enabled);
        }
    };
    for (size_t i = 0; i < found.size(); ++i) {
        auto* row = context.create_element<Container>(content, FlexDirection::Row, JustifyContent::FlexStart);
        row->set_gap(12);
        row->set_align_items(AlignItems::Center);
        row->set_as_navigation_container(NavigationType::Horizontal);
        auto* label = context.create_element<Label>(row, found[i].name, LabelStyle::Small);
        label->set_width(360);
        auto* toggle = context.create_element<Toggle>(row, ToggleSize::Medium);
        rows->push_back({row, label, toggle, found[i].name});
        // `show` also sets the switch. set_enabled ignores a value that is there already.
        toggle->add_checked_callback([rows, show, i](bool on) {
            texture_packs::set_enabled((*rows)[i].name, on);
            show();
        });
        for (const int places : {-1, 1}) {
            auto* button = context.create_element<Button>(row, places < 0 ? "Up" : "Down", ButtonStyle::Tertiary, ButtonSize::Medium);
            button->set_enabled(places < 0 ? i > 0 : i + 1 < found.size());
            button->add_pressed_callback([rows, show, i, places] {
                texture_packs::move((*rows)[i].name, places);
                show();
            });
        }
    }
    show();
}
void create_audio_pack_row(recompui::ContextId context, recompui::Element* parent) {
    using namespace recompui;
    const auto found = audio_packs::rescan();
    auto* content = context.create_element<Container>(parent, FlexDirection::Column, JustifyContent::FlexStart);
    content->set_padding_left(12);
    content->set_padding_right(12);
    content->set_gap(12);
    std::vector<SelectOption> options{{"None", ""}};
    std::string problems;
    const auto chosen = audio_packs::selected();
    for (const auto& pack : found) {
        options.emplace_back(pack.name, pack.name);
        if (!pack.problem.empty()) problems += "\n" + pack.name + ": " + pack.problem;
    }
    // A folder that went away stays chosen until the player picks another.
    if (!chosen.empty() && std::ranges::find(found, chosen, &audio_packs::Pack::name) == found.end()) options.emplace_back(chosen + " (missing)", chosen);
    auto* select = context.create_element<Select>(content, options, chosen);
    select->add_change_callback([](SelectOption& option, int) { audio_packs::select(option.value); });
    auto* hint = context.create_element<Label>(content, (found.empty() ?
        "No sound packs found. Put a folder in " + pack_files::utf8(audio_packs::directory()) :
        std::string("Your own music and engine sounds. Needs Modern sound.")) + problems, LabelStyle::Small);
    hint->set_color(theme::color::TextA80);
}
void create_dump_row(recompui::ContextId context, recompui::Element* parent) {
    using namespace recompui;
    auto* row = context.create_element<Container>(parent, FlexDirection::Row, JustifyContent::SpaceBetween);
    row->set_padding_left(12);
    row->set_padding_right(12);
    row->set_max_width(560);
    row->set_align_items(AlignItems::Center);
    context.create_element<Label>(row, "Save textures for pack makers, until you close the game", LabelStyle::Small);
    auto* toggle = context.create_element<Toggle>(row, ToggleSize::Medium);
    toggle->set_checked(texture_packs::dumping());
    toggle->add_checked_callback([](bool on) { texture_packs::set_dumping(on); });
}
PageLayout graphics_page() {
    auto& config = recompui::config::get_config(graphics_id);
    return {"Choose how the game looks. Highlight a setting to see what it does.\n\nPress Apply to use your changes. Experience changes at once.", {
        {"Experience", options(recompui::config::get_config(experience_id), {experience_id})},
        {"Screen", options(config, {"fullscreen", "resolution", "dynamic_least", "dynamic_most", "dynamic_budget", "aspect", "hud"})},
        {"Quality", options(config, {"rate_mode", "rate", "samples", "anisotropic_filtering", "detail",
            "draw_distance", "full_car_detail", "full_track_detail"})},
        {"Renderer", options(config, {"renderer", "modern_samples", "modern_shadows", "modern_occlusion", "modern_reflections"})},
        {"Picture effects", options(config, {"post_processing", "bloom_intensity", "tone_mapping", "motion_blur_strength",
            "color_grading", "sharpening", "vignette"})},
        {"Texture packs", options(config, {"texture_packs"}), "", false, create_pack_rows},
        {"", options(config, {"filtering", "precision"}), "advanced settings", false, create_dump_row},
    }};
}
PageLayout view_page() {
    auto& config = recompui::config::get_config(view_id);
    return {"Choose what you see while you race. Changes are saved straight away and show at once.", {
        {"Race display", options(config, {"hud_style", "hud_delta", "hud_radar", "hud_telemetry_bars", "hud_units", "performance_overlay"})},
        {"Camera", options(config, {"fov_offset", "speed_fov", "camera_sway", "camera_shake"})},
        {"Behind the car", options(config, {"chase_distance", "chase_height", "chase_pitch", "chase_stiffness"})},
        {"Mirror", options(config, {"mirror", "mirror_size", "mirror_fov", "mirror_detail"})},
        {"Two players", options(config, {"split_layout", "split_detail"})},
    }};
}
PageLayout audio_page() {
    auto& config = recompui::config::get_config(audio_id);
    return {"Set how the game sounds. Changes are saved straight away and you hear them at once.", {
        {"Volume", options(config, {"master_volume", "music_volume", "engine_volume", "effects_volume"})},
        {"Sound", options(config, {"audio_engine"})},
        {"Sound pack", {}, "", false, create_audio_pack_row},
    }};
}
PageLayout race_page() {
    return {"Start any race from here, or set up your next one. Changes are saved straight away and used from the next race you start.", {
        {"Race now", {}, "", false, create_hub_rows},
        {"Quick Race", options(recompui::config::get_config(race_id), {"quick_race_laps", "mirrored_course"})},
        {"Conditions", options(recompui::config::get_config(race_id), {"weather", "countdown"})},
        {"Rivals", options(recompui::config::get_config(race_id), {"rival_pace", "catch_up"})},
        {"Opponents", options(grid_config, {grid_enabled_id}), "", false, create_grid_rows},
        {"Game menus", options(recompui::config::get_config(race_id), {"menu_speed", "showroom"})},
        {"Replays", options(recompui::config::get_config(race_id), {"replay_director"})},
    }, {}, create_hub_side};
}
PageLayout driving_page() {
    namespace general = recompui::config::general;
    auto& pad = recompui::config::get_config(general::id);
    auto& pedals = recompui::config::get_config(driving_id);
    auto advanced = options(pedals, {"throttle_axis", "throttle_negative", "throttle_deadzone", "throttle_saturation",
        "brake_axis", "brake_negative", "brake_deadzone", "brake_saturation"});
    advanced.insert(advanced.begin(), {&pad, general::options::background_input_mode, "Controller when in background",
        "Keep reading your controller while another window is in front. The keyboard is not affected."});
    return {"Choose how your controller feels on the road. Changes are saved straight away. The car and steering settings are used from the next race you start.\n\nTo change which button does what, open Controls.", {
        {"Controller", {
            {&pedals, "haptics"},
            {&pad, general::options::rumble_strength, "Rumble strength", "How strongly your controller shakes. Set to 0% to turn rumble off."},
            {&pad, general::options::joystick_deadzone, "Stick deadzone",
                "How far to move the stick before the car steers. Raise it if the car drifts to one side by itself."}}},
        {"Car", options(pedals, {"handling", "abs", "traction_control", "stability_control"})},
        {"Steering", options(pedals, {"steering_linearity", "speed_sensitivity"})},
        {"Pedals", options(pedals, {"throttle_mode", "brake_mode"})},
        {"Two players", options(pedals, {"keyboard_seat", "swap_players"})},
        {"", options(pedals, {"wheel_rotation", "wheel_range", "wheel_gain", "wheel_least", "wheel_reverse"}), "steering wheel", false, create_wheel_rows},
        {"", std::move(advanced), "advanced settings"},
    }, {&pad, &pedals}};
}
PageLayout cheats_page() {
    auto& config = recompui::config::get_config(cheats_id);
    return {"Everything here starts off and is forgotten when you close the application.\n\n"
            "Turning an unlock off brings back your real progress. Leave and reopen a game menu to see a change.", {
        {"Unlock", options(config, {"unlock_gt1_cars", "unlock_gt2_cars", "unlock_gt1_events",
            "unlock_gt2_events", "unlock_challenger", "unlock_interceptor", "unlock_tracks"}), "", true},
        {"", options(config, location_ids), "tracks by location", true},
        {"Championship", options(config, {"infinite_restarts", "race_select", "mirror_championship", "show_ending"}), "", true},
        {"Cars", options(config, {"small_cars", "invisible_cars", "pink_cars", "black_cars", "evilrob"}), "", true},
        {"Camera and effects", options(config, {"top_down_camera", "cinematic_camera", "retro_graphics", "super_blur",
            "red_skidmarks", "clear_scene"}), "", true},
    }};
}
}
void create_settings() {
    namespace ui = recompui::config;
    // Visible tabs, in SettingsTab order.
    add_settings_page("Graphics", graphics_page_id, graphics_page);
    add_settings_page("View", "view-page", view_page);
    add_settings_page("Audio", "audio-page", audio_page);
    add_settings_page("Race", race_page_id, race_page, [] { grid_selects.fill(nullptr); grid_rows = nullptr; close_hub(); });
    add_settings_page("Online", online_page_id, online_page);
    add_settings_page("Garage", "garage-page", garage_page, close_garage);
    add_settings_page("Mods", "mods-page", mods_page, close_mods);
    add_settings_page("Saves", saves_page_id, [] { return saves_page(recompui::config::get_config(saves_id)); }, close_saves);
    add_settings_page("Driving", "driving-page", driving_page);
    ui::create_controls_tab();
    add_settings_page("Cheats", "cheats-page", cheats_page);
    // RecompFrontend gives every config a plain list tab. The pages above show
    // these options instead, so those tabs stay hidden.
    create_experience_settings();
    create_graphics_settings();
    create_view_settings();
    create_audio_settings();
    create_race_settings();
    create_saves_settings();
    create_driving_settings();
    ui::create_general_tab({.has_rumble_strength = true});
    create_cheat_settings();
    for (const auto& id : {std::string(experience_id), std::string(graphics_id), std::string(view_id), std::string(audio_id), std::string(race_id), std::string(saves_id), std::string(driving_id), ui::general::id, std::string(cheats_id)})
        ui::set_tab_visible(id, false);
    create_grid_settings();
    create_garage_settings();
}
}
