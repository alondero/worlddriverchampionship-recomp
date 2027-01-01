#include "hub_page.h"
#include "game_names.h"
#include "graphics_config.h"
#include "librecomp/game.hpp"
#include "race_hub.h"
#include "elements/ui_button.h"
#include "elements/ui_container.h"
#include "elements/ui_label.h"
#include "elements/ui_select.h"
#include <bit>
#include <cstdio>

namespace wdc::ui {
namespace {
static_assert(car_names.size() == size_t(hub::cars) && track_names.size() == size_t(hub::venues));
// Kept until the application closes.
hub::Choice choice{.mode = warp::Mode::Arcade};
recompui::Label* note{};
recompui::Label* facts{};
recompui::Button* start{};
recompui::Container* layout_cell{};

const char* problem_text(hub::Problem problem) {
    switch (problem) {
    case hub::Problem::None: return "Starts at once and ends the race you are in. Laps, weather and opponents are set below.";
    case hub::Problem::Locked: return "You have not won this car yet. The Cheats tab can unlock it.";
    default: return "This race does not exist.";
    }
}
void show() {
    if (!note) return;
    const auto open = hub::open_cars();
    const auto problem = hub::check(choice, open.value_or(0));
    note->set_text(open ? problem_text(problem) : "Wait until the game's menus have opened once.");
    start->set_enabled(open && problem == hub::Problem::None);
}
void show_course() {
    const int number = hub::number(choice.course).value_or(1);
    mapped_course = number;
    mapped_mirrored = graphics::snapshot().race.mirrored;
    if (!facts) return;
    const auto line = hub::line(recomp::get_rom(), number);
    const auto name = std::string(track_names[size_t(choice.course.venue)]) + " " + char('A' + choice.course.layout) + (choice.course.reversed ? ", reversed" : "");
    char length[64] = "";
    if (line.length > 0) std::snprintf(length, sizeof(length), "\n%.2f km (%.2f miles)", double(line.length) / 1000, double(line.length) / 1609.344);
    facts->set_text(name + length);
}
recompui::Container* cell(recompui::ContextId context, recompui::Element* row, float width) {
    auto* result = context.create_element<recompui::Container>(row, recompui::FlexDirection::Column, recompui::JustifyContent::FlexStart);
    result->set_width(width);
    return result;
}
template <typename Change>
void select(recompui::ContextId context, recompui::Element* parent, std::vector<recompui::SelectOption> options, int selected, Change change) {
    context.create_element<recompui::Select>(parent, std::move(options), std::to_string(selected))->add_change_callback([change](recompui::SelectOption& option, int) {
        change(std::stoi(option.value));
        show();
    });
}
// A layout and a direction in one list, which depends on the place.
void create_layouts(recompui::ContextId context) {
    const int ways = hub::layouts(choice.course.venue);
    if (choice.course.layout >= ways) choice.course.layout = 0;
    std::vector<recompui::SelectOption> options;
    for (int i = 0; i < 2 * ways; ++i)
        options.emplace_back("Layout " + std::string(1, char('A' + i % ways)) + (i >= ways ? " reversed" : ""), std::to_string(i));
    select(context, layout_cell, std::move(options), choice.course.layout + (choice.course.reversed ? ways : 0), [ways](int value) {
        choice.course.layout = value % ways;
        choice.course.reversed = value >= ways;
        show_course();
    });
}
}

void create_hub_rows(recompui::ContextId context, recompui::Element* parent) {
    using namespace recompui;
    // The page opens with a race that can start.
    if (const auto open = hub::open_cars().value_or(0); open != 0 && !(open >> choice.car & 1)) choice.car = std::countr_zero(open);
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
    auto* course = row();
    std::vector<SelectOption> venues, cars;
    for (size_t i = 0; i < track_names.size(); ++i) venues.emplace_back(track_names[i], std::to_string(i));
    select(context, cell(context, course, 220), std::move(venues), choice.course.venue, [](int value) {
        choice.course.venue = value;
        auto now = get_current_context();
        layout_cell->clear_children();
        create_layouts(now);
        show_course();
    });
    layout_cell = cell(context, course, 240);
    create_layouts(context);

    auto* drive = row();
    const auto open = hub::open_cars();
    for (size_t i = 0; i < car_names.size(); ++i)
        cars.emplace_back(std::string(car_names[i]) + (open && !(*open >> i & 1) ? " (locked)" : ""), std::to_string(i));
    select(context, cell(context, drive, 300), std::move(cars), choice.car, [](int value) { choice.car = value; });
    select(context, cell(context, drive, 220), {{"Ask at the start", "0"}, {"Automatic", "1"}, {"Manual", "2"}}, int(choice.gearbox), [](int value) { choice.gearbox = warp::Gearbox(value); });

    auto* last = row();
    select(context, cell(context, last, 220), {{"Arcade Race", std::to_string(int(warp::Mode::Arcade))}, {"Time Attack", std::to_string(int(warp::Mode::TimeAttack))},
        {"Practice", std::to_string(int(warp::Mode::Practice))}}, int(choice.mode), [](int value) { choice.mode = warp::Mode(value); });
    start = context.create_element<Button>(last, "Start race", ButtonStyle::Primary, ButtonSize::Medium);
    start->set_white_space(WhiteSpace::Nowrap);
    start->add_pressed_callback([] {
        const auto request = hub::request(choice, hub::open_cars().value_or(0));
        if (request && hub_actions.start) hub_actions.start(*request);
    });
    note = context.create_element<Label>(content, LabelStyle::Small);
    note->set_color(theme::color::TextA80);
    show();
}
void create_hub_side(recompui::ContextId context, recompui::Element* parent) {
    using namespace recompui;
    auto* map = context.create_element<Element>(parent, 0u, course_map_tag, false);
    map->set_display(Display::Block);
    map->set_width(100, Unit::Percent);
    map->set_height(300);
    map->set_margin_top(20);
    facts = context.create_element<Label>(parent, LabelStyle::Small);
    facts->set_line_height(28);
    facts->set_margin_top(12);
    show_course();
}
void close_hub() {
    note = facts = nullptr;
    start = nullptr;
    layout_cell = nullptr;
}
}
