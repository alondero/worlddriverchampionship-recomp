#include "saves_page.h"
#include "game_names.h"
#include "leaderboard_page.h"
#include "native_saves.h"
#include "elements/ui_button.h"
#include "elements/ui_container.h"
#include "elements/ui_label.h"
#include <array>
#include <cstdio>
#include <ctime>
#include <memory>
#include <mutex>

namespace wdc::ui {
namespace {
using namespace recompui;
namespace store = wdc::saves;

std::string count(int value, const char* one, const char* many) { return std::to_string(value) + " " + (value == 1 ? one : many); }
std::string number(int32_t value) { // 1,234,567
    std::string text = std::to_string(value);
    for (int at = int(text.size()) - 3; at > 0; at -= 3) text.insert(size_t(at), ",");
    return text;
}
std::string date(int64_t seconds) {
    const std::time_t time = std::time_t(seconds);
    const std::tm* local = std::localtime(&time); // only this thread uses it
    char text[32];
    return local && std::strftime(text, sizeof text, "%Y-%m-%d", local) ? text : "";
}

// A few lines of a long list, with texts and buttons that change in place: an
// element is never removed while one of its own buttons runs.
struct Line {
    std::string id;                         // empty for an unused line
    std::string text;
    std::array<std::string, 3> actions{};   // what its buttons say; empty for none
};
class List : public std::enable_shared_from_this<List> {
public:
    using Read = std::function<std::vector<Line>()>;
    using Act = std::function<void(const std::string& id, int action)>; // the last action deletes, after a second press
    static constexpr int shown = 6;

