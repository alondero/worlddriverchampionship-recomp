#include "scenario_host.h"
#include "game_menu_extras.h"
#include "game_menu_modern.h"
#include "game_native_saves.h"
#include "game_scenario.h"
#include "log.h"
#include "photo_mode.h"
#include "race_hub.h"
#include "replay_director.h"
#include "savestate.h"

#include <sstream>
#include <utility>

// A scenario plays the N64's buttons itself. What the port takes from a mouse, a
// keyboard or its settings page comes from here instead, through the same calls.
// Game thread.
namespace wdc::scenario {
namespace {
bool watch = false;                     // for `between_frames`
void (*others)(uint8_t*, recomp_context*) = nullptr;

bool photograph(std::istream& in) {
    std::string what;
    in >> what;
    if (what == "open" || what == "close") photo::toggle();
    else if (what == "mode") photo::next_mode();
    else if (what == "car") photo::next_car(1);
    else if (what == "hud") photo::toggle_hud();
    else if (what == "save") photo::export_picture();
    else if (what == "turn") {
        float yaw, pitch;
        if (!(in >> yaw >> pitch)) return false;
        photo::turn(yaw * photo::degree, pitch * photo::degree);
    } else if (what == "zoom") {
        float steps;
        if (!(in >> steps)) return false;
        photo::zoom(steps);
    } else if (what == "move") {        // until the next one
        photo::Motion motion;
        if (!(in >> motion.right >> motion.ahead >> motion.rise)) return false;
        photo::move(motion);
    } else if (what == "look") {        // steps of one control, by its place in the panel
        int control, steps;
        if (!(in >> control >> steps)) return false;
        photo::select_control(control - photo::view().control);
        photo::change_control(steps);
    } else return false;
    return true;
}
bool direct(std::istream& in) {
    std::string what;
    in >> what;
    int number = 0;
    if (what == "watch") watch = true;  // the race so far
    else if (what == "play") director::ask(director::Wish::PlayOrPause);
    else if (what == "step") director::ask(director::Wish::StepOn);
    else if (what == "back") director::ask(director::Wish::StepBack);
    else if (what == "car") director::ask(director::Wish::NextCar);
    else if (what == "seek" && in >> number) director::seek(number);
    else if (what == "speed" && in >> number) director::set_speed(number);
    else if (what == "tell") {
        const auto s = director::status();
        log(LogLevel::Info, "[wdc:replay] sample %d of %d, %gx%s%s, car %d of %d, %zu moments\n", s.sample, s.length, director::speeds[size_t(s.speed)],
            s.paused ? " paused" : "", s.seeking ? " seeking" : "", s.car, s.cars, s.keyframes);
    } else return false;
    return true;
}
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
    } else if (verb == "photo") return photograph(in);
    else if (verb == "replay") return direct(in);
    else return false;
    return true;
}
}
void install_host() {
    others = state::between_frames;
    state::between_frames = [](uint8_t* rdram, recomp_context* ctx) {
        if (std::exchange(watch, false))
            if (const auto problem = saves::game::watch_so_far(rdram, ctx); !problem.empty()) log(LogLevel::Error, "[wdc:scenario] %s\n", problem.c_str());
        if (others) others(rdram, ctx);
    };
    host_action = [](const std::string& line) {
        std::istringstream in(line);
        std::string verb;
        in >> verb;
        const bool done = act(verb, in);
        log(done ? LogLevel::Info : LogLevel::Error, "[wdc:scenario] host %s%s\n", line.c_str(), done ? "" : ": not understood");
    };
}
}
