#include "online_page.h"
#include "game_names.h"
#include "game_netplay.h"
#include "netplay.h"
#include "race_hub.h"
#include "elements/ui_button.h"
#include "elements/ui_container.h"
#include "elements/ui_label.h"
#include "elements/ui_select.h"
#include "elements/ui_text_input.h"
#include "elements/ui_toggle.h"
#include "RmlUi/Core/Core.h"
#include "RmlUi/Core/SystemInterface.h"
#include <array>
#include <charconv>
#include <unordered_map>

namespace wdc::ui {
namespace {
using namespace recompui;
namespace net = wdc::netplay;
using State = net::Session::State;

constexpr float label_width = 220, field_width = 420;
constexpr std::array weathers{"As the track", "Clear day", "Foggy day", "Clear night", "Foggy night", "Clear morning", "Foggy morning", "Rain (Day)", "Rain (Night)"};
std::string join_text, friend_code;     // kept until the application closes

Container* row_of(ContextId context, Element* parent) {
    auto* row = context.create_element<Container>(parent, FlexDirection::Row, JustifyContent::FlexStart);
    row->set_gap(12);
    row->set_align_items(AlignItems::Center);
    row->set_as_navigation_container(NavigationType::Horizontal);
    return row;
}
Container* column_of(ContextId context, Element* parent) {
    auto* column = context.create_element<Container>(parent, FlexDirection::Column, JustifyContent::FlexStart);
    column->set_gap(10);
    column->set_as_navigation_container(NavigationType::Vertical);
    return column;
}
Label* text_of(ContextId context, Element* parent, const std::string& text, float width = 0) {
    auto* label = context.create_element<Label>(parent, text, LabelStyle::Small);
    if (width > 0) {
        label->set_width(width);
        label->set_flex_shrink(0);
    }
    return label;
}
Label* hint_of(ContextId context, Element* parent, const std::string& text = {}) {
    auto* label = text_of(context, parent, text);
    label->set_color(theme::color::TextA80);
    return label;
}
Button* button_of(ContextId context, Element* parent, const char* text, ButtonStyle style, std::function<void()> press) {
    auto* button = context.create_element<Button>(parent, text, style, ButtonSize::Medium);
    button->set_white_space(WhiteSpace::Nowrap);
    button->add_pressed_callback(std::move(press));
    return button;
}
template <typename Change>
Select* select_of(ContextId context, Element* parent, float width, std::vector<SelectOption> options, int selected, Change change) {
    auto* cell = context.create_element<Container>(parent, FlexDirection::Column, JustifyContent::FlexStart);
    cell->set_width(width);
    auto* select = context.create_element<Select>(cell, std::move(options), std::to_string(selected));
    select->add_change_callback([change](SelectOption& option, int) { change(std::stoi(option.value)); });
    return select;
}
std::vector<SelectOption> numbered(std::span<const char* const> names) {
    std::vector<SelectOption> options;
    for (size_t i = 0; i < names.size(); ++i) options.emplace_back(names[i], std::to_string(i));
    return options;
}
template <typename Change> void choose(Change change) {
    auto choices = net::service().choices();
    change(choices);
    net::service().choose(choices);
}
template <typename Change> void choose_race(Change change) { choose([&](net::Choices& c) { change(c.race); }); }

std::string course_text(const net::Settings& race) {
    const auto course = hub::course(race.track).value_or(hub::Course{});
    return std::string(track_names[size_t(course.venue)]) + " " + char('A' + course.layout) + (course.reversed ? " reversed" : "") + (race.mirrored ? ", mirrored" : "");
}
std::string race_text(const net::Settings& race) {
    std::string text = course_text(race) + ", " + std::to_string(race.laps) + (race.laps == 1 ? " lap. " : " laps. ");
    text += std::string("Weather: ") + weathers[std::min<size_t>(race.weather, weathers.size() - 1)] + ".\n";
    text += race.car_class == net::Class::Gt2 ? "GT2 cars only. " : race.car_class == net::Class::Gt1 ? "GT1 cars only. " : "Any car. ";
    text += race.contact ? "Cars collide. " : "Cars drive through each other. ";
    text += race.computers ? "The computer fills the grid, at " + std::to_string(race.pace) + "% pace. " : "No computer drivers. ";
    text += race.setups ? "Your own car setup counts." : "All cars are stock.";
    return text;
}

// The page follows the session while it is open. It is built once; what changes is
// only which parts show and what they say, so the focus stays where the player has it.
class Group : public Element {
public:
    Group(ResourceId rid, Element* parent) : Element(rid, parent, Events(EventType::Update)) {
        ContextId context = get_current_context();
        set_display(Display::Flex);
        set_flex_direction(FlexDirection::Column);
        set_gap(18);
        set_padding_left(12);
        set_padding_right(12);
        set_as_navigation_container(NavigationType::Vertical);
        note_ = text_of(context, this, "");
        create_racing(context);
        create_entrance(context);
        create_players(context);
        create_driver(context);
        create_race(context);
        create_leave(context);
        show(net::service().view());
        queue_update();
    }
protected:
    std::string_view get_type_name() override { return "OnlineGroup"; }
    void process_event(const Event& event) override {
        if (event.type != EventType::Update) return;
        show(net::service().view());
        queue_update();
    }
private:
    struct Row { Container* element; Label* name; Label* car; Label* ready; Label* ping; Button* remove; };

