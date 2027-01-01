#pragma once
#include "game_warp.h"
#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

// A quick race from one page of the settings, without the game's menus: what can
// be chosen, which race that is, and what its course looks like. The page is
// src/ui/hub_page.cpp; src/game_warp.h starts the race.
namespace wdc::hub {
inline constexpr int cars = 35, courses = 58, venues = 10;
inline constexpr std::array modes{warp::Mode::Practice, warp::Mode::TimeAttack, warp::Mode::Arcade};

// Venues have the ROM's track numbers: Les Gets, Hawaii, and so on as in src/ui/game_names.h.
// A venue has two or three layouts, each of them both ways round.
int layouts(int venue);                 // 0 if there is no such venue
struct Course { int venue = 0, layout = 0; bool reversed = false; bool operator==(const Course&) const = default; };
std::optional<int> number(Course course);   // 1 to 58, as src/game_warp.h counts them
std::optional<Course> course(int number);

struct Choice {
    Course course;
    int car = 0;
    warp::Mode mode = warp::Mode::Practice;
    int laps = 0;                       // 0: the saved setting, or else the course's own
    warp::Gearbox gearbox = warp::Gearbox::Usual;
};
enum class Problem { None, Course, Car, Locked, Mode, Laps };
// `open`: a bit for each car that may be raced.
Problem check(const Choice& choice, uint64_t open);
std::optional<warp::Request> request(const Choice& choice, uint64_t open);

// Game thread, with every update of the menus: a bit for each car that the career or
// a cheat has opened for quick races. Nothing is known before the first menu.
void publish_open_cars(uint64_t open);
std::optional<uint64_t> open_cars();    // any thread

// The driving line of a course as the cartridge holds it, seen from above, metres.
// Empty if `rom` is not the supported one. Any thread; reads and unpacks a few
// kilobytes for each piece of road, so keep what it returns.
struct Point { float x = 0, y = 0; };
struct Line {
    std::vector<Point> points;          // a closed ring from the start on
    float length = 0;                   // of a lap
};
Line line(std::span<const uint8_t> rom, int number);
}
