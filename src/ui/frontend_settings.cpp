#include "frontend.h"
#include "frontend_settings.h"
#include "settings_page.h"
#include "render_cadence.h"
#include "game_cheats.h"
#include "game_grid.h"
#include "game_visibility.h"
#include "recompui/config.h"
#include "elements/ui_container.h"
#include "elements/ui_label.h"
#include "elements/ui_select.h"
#include <algorithm>
#include <cmath>

namespace wdc::ui {
namespace {
using recomp::config::ConfigValueVariant;
constexpr const char* graphics_id = "graphics";
constexpr const char* reset_window_mode_id = "reset_window_mode";
constexpr const char* race_id = "race";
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
    // USA ROM model order (tools/rom/warp_catalog.py), with shorter menu labels.
    constexpr std::array<const char*, wdc::grid::car_count> names{
        "Rage 512 Evo C", "Rage 512 Evo B", "Rage 512 Evo A",
        "Reeds R12 Manta C", "Reeds R12 Manta B", "Reeds R12 Manta A",
        "Stallion SR C", "Stallion SR B", "Stallion SR A",
        "Elan Swift TT C", "Elan Swift TT B", "Elan Swift TT A",
        "Furio LS B", "Furio LS A", "Ram Venom GTR B", "Ram Venom GTR A", "EXR Challenger A",
        "Hayai N70 C", "Hayai N70 B", "Hayai N70 A",
        "Lance Scorcher GT C", "Lance Scorcher GT B", "Lance Scorcher GT A",
        "Elan Scorpion C", "Elan Scorpion B", "Elan Scorpion A",
        "McCloud F-Type B", "McCloud F-Type A", "Panzer Batraye GT B", "Panzer Batraye GT A",
        "Rage 996 GTR B", "Rage 996 GTR A", "M-K Phantom R A", "EXR Mystic A", "Falcon Interceptor A",
    };
    std::vector<recomp::config::ConfigOptionEnumOption> cars{{wdc::grid::original, original_key, "Any car"}};
    for (uint32_t i = 0; i < names.size(); ++i) cars.emplace_back(i, std::to_string(i), names[i]);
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
void apply_graphics() {
    auto& page = recompui::config::get_config(graphics_id);
    auto integer = [&](const char* id) { return int(std::get<uint32_t>(page.get_option_value(id))); };
    auto settings = graphics::snapshot();
    settings.resolution = integer("resolution");
    settings.aspect = integer("aspect");
    settings.hud = integer("hud");
    settings.frame_rate = graphics::FrameRateMode(integer("rate_mode"));
    settings.custom_rate = std::get<double>(page.get_option_value("rate"));
    settings.samples = integer("samples");
    settings.filtering = integer("filtering");
    settings.precision = integer("precision");
    settings.fullscreen = integer("fullscreen") != 0;
    settings.full_car_detail = std::get<bool>(page.get_option_value("full_car_detail"));
    settings.full_track_detail = std::get<bool>(page.get_option_value("full_track_detail"));
    settings.draw_distance = integer("draw_distance");
    const bool reset_window_mode = std::get<bool>(page.get_option_value(reset_window_mode_id));
    sync(page, reset_window_mode_id, false);
    request_settings(settings, reset_window_mode);
}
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
    sync(page, "aspect", uint32_t(s.aspect));
    sync(page, "hud", uint32_t(s.hud));
    sync(page, "rate_mode", uint32_t(s.frame_rate));
    sync(page, "rate", s.custom_rate);
    sync(page, "samples", uint32_t(s.samples));
    sync(page, "filtering", uint32_t(s.filtering));
    sync(page, "precision", uint32_t(s.precision));
    sync(page, "fullscreen", uint32_t(s.fullscreen));
    sync(page, "full_car_detail", s.full_car_detail);
    sync(page, "full_track_detail", s.full_track_detail);
    sync(page, "draw_distance", uint32_t(s.draw_distance));
    sync(page, "detail", detail_preset(s));
    sync(recompui::config::get_config(race_id), "quick_race_laps", uint32_t(s.quick_race_laps));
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
    case SettingsTab::Race:
        restore_defaults(ui::get_config(race_id));
        resetting_grid = true;
        restore_defaults(grid_config);
        resetting_grid = false;
        for (auto* select : grid_selects) if (select) select->set_selection(original_key);
        grid_config.save_config();
        break;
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
        "1x is the original console's resolution. Lower this first if the game runs slowly.",
        with_saved({{0, "Auto"}, {1, "1x"}, {2, "2x"}, {3, "3x"}, {4, "4x"}, {6, "6x"}, {8, "8x"}}, saved.resolution, "x"), 0u);
    page.add_enum_option("aspect", "Aspect ratio",
        "Widescreen fills your window and shows more of the track at the sides. Original keeps the 4:3 picture.",
        {{1, "Window", "Widescreen"}, {0, "Original", "Original 4:3"}}, 1u);
    page.add_enum_option("hud", "HUD position",
        "Where the map, speedometer and lap times sit in widescreen. Standard moves them out towards the sides, "
        "but keeps them in easy view on very wide monitors. Screen edges pushes them all the way out. Centered keeps the original layout.",
        {{1, "16:9", "Standard"}, {2, "Full", "Screen edges"}, {0, "Original", "Centered"}}, 1u);
    page.add_option_hidden_dependency("hud", "aspect", 0u);