    void create_racing(ContextId context) {
        racing_ = row_of(context, this);
        button_of(context, racing_, "Back to the race", ButtonStyle::Primary, [] { if (netrace::close_page) netrace::close_page(); });
        button_of(context, racing_, "Leave the race", ButtonStyle::Danger, [] {
            netrace::leave();
            if (netrace::close_page) netrace::close_page();
        });
    }
    void create_entrance(ContextId context) {
        entrance_ = column_of(context, this);
        const auto now = net::service().choices();
        auto* name = row_of(context, entrance_);
        text_of(context, name, "Your name", label_width);
        auto* name_input = context.create_element<TextInput>(name);
        name_input->set_width(field_width);
        name_input->set_text(now.name);
        name_input->add_text_changed_callback([](const std::string& text) { choose([&](auto& c) { c.name = text; }); });
        auto* host = row_of(context, entrance_);
        text_of(context, host, "Start a group", label_width);
        button_of(context, host, "Host", ButtonStyle::Primary, [] { net::service().host(); });
        hint_of(context, host, "You get a code for your friends.");
        auto* join = row_of(context, entrance_);
        text_of(context, join, "Join a group", label_width);
        if (join_text.empty()) join_text = now.last;
        auto* code = context.create_element<TextInput>(join);
        code->set_width(field_width);
        code->set_text(join_text);
        code->add_text_changed_callback([](const std::string& text) { join_text = text; });
        join_ = button_of(context, join, "Join", ButtonStyle::Secondary, [] { net::service().join(join_text); });
        hint_of(context, entrance_, "Enter the host's code, or an address such as 192.168.1.20:40977.");
    }
    void create_players(ContextId context) {
        players_ = column_of(context, this);
        code_row_ = row_of(context, players_);
        text_of(context, code_row_, "Code for friends", label_width);
        code_ = text_of(context, code_row_, "", field_width);
        button_of(context, code_row_, "Copy", ButtonStyle::Secondary, [this] {
            if (auto* system = Rml::GetSystemInterface()) system->SetClipboardText(shown_code_);
        });
        address_ = hint_of(context, players_);
        for (size_t i = 0; i < rows_.size(); ++i) {
            auto& row = rows_[i];
            row.element = row_of(context, players_);
            row.element->set_min_height(44);
            row.name = text_of(context, row.element, "", 230);
            row.car = text_of(context, row.element, "", 250);
            row.ready = text_of(context, row.element, "", 130);
            row.ping = text_of(context, row.element, "", 90);
            row.ping->set_color(theme::color::TextA80);
            row.remove = button_of(context, row.element, "Remove", ButtonStyle::Tertiary, [i] { net::service().remove(int(i)); });
        }
        start_row_ = row_of(context, players_);
        ready_ = button_of(context, start_row_, "I am ready", ButtonStyle::Primary, [this] { net::service().set_ready(!is_ready_); });
        start_ = button_of(context, start_row_, "Start the race", ButtonStyle::Primary, [] { net::service().start(); });
        obstacle_ = hint_of(context, start_row_);
    }
    void create_driver(ContextId context) {
        driver_ = row_of(context, this);
        text_of(context, driver_, "Your car", label_width);
        const auto now = net::service().choices();
        select_of(context, driver_, 290, numbered(car_names), now.car, [](int value) { choose([&](auto& c) { c.car = value; }); });
        select_of(context, driver_, 200, {{"Paint 1", "0"}, {"Paint 2", "1"}, {"Paint 3", "2"}}, std::min(now.paint, 2), [](int value) { choose([&](auto& c) { c.paint = value; }); });
        select_of(context, driver_, 210, {{"Automatic", "0"}, {"Manual", "1"}}, now.manual, [](int value) { choose([&](auto& c) { c.manual = value != 0; }); });
    }
    void create_race(ContextId context) {
        race_ = column_of(context, this);
        text_of(context, race_, "The race")->set_color(theme::color::PrimaryL);
        race_text_ = hint_of(context, race_);
        race_choices_ = column_of(context, race_);
        const auto race = net::service().choices().race;
        const auto course = hub::course(race.track).value_or(hub::Course{});
        auto* first = row_of(context, race_choices_);
        select_of(context, first, 220, numbered(track_names), course.venue, [this](int value) {
            change_course([&](hub::Course& c) { c.venue = value; c.layout = std::min(c.layout, hub::layouts(value) - 1); });
            create_layouts(get_current_context());
        });
        layouts_ = context.create_element<Container>(first, FlexDirection::Column, JustifyContent::FlexStart);
        layouts_->set_width(240);
        create_layouts(context);
        std::vector<SelectOption> laps;
        for (int i = 1; i <= 20; ++i) laps.emplace_back(std::to_string(i) + (i == 1 ? " lap" : " laps"), std::to_string(i));
        select_of(context, first, 140, std::move(laps), race.laps, [](int value) { choose_race([&](auto& r) { r.laps = uint8_t(value); }); });
        auto* second = row_of(context, race_choices_);
        select_of(context, second, 220, numbered(weathers), race.weather, [](int value) { choose_race([&](auto& r) { r.weather = uint8_t(value); }); });
        select_of(context, second, 240, {{"Any car", "0"}, {"GT2 cars only", "1"}, {"GT1 cars only", "2"}}, int(race.car_class),
            [](int value) { choose_race([&](auto& r) { r.car_class = net::Class(value); }); });
        select_of(context, second, 240, {{"Cars collide", "1"}, {"No collisions", "0"}}, race.contact, [](int value) { choose_race([&](auto& r) { r.contact = value != 0; }); });
        auto* third = row_of(context, race_choices_);
        select_of(context, third, 300, {{"Only players", "0"}, {"Computer fills the grid", "1"}}, race.computers, [](int value) { choose_race([&](auto& r) { r.computers = value != 0; }); });
        std::vector<SelectOption> paces;
        for (int pace = 70; pace <= 130; pace += 5) paces.emplace_back("Computer pace " + std::to_string(pace) + "%", std::to_string(pace));
        select_of(context, third, 290, std::move(paces), race.pace / 5 * 5, [](int value) { choose_race([&](auto& r) { r.pace = uint8_t(value); }); });
        auto* fourth = row_of(context, race_choices_);
        select_of(context, fourth, 300, {{"Players bring their setups", "1"}, {"All cars are stock", "0"}}, race.setups, [](int value) { choose_race([&](auto& r) { r.setups = value != 0; }); });
        select_of(context, fourth, 290, {{"Normal course", "0"}, {"Mirrored course", "1"}}, race.mirrored, [](int value) { choose_race([&](auto& r) { r.mirrored = value != 0; }); });
    }
    void create_layouts(ContextId context) {
        layouts_->clear_children();
        const auto course = hub::course(net::service().choices().race.track).value_or(hub::Course{});
        const int ways = hub::layouts(course.venue);
        std::vector<SelectOption> options;
        for (int i = 0; i < 2 * ways; ++i) options.emplace_back("Layout " + std::string(1, char('A' + i % ways)) + (i >= ways ? " reversed" : ""), std::to_string(i));
        context.create_element<Select>(layouts_, std::move(options), std::to_string(course.layout + (course.reversed ? ways : 0)))->add_change_callback(
            [ways](SelectOption& option, int) {
                const int value = std::stoi(option.value);
                change_course([&](hub::Course& c) { c.layout = value % ways; c.reversed = value >= ways; });
            });
    }
    template <typename Change> static void change_course(Change change) {
        choose_race([&](net::Settings& race) {
            auto course = hub::course(race.track).value_or(hub::Course{});
            change(course);
            race.track = uint8_t(hub::number(course).value_or(1));
        });
    }
    void create_leave(ContextId context) {
        let_in_ = row_of(context, this);
        text_of(context, let_in_, "A friend cannot join?", label_width);
        auto* code = context.create_element<TextInput>(let_in_);
        code->set_width(field_width);
        code->set_text(friend_code);
        code->add_text_changed_callback([](const std::string& text) { friend_code = text; });
        button_of(context, let_in_, "Let in", ButtonStyle::Secondary, [] { net::service().let_in(friend_code); });
        leave_row_ = row_of(context, this);
        leave_ = button_of(context, leave_row_, "Leave the group", ButtonStyle::Tertiary, [] {
            if (netrace::status().active) netrace::leave();
            net::service().leave();
        });
    }

