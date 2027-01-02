#include "garage_page.h"
#include "game_names.h"
#include "game_tuning.h"
#include "mod_manager.h"
#include "librecomp/game.hpp"
#include "elements/ui_button.h"
#include "elements/ui_container.h"
#include "elements/ui_label.h"
#include "elements/ui_select.h"
#include <array>
#include <cmath>
#include <cstdlib>

namespace wdc::ui {
namespace {
using recomp::config::Config;
static_assert(car_names.size() == size_t(tuning::models) && track_names.size() == size_t(tuning::tracks));
// Holds what the sliders show. The setups themselves are kept by src/game_tuning.cpp.
Config config("Garage", "garage");
int car = 0, track = tuning::every_track;
bool showing = false;                       // the sliders follow the store, not the player
recompui::Label* summary{};
recompui::Label* origin{};
// Setups that mods bring for the chosen car. The buttons stay and take new texts.
constexpr size_t most_modded = 8;
struct Modded { recompui::Button* button = nullptr; tuning::Setup setup; };
std::array<Modded, most_modded> modded;
recompui::Element* modded_row{};

tuning::Setup shown() {
    tuning::Setup setup;
    for (const auto& setting : tuning::settings()) setting.of(setup) = int(std::lround(std::get<double>(config.get_option_value(setting.id))));
    return setup;
}
std::string percent(float share) { return std::to_string(int(std::lround(share * 100.0f))) + "%"; }
std::string speed(float metres) { // in both units, as the game's own option is not known here
    return std::to_string(int(std::lround(metres * 3.6f))) + " km/h (" + std::to_string(int(std::lround(metres * 2.236936f))) + " mph)";
}
void describe() {
    if (!summary) return;
    const auto model = tuning::model(recomp::get_rom(), car);
    if (!model) return summary->set_text("");
    const auto tuned = tuning::apply(shown(), model->car);
    const auto now = tuning::summarize(tuned, model->engine), before = tuning::summarize(model->car, model->engine);
    std::string text = "Top speed " + speed(now.fastest);
    if (const int more = int(std::lround((now.fastest - before.fastest) * 3.6f))) text += "\n" + std::to_string(std::abs(more)) + " km/h " + (more > 0 ? "faster" : "slower") + " than stock";
    text += "\nEach gear up to";
    for (int i = 0; i < tuned.gear_count; ++i) text += (i ? ", " : " ") + std::to_string(int(std::lround(now.top_speed[size_t(i)] * 3.6f)));
    text += " km/h\nFront share: brakes " + percent(tuning::front_share(tuned.brake)) + ", downforce " + percent(tuning::front_share(tuned.downforce));
    summary->set_text(text);
}
void show() {
    showing = true;
    const auto setup = tuning::setup_for(car, track);
    for (const auto& setting : tuning::settings())
        if (const double value = setting.of(setup); std::get<double>(config.get_option_value(setting.id)) != value) config.update_option_value(setting.id, value);
    showing = false;
    if (origin) origin->set_text(track == tuning::every_track ? "Used on every track without a setup of its own." :
        tuning::own_setup(car, track) ? "This track has its own setup." : "As on every track. Change something to give this track its own setup.");
    if (modded_row) {
        const auto found = mods::tunings(car);
        modded_row->set_display(found.empty() ? recompui::Display::None : recompui::Display::Flex);
        for (size_t i = 0; i < most_modded; ++i) {
            modded[i].button->set_display(i < found.size() ? recompui::Display::Flex : recompui::Display::None);
            if (i >= found.size()) continue;
            modded[i].button->set_text(found[i].name);
            modded[i].setup = found[i].setup;
        }
    }
    describe();
}
void changed() {
    if (showing) return;
    tuning::set(car, track, shown());
    show();
}
void use(tuning::Preset preset) {
    tuning::set(car, track, tuning::preset(preset));
    show();
}
void create_choices(recompui::ContextId context, recompui::Element* parent) {
    using namespace recompui;
    auto* content = context.create_element<Container>(parent, FlexDirection::Column, JustifyContent::FlexStart);
    content->set_padding_left(12);
    content->set_padding_right(12);
    content->set_gap(12);
    content->set_as_navigation_container(NavigationType::Vertical);
    const auto row = [&] {
        auto* result = context.create_element<Container>(content, FlexDirection::Row, JustifyContent::FlexStart);
        result->set_gap(16);
        result->set_align_items(AlignItems::Center);
        result->set_as_navigation_container(NavigationType::Horizontal);
        return result;
    };
    const auto choice = [&](Element* parent_row, std::vector<SelectOption> options, int selected, float width, int& target) {
        auto* cell = context.create_element<Container>(parent_row, FlexDirection::Column, JustifyContent::FlexStart);
        cell->set_width(width);
        context.create_element<Select>(cell, std::move(options), std::to_string(selected))->add_change_callback([&target](SelectOption& option, int) {
            target = std::stoi(option.value);
            show();
        });
    };
    auto* choices = row();
    std::vector<SelectOption> cars, places{{"Every track", std::to_string(tuning::every_track)}};
    for (size_t i = 0; i < car_names.size(); ++i) cars.emplace_back(car_names[i], std::to_string(i));
    for (size_t i = 0; i < track_names.size(); ++i) places.emplace_back(track_names[i], std::to_string(i));
    choice(choices, std::move(cars), car, 300, car);
    choice(choices, std::move(places), track, 220, track);
    origin = context.create_element<Label>(content, LabelStyle::Small);
    origin->set_color(theme::color::TextA80);
    auto* presets = row();
    for (const auto& [name, preset] : {std::pair{"Reset car to stock", tuning::Preset::Stock}, {"High downforce", tuning::Preset::Technical},
             {"Low drag", tuning::Preset::Fast}, {"Loose", tuning::Preset::Loose}})
    {
        auto* button = context.create_element<Button>(presets, name, ButtonStyle::Tertiary, ButtonSize::Medium);
        button->set_white_space(WhiteSpace::Nowrap);
        button->add_pressed_callback([preset] { use(preset); });
    }
    auto* from_mods = row();
    from_mods->set_flex_wrap(FlexWrap::Wrap);
    context.create_element<Label>(from_mods, "From mods", LabelStyle::Small)->set_color(theme::color::TextA80);
    for (size_t i = 0; i < most_modded; ++i) {
        auto* button = context.create_element<Button>(from_mods, "", ButtonStyle::Tertiary, ButtonSize::Medium);
        button->set_white_space(WhiteSpace::Nowrap);
        button->add_pressed_callback([i] {
            tuning::set(car, track, modded[i].setup);
            show();
        });
        modded[i].button = button;
    }
    modded_row = from_mods;
}
void create_summary(recompui::ContextId context, recompui::Element* parent) {
    using namespace recompui;
    summary = context.create_element<Label>(parent, LabelStyle::Small);
    summary->set_line_height(28);
    summary->set_margin_top(24);
    show();
}
std::vector<PageOption> sliders(std::initializer_list<const char*> ids) {
    std::vector<PageOption> result;
    for (const auto* id : ids) result.push_back({&config, id});
    return result;
}
}

void create_garage_settings() {
    const auto text = [](std::string_view id) -> std::pair<std::string, std::string> {
        if (id == "front_spring") return {"Front springs", "Stiffer springs make the front react faster. Softer ones keep more hold over bumps."};
        if (id == "rear_spring") return {"Rear springs", "Stiffer springs help the car turn in. Softer ones keep the rear calm."};
        if (id == "front_damper") return {"Front dampers", "How much the front resists moving up and down. With softer springs the dampers can only go so far."};
        if (id == "rear_damper") return {"Rear dampers", "How much the rear resists moving up and down. With softer springs the dampers can only go so far."};
        if (id == "ride_height") return {"Ride height (mm)", "Higher or lower than the car's own. A low car leans less."};
        if (id == "front_downforce") return {"Front downforce", "Presses the front wheels down at speed. More turns better and costs top speed."};
        if (id == "rear_downforce") return {"Rear downforce", "Presses the rear wheels down at speed. More keeps the car steady and costs top speed."};
        if (id == "final_drive") return {"Final drive", "More is a short gearing, which pulls away faster. Less is a tall one, with a higher top speed."};
        if (id == "brake_balance") return {"Brake balance", "More moves the braking to the front, which is stable. Less moves it to the rear, which helps the car turn."};
        if (id == "brake_pressure") return {"Brake pressure", "How hard the brakes bite. Strong brakes lock the wheels sooner."};
        if (id == "steering_lock") return {"Steering lock", "How far the front wheels turn."};
        return {"Gear " + std::string(id.substr(5)), "More pulls harder in this gear, less takes it further. Cars without this gear ignore it."};
    };
    for (const auto& setting : tuning::settings()) {
        const auto [name, description] = text(setting.id);
        config.add_number_option(setting.id, name, description, setting.least, setting.most, 1, 0, std::string_view(setting.id) != "ride_height", 0);
        config.add_option_change_callback(setting.id, [](recomp::config::ConfigValueVariant, recomp::config::ConfigValueVariant, recomp::config::OptionChangeContext) { changed(); });
    }
}
PageLayout garage_page() {
    if (!summary) { // not when the page only asks which configs it has
        car = tuning::last_model();
        track = tuning::every_track;
    }
    return {"Set up each car you drive. Changes are saved and used from the next race you start. Replays and ghosts keep the setup they were driven with.", {
        {"Car", {}, "", false, [](recompui::ContextId context, recompui::Element* parent) { create_choices(context, parent); show(); }},
        {"Gearing", sliders({"final_drive"})},
        {"Air", sliders({"front_downforce", "rear_downforce"})},
        {"Suspension", sliders({"front_spring", "rear_spring", "front_damper", "rear_damper", "ride_height"})},
        {"Brakes and steering", sliders({"brake_balance", "brake_pressure", "steering_lock"})},
        {"", sliders({"gear_1", "gear_2", "gear_3", "gear_4", "gear_5", "gear_6", "gear_7"}), "each gear"},
    }, {}, create_summary};
}
void close_garage() {
    summary = origin = nullptr;
    modded_row = nullptr;
    modded = {};
    tuning::save();
}
void reset_garage() {
    tuning::forget(car, track);
    show();
}
}