    using Rate = graphics::FrameRateMode;
    EnumOptions rates{{Rate::Original, "Original", "30 fps"}, {Rate::Native60, "60 fps"},
        {Rate::InterpolateDisplay, "Match screen"}, {Rate::InterpolateCustom, "Custom"}};
    // These only repeat frames, so they are offered only to files that use one.
    if (saved.frame_rate == Rate::LegacyDisplay || saved.frame_rate == Rate::LegacyCustom) {
        rates.emplace_back(Rate::LegacyDisplay, "Legacy display");
        rates.emplace_back(Rate::LegacyCustom, "Legacy custom");
    }
    page.add_enum_option("rate_mode", "Frame rate",
        "How smooth races look. 30 fps is the original. Match screen adds in-between frames in single-player races without changing how the game plays. "
        "60 fps runs the race itself twice as often, starting with your next race. "
        "Everything except 30 fps is experimental.", rates, uint32_t(Rate::Original));
    page.add_option_change_callback("rate_mode",
        [](ConfigValueVariant value, ConfigValueVariant, recomp::config::OptionChangeContext) {
            recompui::config::get_config(graphics_id).update_option_enum_details("rate_mode",
                std::get<uint32_t>(value) == uint32_t(Rate::Original) ? "" : "Experimental");
        });
    // Whole numbers suit a slider. A saved fraction such as 59.94 keeps fine steps.
    const bool fraction = saved.custom_rate != std::round(saved.custom_rate);
    page.add_number_option("rate", "Custom frames per second",
        "The frame rate to aim for in races. Higher needs a faster computer.",
        30, std::max(360.0, std::ceil(saved.custom_rate)), fraction ? 0.001 : 1, fraction ? 3 : 0, false, 60);
    page.add_option_hidden_dependency("rate", "rate_mode", Rate::Original, Rate::Native60,
        Rate::InterpolateDisplay, Rate::LegacyDisplay);
    page.add_enum_option("samples", "Anti-aliasing",
        "Softens jagged edges (MSAA). Higher is smoother but needs more graphics power. Stays off if your graphics card does not support it.",
        {{1, "Off"}, {2, "2x"}, {4, "4x"}, {8, "8x"}}, 1u);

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
        "Distant track keeps its best-looking model. To see further ahead, raise View distance.", false);
    for (const auto* id : {"draw_distance", "full_car_detail", "full_track_detail"})
        page.add_option_hidden_dependency(id, "detail", 0u, 1u, 2u);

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
void create_race_settings() {
    auto& race = recompui::config::create_config_tab("Race", race_id, false);
    race.external_storage = true; // Saved in graphics.json by the SDL host.
    EnumOptions laps{{0, "Course default", "Default"}};
    for (const uint32_t count : {1, 2, 3, 4, 5, 10, 15, 20}) laps.emplace_back(count, std::to_string(count));
    race.add_enum_option("quick_race_laps", "Laps",
        "How long your next Arcade Race or Time Attack is. Default uses each track's own number. "
        "Winning an Arcade Race can only earn a car with Default or 2 to 5 laps. "
        "The track menu may still show the original number.",
        with_saved(laps, graphics::snapshot().quick_race_laps), 0u);
    race.add_option_change_callback("quick_race_laps",
        [](ConfigValueVariant value, ConfigValueVariant, recomp::config::OptionChangeContext context) {
            if (refreshing || context != recomp::config::OptionChangeContext::Permanent) return;
            auto settings = graphics::snapshot();
            settings.quick_race_laps = int(std::get<uint32_t>(value));
            request_settings(settings);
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
PageLayout graphics_page() {
    auto& config = recompui::config::get_config(graphics_id);
    return {"Choose how the game looks. Highlight a setting to see what it does.\n\nPress Apply to use your changes.", {
        {"Screen", options(config, {"fullscreen", "resolution", "aspect", "hud"})},
        {"Quality", options(config, {"rate_mode", "rate", "samples", "detail",
            "draw_distance", "full_car_detail", "full_track_detail"})},
        {"", options(config, {"filtering", "precision"}), "advanced settings"},
    }};
}
PageLayout race_page() {
    return {"Set up your next race. Changes are saved straight away and used from the next race you start.", {
        {"Quick Race", options(recompui::config::get_config(race_id), {"quick_race_laps"})},
        {"Opponents", options(grid_config, {grid_enabled_id}), "", false, create_grid_rows},
    }};
}
PageLayout driving_page() {
    namespace general = recompui::config::general;
    auto& pad = recompui::config::get_config(general::id);
    auto& pedals = recompui::config::get_config(driving_id);
    auto advanced = options(pedals, {"throttle_axis", "throttle_negative", "throttle_deadzone", "throttle_saturation",
        "brake_axis", "brake_negative", "brake_deadzone", "brake_saturation"});
    advanced.insert(advanced.begin(), {&pad, general::options::background_input_mode, "Controller when in background",
        "Keep reading your controller while another window is in front. The keyboard is not affected."});
    return {"Choose how your controller feels on the road. Changes are saved straight away.\n\nTo change which button does what, open Controls.", {
        {"Controller", {
            {&pad, general::options::rumble_strength, "Rumble strength", "How strongly your controller shakes. Set to 0% to turn rumble off."},
            {&pad, general::options::joystick_deadzone, "Stick deadzone",
                "How far to move the stick before the car steers. Raise it if the car drifts to one side by itself."}}},
        {"Pedals", options(pedals, {"throttle_mode", "brake_mode"})},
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
    add_settings_page("Race", "race-page", race_page, [] { grid_selects.fill(nullptr); grid_rows = nullptr; });
    add_settings_page("Driving", "driving-page", driving_page);
    ui::create_controls_tab();
    add_settings_page("Cheats", "cheats-page", cheats_page);
    // RecompFrontend gives every config a plain list tab. The pages above show
    // these options instead, so those tabs stay hidden.
    create_graphics_settings();
    create_race_settings();
    create_driving_settings();
    ui::create_general_tab({.has_rumble_strength = true});
    create_cheat_settings();
    for (const auto& id : {std::string(graphics_id), std::string(race_id), std::string(driving_id), ui::general::id, std::string(cheats_id)})
        ui::set_tab_visible(id, false);
    create_grid_settings();
}
}