    // Setting a text or a place lays the page out again, so only what is new.
    void say(Label* label, const std::string& text) {
        auto& before = said_[label];
        if (before == text) return;
        before = text;
        label->set_text(text);
    }
    void place(Label* label, bool visible) { place(label, visible, Display::Block); } // its text has no place in a flex box
    void place(Element* element, bool visible, Display display = Display::Flex) {
        const auto [at, first] = placed_.try_emplace(element, visible);
        if (!first && at->second == visible) return;
        at->second = visible;
        element->set_display(visible ? display : Display::None);
    }
    void able(Element* element, bool enabled) {
        const auto [at, first] = enabled_.try_emplace(element, enabled);
        if (!first && at->second == enabled) return;
        at->second = enabled;
        element->set_enabled(enabled);
    }
    void show(const net::View& view) {
        const bool idle = view.state == State::Idle, joining = view.state == State::Joining, open = view.state == State::Open;
        const bool racing = netrace::status().active;
        place(racing_, racing);
        place(entrance_, !open && !racing);
        place(players_, open);
        place(driver_, !racing);
        place(race_, open && !racing);
        place(race_choices_, view.hosting);
        place(race_text_, !view.hosting);
        place(leave_row_, !idle);
        place(let_in_, open && view.hosting && !racing && net::service().choices().internet);
        able(join_, idle);
        if (const char* text = joining ? "Cancel" : view.hosting ? "Close the group" : "Leave the group"; leave_text_ != text) leave_->set_text(leave_text_ = text);

        say(note_, joining && view.hosting ? "Opening your group..." : joining ? "Looking for the host..." + (net::service().choices().internet && !view.code.empty() ? "\nIf this takes long, give the host your own code: " + view.code + ". Hosts can let you in with it." : "") : idle && !view.problem.empty() ? view.problem : racing ? "The race goes on while this page is open. Your car rolls." :
            open ? (view.hosting ? "Your group is open. Choose the race and wait for your friends." : "You are in the group of " + view.lobby.seats[0].driver.name + ".") :
            "Race against up to seven friends. One of you hosts, and the others join with the host's code.");
        if (!open) return;

        const bool tells_code = view.hosting && !racing;
        place(code_row_, tells_code);
        place(address_, tells_code);
        if (tells_code) {
            shown_code_ = view.code;
            say(code_, view.asking ? "Asking for your address..." : view.code.empty() ? "No network" : view.code);
            say(address_, view.address.empty() ? "" : "In your own network they can also enter " + view.address + ".");
        }
        for (size_t i = 0; i < rows_.size(); ++i) {
            const auto& seat = view.lobby.seats[i];
            auto& row = rows_[i];
            place(row.element, seat.taken);
            if (!seat.taken) continue;
            say(row.name, seat.driver.name + (int(i) == view.seat ? " (you)" : ""));
            say(row.car, car_names[std::min<size_t>(seat.driver.car, car_names.size() - 1)]);
            const bool fits = net::allowed(view.lobby.settings.car_class, seat.driver.car);
            say(row.ready, seat.in_race ? "Racing" : !fits ? "Wrong class" : i == 0 ? "Host" : seat.ready ? "Ready" : "Not ready");
            row.ready->set_color(!fits && !seat.in_race ? theme::color::Warning : seat.ready || i == 0 ? theme::color::Success : theme::color::TextA80);
            say(row.ping, i == 0 ? "" : std::to_string(seat.ping) + " ms");
            place(row.remove, view.hosting && i != 0);
        }
        const auto& own = view.lobby.seats[size_t(view.seat)];
        is_ready_ = own.ready;
        place(start_row_, !racing);
        place(ready_, !view.hosting);
        place(start_, view.hosting);
        const bool fits = net::allowed(view.lobby.settings.car_class, own.driver.car);
        if (said_ready_ != int(own.ready)) ready_->set_text((said_ready_ = own.ready) ? "Not ready" : "I am ready");
        able(ready_, fits);
        able(start_, view.obstacle == net::Session::Obstacle::None);
        say(obstacle_, !fits ? "Your car is not in the class of this race." : net::describe(view.obstacle));
        say(race_text_, race_text(view.lobby.settings));
    }