    List(std::string none, Read read_lines, Act act_on) : empty(std::move(none)), read(std::move(read_lines)), act(std::move(act_on)) {}
    void create(ContextId context, Element* parent) {
        auto* content = context.create_element<Container>(parent, FlexDirection::Column, JustifyContent::FlexStart);
        content->set_padding_left(12);
        content->set_padding_right(12);
        content->set_gap(8);
        content->set_as_navigation_container(NavigationType::Vertical);
        note = context.create_element<Label>(content, LabelStyle::Small);
        note->set_color(theme::color::TextA80);
        const auto self = weak_from_this();
        for (int i = 0; i < shown; ++i) {
            auto& row = rows[size_t(i)];
            row.element = context.create_element<Container>(content, FlexDirection::Row, JustifyContent::FlexStart);
            row.element->set_gap(12);
            row.element->set_align_items(AlignItems::Center);
            row.element->set_as_navigation_container(NavigationType::Horizontal);
            row.label = context.create_element<Label>(row.element, LabelStyle::Small);
            row.label->set_width(500);
            row.label->set_flex_shrink(0);
            for (int action = 0; action < int(row.buttons.size()); ++action) {
                auto* button = context.create_element<Button>(row.element, "", ButtonStyle::Tertiary, ButtonSize::Medium);
                button->set_white_space(WhiteSpace::Nowrap);
                button->add_pressed_callback([self, i, action] { if (const auto list = self.lock()) list->pressed(i, action); });
                row.buttons[size_t(action)] = button;
            }
        }
        pages = context.create_element<Container>(content, FlexDirection::Row, JustifyContent::FlexStart);
        pages->set_gap(12);
        pages->set_align_items(AlignItems::Center);
        pages->set_as_navigation_container(NavigationType::Horizontal);
        for (const int by : {-1, 1}) {
            auto* button = context.create_element<Button>(pages, by < 0 ? "Newer" : "Older", ButtonStyle::Tertiary, ButtonSize::Medium);
            button->add_pressed_callback([self, by] { if (const auto list = self.lock()) list->turn(by); });
            (by < 0 ? newer : older) = button;
        }
        show();
    }
    void show() {
        const auto lines = read();
        const int last = lines.empty() ? 0 : int(lines.size() - 1) / shown;
        page = std::clamp(page, 0, last);
        note->set_text(!message.empty() ? message : lines.empty() ? empty : std::string{});
        note->set_display(lines.empty() || !message.empty() ? Display::Block : Display::None);
        for (int i = 0; i < shown; ++i) {
            auto& row = rows[size_t(i)];
            const size_t at = size_t(page * shown + i);
            row.line = at < lines.size() ? lines[at] : Line{};
            display(row.element, !row.line.id.empty());
            row.label->set_text(row.line.text);
            for (size_t action = 0; action < row.buttons.size(); ++action) {
                const auto& text = row.line.actions[action];
                display(row.buttons[action], !text.empty());
                row.buttons[action]->set_text(row.line.id == asked && !asked.empty() && action + 1 == row.buttons.size() ? "Really delete?" : text);
            }
        }
        display(pages, last > 0);
        newer->set_enabled(page > 0);
        older->set_enabled(page < last);
    }
    std::string message;

private:
    struct Row {
        Container* element = nullptr;
        Label* label = nullptr;
        std::array<Button*, 3> buttons{};
        Line line;
    };
    static void display(Element* element, bool on) { element->set_display(on ? Display::Flex : Display::None); }
    void turn(int by) {
        page += by;
        asked.clear();
        message.clear();
        show();
    }
    void pressed(int i, int action) {
        const std::string id = rows[size_t(i)].line.id;
        if (id.empty()) return;
        message.clear();
        const bool deletes = action + 1 == int(rows[0].buttons.size());
        if (deletes && asked != id) {
            asked = id;
        } else {
            asked.clear();
            act(id, action);
        }
        show();
    }
    std::string empty, asked;
    Read read;
    Act act;
    std::array<Row, shown> rows;
    Label* note = nullptr;
    Container* pages = nullptr;
    Button* newer = nullptr;
    Button* older = nullptr;
    int page = 0;
};
std::shared_ptr<List> drivers, ghost_list, replay_list;
std::mutex notice_mutex;
std::string notice;                         // about a file that was dropped on the window

// Shows races that come in while the page is open.
class Library : public Element {
public:
    Library(ResourceId rid, Element* parent) : Element(rid, parent, Events(EventType::Update)) { queue_update(); }
protected:
    std::string_view get_type_name() override { return "RaceLibrary"; }
    void process_event(const Event& event) override {
        if (event.type != EventType::Update) return;
        std::string text;
        {
            std::lock_guard lock(notice_mutex);
            text.swap(notice);
        }
        const auto now = store::store().changes();
        if ((now != seen || !text.empty()) && ghost_list && replay_list) {
            seen = now;
            if (!text.empty()) ghost_list->message = text;
            ghost_list->show();
            replay_list->show();
        }
        queue_update();
    }
private:
    uint64_t seen = store::store().changes();
};

std::string active() { return saves_actions.active_profile ? saves_actions.active_profile() : std::string{}; }
std::string waiting() { return saves_actions.waiting_profile ? saves_actions.waiting_profile() : std::string{}; }

std::vector<Line> driver_lines() {
    std::vector<Line> lines;
    const auto now = active(), next = waiting();
    for (const auto& profile : store::store().profiles()) {
        const auto info = profile.info();
        const int cups = info.won(0) + info.won(1) + info.won(2);
        std::string text = info.name + "  -  rank " + std::to_string(info.rank) + ", " + number(info.points) + " points, " +
            count(cups, "cup", "cups") + ", " + count(info.seconds / 3600, "hour", "hours") + " raced";
        const bool current = profile.id == now;
        if (current) text += "  (in use)";
        else if (profile.id == next) text += "  (from the main menu on)";
        lines.push_back({profile.id, text, {current || profile.id == next ? "" : "Continue", "", current ? "" : "Delete"}});
    }
    return lines;
}
void act_on_driver(const std::string& id, int action) {
    if (action == 0 && saves_actions.continue_profile) saves_actions.continue_profile(id);
    else if (action == 2 && !store::store().remove(id)) drivers->message = "This driver could not be deleted.";
}
std::vector<Line> race_lines(ghosts::Kind kind) {
    std::vector<Line> lines;
    for (const auto& entry : store::store().library(kind)) {
        const auto& r = entry.recording;
        const std::string text = ghosts::time_text(r.total_ms) + "  " + ghosts::describe_track(entry.race) + ", " + count(entry.race.laps, "lap", "laps") + "  -  " +
            std::string(car_names[size_t(entry.race.car)]) + "  -  " + (entry.elsewhere ? "rival " : "") + r.player + ", " + date(r.created) + (r.authentic() ? "" : "  (own rules)");
        lines.push_back({entry.file, text, {kind == ghosts::Kind::Ghost ? "Race" : "", "Watch", "Delete"}});
    }
    return lines;
}
void act_on_race(ghosts::Kind kind, const std::string& file, int action) {
    auto& list = *(kind == ghosts::Kind::Ghost ? ghost_list : replay_list);
    if (action == 2) {
        if (!store::store().remove(kind, file)) list.message = "It could not be deleted.";
        return;
    }
    if (!saves_actions.play) return;
    if (const auto problem = saves_actions.play(kind, file, action == 1); !problem.empty()) list.message = "It cannot be used: " + problem + ".";
    else if (saves_actions.leave_settings) saves_actions.leave_settings();
}

void create_drivers(ContextId context, Element* parent) {
    drivers = std::make_shared<List>("No driver yet. Yours appears here once a team has signed you.", driver_lines, act_on_driver);
    drivers->create(context, parent);
    auto* row = context.create_element<Container>(parent, FlexDirection::Row, JustifyContent::FlexStart);
    row->set_padding_left(12);
    row->set_padding_top(8);
    auto* button = context.create_element<Button>(row, "Import from Controller Pak", ButtonStyle::Secondary, ButtonSize::Medium);
    button->set_white_space(WhiteSpace::Nowrap);
    button->add_pressed_callback([] {
        const auto result = store::store().import_pak(saves_actions.controller_pak);
        drivers->message = !result.problem.empty() ? "Nothing was imported: " + result.problem + "." :
            result.drivers ? "Imported " + count(result.drivers, "driver", "drivers") + " and the track records." :
            result.known ? "Its drivers are all here already." : "It has no driver. Track records were imported.";
        drivers->show();
    });
}
void create_races(ContextId context, Element* parent, ghosts::Kind kind) {
    const bool ghost = kind == ghosts::Kind::Ghost;
    auto& list = ghost ? ghost_list : replay_list;
    list = std::make_shared<List>(ghost ? "No ghosts yet. Finish a Time Attack to save one." : "No replays yet. Finish a Quick Race or a two-player race to save one.",
        [kind] { return race_lines(kind); }, [kind](const std::string& file, int action) { act_on_race(kind, file, action); });
    list->create(context, parent);
    if (!ghost) return;
    context.create_element<Library>(parent);
    auto* row = context.create_element<Container>(parent, FlexDirection::Row, JustifyContent::FlexStart);
    row->set_padding_left(12);
    row->set_padding_top(8);
    auto* button = context.create_element<Button>(row, "Open folder", ButtonStyle::Secondary, ButtonSize::Medium);
    button->set_white_space(WhiteSpace::Nowrap);
    button->add_pressed_callback([] { if (saves_actions.open_folder) saves_actions.open_folder(store::store().folder(ghosts::Kind::Ghost)); });
}
}

std::string import_races(const std::vector<std::filesystem::path>& files) {
    std::string text;
    for (const auto& file : files) {
        const auto result = store::store().import_race(file);
        text = !result.problem.empty() ? "The file was not added: " + result.problem + "." :
            std::string(result.kind == ghosts::Kind::Ghost ? "Added a ghost of " : "Added a replay of ") + ghosts::time_text(result.total_ms) + ".";
    }
    std::lock_guard lock(notice_mutex);
    notice = text;
    return text;
}

PageLayout saves_page(recomp::config::Config& config) {
    return {"Your game is saved by itself: drivers, track records, ghosts and replays. There is room for as many as you like.\n\n"
            "Continue another driver here, or race and watch what you saved.\n\n"
            "To add a friend's ghost, drop its file on the window. To share yours, send the file from the folder.", {
        {"Drivers", {}, "", false, create_drivers},
        {"Ghosts", {}, "", false, [](ContextId context, Element* parent) { create_races(context, parent, ghosts::Kind::Ghost); }},
        {"Replays", {}, "", false, [](ContextId context, Element* parent) { create_races(context, parent, ghosts::Kind::Replay); }},
        {"Online times", {}, "online times", false, create_leaderboard},
        {"Online settings", {}, "online settings", false, create_leaderboard_settings},
        {"Saving", {{&config, "native_saves"}, {&config, "auto_ghost"}, {&config, "save_replays"}}},
        {"Career", {{&config, "career_points"}, {&config, "fast_results"}}},
    }};
}
void close_saves() {
    drivers.reset();
    ghost_list.reset();
    replay_list.reset();
}
}
