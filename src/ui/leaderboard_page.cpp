#include "leaderboard_page.h"
#include "game_names.h"
#include "leaderboard_client.h"
#include "saves_page.h"
#include "elements/ui_button.h"
#include "elements/ui_container.h"
#include "elements/ui_label.h"
#include "elements/ui_select.h"
#include "elements/ui_text_input.h"
#include "elements/ui_toggle.h"
#include <array>

namespace wdc::ui {
namespace {
using namespace recompui;
namespace online = wdc::leaderboard;

constexpr int shown = 10, black_forest = 9;
// Kept until the application closes.
online::Query query{};
bool chosen = false;
int layouts(int place) { return place == black_forest ? 2 : 3; }

Container* row_of(ContextId context, Element* parent) {
    auto* row = context.create_element<Container>(parent, FlexDirection::Row, JustifyContent::FlexStart);
    row->set_gap(12);
    row->set_align_items(AlignItems::Center);
    row->set_as_navigation_container(NavigationType::Horizontal);
    return row;
}
Container* column_of(ContextId context, Element* parent) {
    auto* content = context.create_element<Container>(parent, FlexDirection::Column, JustifyContent::FlexStart);
    content->set_padding_left(12);
    content->set_padding_right(12);
    content->set_gap(8);
    content->set_as_navigation_container(NavigationType::Vertical);
    return content;
}
template <typename Change>
void select(ContextId context, Element* parent, float width, std::vector<SelectOption> options, int selected, Change change) {
    auto* cell = context.create_element<Container>(parent, FlexDirection::Column, JustifyContent::FlexStart);
    cell->set_width(width);
    context.create_element<Select>(cell, std::move(options), std::to_string(selected))->add_change_callback(
        [change](SelectOption& option, int) { change(std::stoi(option.value)); });
}
// The player's own best on the chosen track, for the rivals just ahead of it.
void know_player() {
    query.player.clear();
    query.time_ms = 0;
    for (const auto& entry : saves::store().library(ghosts::Kind::Ghost)) {
        if (entry.elsewhere) continue;
        if (query.player.empty()) query.player = entry.recording.player; // the newest
        if (!entry.recording.authentic() || !entry.race.same_track(query.board.race) || entry.race.laps != query.board.race.laps) continue;
        if (query.board.car_class && std::string_view(car_names[size_t(entry.race.car)]).back() != query.board.car_class) continue;
        if (query.time_ms == 0 || entry.recording.total_ms < query.time_ms) query.time_ms = entry.recording.total_ms;
    }
}

// Follows the client while the page is open. Texts change in place.
class Times : public Element {
public:
    Times(ResourceId rid, Element* parent) : Element(rid, parent, Events(EventType::Update)) {
        ContextId context = get_current_context();
        set_display(Display::Flex);
        set_flex_direction(FlexDirection::Column);
        set_gap(8);
        set_as_navigation_container(NavigationType::Vertical);
        note = context.create_element<Label>(this, LabelStyle::Small);
        note->set_color(theme::color::TextA80);
        for (size_t i = 0; i < rows.size(); ++i) {
            auto& row = rows[i];
            row.element = row_of(context, this);
            row.label = context.create_element<Label>(row.element, LabelStyle::Small);
            row.label->set_width(560);
            row.label->set_flex_shrink(0);
            for (const bool watch : {false, true}) {
                auto* button = context.create_element<Button>(row.element, watch ? "Watch" : "Race", ButtonStyle::Tertiary, ButtonSize::Medium);
                button->add_pressed_callback([this, i, watch] { fetch(i, watch); });
            }
        }
        pages = row_of(context, this);
        for (const int by : {-1, 1}) {
            auto* button = context.create_element<Button>(pages, by < 0 ? "Faster" : "Slower", ButtonStyle::Tertiary, ButtonSize::Medium);
            button->add_pressed_callback([this, by] { page += by; show(online::client().state()); });
            (by < 0 ? faster : slower) = button;
        }
        seen = online::client().state().changes;
        show(online::client().state());
        queue_update();
    }
    ~Times() override { online::client().cancel(); }
protected:
    std::string_view get_type_name() override { return "LeaderboardTimes"; }
    void process_event(const Event& event) override {
        if (event.type != EventType::Update) return;
        const auto state = online::client().state();
        if (state.changes != seen) {
            seen = state.changes;
            if (!wanted.empty() && state.download_id == wanted && state.download != online::State::Loading) {
                wanted.clear();
                problem.clear();
                if (state.download == online::State::Ready && saves_actions.play) {
                    problem = saves_actions.play(ghosts::Kind::Ghost, state.download_file, watches);
                    if (problem.empty() && saves_actions.leave_settings) saves_actions.leave_settings();
                } else problem = state.download_problem;
            }
            show(state);
        }
        queue_update();
    }
private:
    struct Row {
        Container* element = nullptr;
        Label* label = nullptr;
    };
    void fetch(size_t i, bool watch) {
        // From the list that the player sees: the client may have a newer one by now.
        const size_t at = size_t(page * shown) + i;
        if (at >= listed.size()) return;
        wanted = listed[at].id;
        watches = watch;
        online::client().fetch(listed[at]);
    }
    void show(const online::State& state) {
        listed = state.entries;
        const int last = state.entries.empty() ? 0 : int(state.entries.size() - 1) / shown;
        page = std::clamp(page, 0, last);
        const auto text = [&]() -> std::string {
            if (!problem.empty()) return "The ghost cannot be used: " + problem + ".";
            if (!wanted.empty()) return "Fetching the ghost...";
            switch (state.list) {
            case online::State::Loading: return "Asking the server...";
            case online::State::Failed: return "No times: " + state.problem + ".";
            case online::State::Ready: return state.entries.empty() ? "Nobody is on this list yet." : ghosts::describe_track(state.board.race);
            default: return "";
            }
        }();
        note->set_text(text);
        for (size_t i = 0; i < rows.size(); ++i) {
            const size_t at = size_t(page * shown) + i;
            const bool used = at < state.entries.size();
            rows[i].element->set_display(used ? Display::Flex : Display::None);
            if (!used) continue;
            const auto& entry = state.entries[at];
            rows[i].label->set_text(std::to_string(entry.rank) + ".  " + ghosts::time_text(entry.total_ms) + "  " + entry.player + "  -  " +
                car_names[size_t(entry.car)] + ", best lap " + ghosts::time_text(entry.best_lap_ms));
        }
        pages->set_display(last > 0 ? Display::Flex : Display::None);
        faster->set_enabled(page > 0);
        slower->set_enabled(page < last);
    }
    Label* note = nullptr;
    std::array<Row, shown> rows;
    std::vector<online::Entry> listed;
    Container* pages = nullptr;
    Button* faster = nullptr;
    Button* slower = nullptr;
    uint64_t seen = 0;
    int page = 0;
    std::string wanted, problem;
    bool watches = false;
};

// Says how uploads go.
class UploadNote : public Element {
public:
    UploadNote(ResourceId rid, Element* parent) : Element(rid, parent, Events(EventType::Update)) {
        ContextId context = get_current_context();
        label = context.create_element<Label>(this, LabelStyle::Small);
        label->set_color(theme::color::TextA80);
        queue_update();
    }
protected:
    std::string_view get_type_name() override { return "LeaderboardUploads"; }
    void process_event(const Event& event) override {
        if (event.type != EventType::Update) return;
        if (const auto state = online::client().state(); state.changes != seen) {
            seen = state.changes;
            label->set_text(state.upload_note);
        }
        queue_update();
    }
private:
    Label* label = nullptr;
    uint64_t seen = ~uint64_t(0);
};

template <typename Change>
void change_settings(Change change) {
    auto settings = online::client().settings();
    change(settings);
    online::client().configure(settings);
}
void toggle(ContextId context, Element* parent, const char* text, bool on, std::function<void(bool)> change) {
    auto* row = row_of(context, parent);
    auto* label = context.create_element<Label>(row, text, LabelStyle::Small);
    label->set_width(560);
    label->set_flex_shrink(0);
    auto* button = context.create_element<Toggle>(row, ToggleSize::Medium);
    button->set_checked(on);
    button->add_checked_callback(std::move(change));
}
}

void create_leaderboard(ContextId context, Element* parent) {
    auto* content = column_of(context, parent);
    if (!http::available()) {
        context.create_element<Label>(content, "Online times need libcurl, which this system does not have.", LabelStyle::Small);
        return;
    }
    if (!chosen) { // the page opens at the track driven last
        chosen = true;
        query.board.race.laps = 3;
        for (const auto& entry : saves::store().library(ghosts::Kind::Ghost)) {
            query.board.race = entry.race;
            break;
        }
    }
    auto* first = row_of(context, content);
    std::vector<SelectOption> tracks, ways, laps;
    for (size_t i = 0; i < track_names.size(); ++i) tracks.emplace_back(track_names[i], std::to_string(i));
    for (int i = 0; i < 6; ++i) ways.emplace_back("Layout " + std::string(1, char('A' + i % 3)) + (i >= 3 ? " reversed" : ""), std::to_string(i));
    for (int i = 1; i <= 20; ++i) laps.emplace_back(std::to_string(i) + (i == 1 ? " lap" : " laps"), std::to_string(i));
    auto& race = query.board.race;
    select(context, first, 220, std::move(tracks), race.place, [](int value) { query.board.race.place = value; });
    select(context, first, 240, std::move(ways), race.layout + (race.reversed ? 3 : 0), [](int value) {
        query.board.race.layout = value % 3;
        query.board.race.reversed = value >= 3;
    });
    select(context, first, 140, std::move(laps), race.laps, [](int value) { query.board.race.laps = value; });
    auto* second = row_of(context, content);
    select(context, second, 220, {{"Best 100", "0"}, {"Friends", "1"}, {"Just ahead of you", "2"}}, int(query.view), [](int value) { query.view = online::View(value); });
    select(context, second, 240, {{"All cars", "0"}, {"Class A", "65"}, {"Class B", "66"}, {"Class C", "67"}}, query.board.car_class,
        [](int value) { query.board.car_class = char(value); });
    auto* button = context.create_element<Button>(second, "Show times", ButtonStyle::Primary, ButtonSize::Medium);
    button->set_white_space(WhiteSpace::Nowrap);
    button->add_pressed_callback([] {
        if (query.board.race.layout >= layouts(query.board.race.place)) query.board.race.layout = 0;
        know_player();
        online::client().list(query);
    });
    context.create_element<Times>(content);
}

void create_leaderboard_settings(ContextId context, Element* parent) {
    auto* content = column_of(context, parent);
    const auto now = online::client().settings();
    context.create_element<Label>(content, "The server sees the tracks you look up, your driver's name and best time, and your friends' names. Ghosts are sent only if you say so below.",
        LabelStyle::Small)->set_color(theme::color::TextA80);
    toggle(context, content, "Use a server for times and ghosts", now.enabled, [](bool on) { change_settings([&](auto& s) { s.enabled = on; }); });
    toggle(context, content, "Send my best Time Attack ghosts", now.upload, [](bool on) { change_settings([&](auto& s) { s.upload = on; }); });
    const auto field = [&](const char* text, const std::string& value, std::function<void(const std::string&)> change) {
        auto* row = row_of(context, content);
        auto* label = context.create_element<Label>(row, text, LabelStyle::Small);
        label->set_width(200);
        label->set_flex_shrink(0);
        auto* input = context.create_element<TextInput>(row);
        input->set_width(560);
        input->set_text(value);
        input->add_text_changed_callback(std::move(change));
        return row;
    };
    // Only when it is whole: another server drops the ghosts that wait for this one.
    static std::string address;
    address = now.url;
    auto* row = field("Server address", now.url, [](const std::string& text) { address = text; });
    auto* use = context.create_element<Button>(row, "Use", ButtonStyle::Secondary, ButtonSize::Medium);
    auto* answer = context.create_element<Label>(content, now.url.empty() ? "No server is set." : "In use: " + now.url, LabelStyle::Small);
    answer->set_color(theme::color::TextA80);
    use->add_pressed_callback([answer] {
        const bool none = address.find_first_not_of(" \t\r\n") == std::string::npos;
        const auto url = none ? std::optional<std::string>("") : online::clean_url(address);
        if (!url) return answer->set_text("That is not an address. One looks like https://times.example");
        change_settings([&](auto& s) { s.url = *url; });
        answer->set_text(none ? "No server is set." : "In use: " + *url);
    });
    field("Friends, with commas", online::join_names(now.friends), [](const std::string& text) { change_settings([&](auto& s) { s.friends = online::split_names(text); }); });
    context.create_element<UploadNote>(content);
}
}
