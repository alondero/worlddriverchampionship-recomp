#include "scenario_host.h"
#include "game_menu_extras.h"
#include "game_menu_modern.h"
#include "game_scenario.h"
#include "log.h"
#include "race_hub.h"

#include <sstream>

// A scenario plays the N64's buttons itself. What the port takes from a mouse, a
// keyboard or its settings page comes from here instead, through the same calls.
// Game thread.
namespace wdc::scenario {
namespace {
bool act(const std::string& verb, std::istream& in) {
    namespace menu = menu_modern;
    if (verb == "type") {
        std::string text;
        std::getline(in >> std::ws, text);
        menu::typed(text);
    } else if (verb == "backspace") menu::pressed(menu::Key::Backspace);
    else if (verb == "enter") menu::pressed(menu::Key::Enter);
    else if (verb == "orbit") {
        menu::Showroom wish;
        if (!(in >> wish.yaw >> wish.pitch)) return false;
        menu::ask(wish);
    } else if (verb == "zoom") {
        menu::Showroom wish;
        if (!(in >> wish.zoom)) return false;
        menu::ask(wish);
    } else if (verb == "headlights") menu::ask({.headlights = true});
    else if (verb == "brakes") menu::ask({.brakes = true});
    else if (verb == "rev") {
        bool held;
        if (!(in >> held)) return false;
        menu::rev(held);
    } else if (verb == "showroom") {
        log(LogLevel::Info, "[wdc:showroom] %s\n", menu::describe_showroom().c_str());
    } else if (verb == "race") {
        hub::Choice choice;
        int course, mode;
        if (!(in >> course >> choice.car >> mode >> choice.laps)) return false;
        choice.course = hub::course(course).value_or(hub::Course{-1});
        choice.mode = warp::Mode(mode);
        const auto request = hub::request(choice, hub::open_cars().value_or(0));
        log(LogLevel::Info, "[wdc:hub] course %d car %d: %s\n", course, choice.car, request ? "starts" : "refused");
        if (request) warp::request(*request);
    } else return false;
    return true;
}
}
void install_host() {
    host_action = [](const std::string& line) {
        std::istringstream in(line);
        std::string verb;
        in >> verb;
        const bool done = act(verb, in);
        log(done ? LogLevel::Info : LogLevel::Error, "[wdc:scenario] host %s%s\n", line.c_str(), done ? "" : ": not understood");
    };
}
}