    Label *note_, *code_, *address_, *obstacle_, *race_text_;
    Container *racing_, *entrance_, *players_, *code_row_, *start_row_, *driver_, *race_, *race_choices_, *layouts_, *let_in_, *leave_row_;
    Button *join_, *ready_, *start_, *leave_;
    std::array<Row, net::max_players> rows_;
    std::unordered_map<Element*, std::string> said_;
    std::unordered_map<Element*, bool> placed_, enabled_;
    std::string shown_code_, leave_text_;
    bool is_ready_ = false;
    int said_ready_ = -1;
};

void create_connection(ContextId context, Element* parent) {
    auto* content = column_of(context, parent);
    content->set_padding_left(12);
    content->set_padding_right(12);
    const auto now = net::service().choices();
    hint_of(context, content, "These are used the next time you host or join.");
    auto* internet = row_of(context, content);
    text_of(context, internet, "Play over the internet", label_width);
    auto* toggle = context.create_element<Toggle>(internet, ToggleSize::Medium);
    toggle->set_checked(now.internet);
    toggle->add_checked_callback([](bool on) { choose([&](auto& c) { c.internet = on; }); });
    hint_of(context, content, "Asks the server below for your public address and puts it in your code. That server sees your address. "
        "Many routers let friends in this way. If yours does not, forward the port below, over UDP, to this computer.");
    const auto field = [&](const char* text, const std::string& value, std::function<void(const std::string&)> change) {
        auto* row = row_of(context, content);
        text_of(context, row, text, label_width);
        auto* input = context.create_element<TextInput>(row);
        input->set_width(field_width);
        input->set_text(value);
        input->add_text_changed_callback(std::move(change));
    };
    field("Address server (STUN)", now.stun, [](const std::string& text) { choose([&](auto& c) { c.stun = text; }); });
    field("Port for hosting", std::to_string(now.port), [](const std::string& text) {
        int port = 0;
        const char* const end = text.data() + text.size();
        if (const auto read = std::from_chars(text.data(), end, port); read.ec == std::errc{} && read.ptr == end && port >= 1024 && port <= 65535) choose([&](auto& c) { c.port = uint16_t(port); });
    });
}
}

PageLayout online_page() {
    return {"Race against your friends, up to eight cars in all. Everybody needs the same release of this application.\n\n"
            "Every car can be raced online, and nothing here touches your career.", {
        {"Group", {}, "", false, [](ContextId context, Element* parent) { context.create_element<Group>(parent); }},
        {"", {}, "connection", false, create_connection},
    }};
}
}
