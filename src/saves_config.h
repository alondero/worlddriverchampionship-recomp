#pragma once
#include <algorithm>
#include <atomic>

// What the player chose about saves, results and career points, and the part of
// it that the recovered code reads. Until configure() runs, as in tests of that
// code, everything is as in the ROM.
namespace wdc::saves {
enum class AutoGhost { Off, Fastest };
struct Choices {
    bool native = true;                     // the port saves by itself, and the start does not ask about the Controller Pak
    AutoGhost auto_ghost = AutoGhost::Fastest; // the rival in a time attack that has no ghost yet
    bool replays = true;                    // save each finished Quick Race and two-player race
    bool fast_results = false;
    int points = 100;                       // percent of the career points for a race
    bool operator==(const Choices&) const = default;
};
inline Choices normalize(Choices c) {
    c.points = c.points >= 175 ? 200 : c.points >= 125 ? 150 : 100;
    if (c.auto_ghost < AutoGhost::Off || c.auto_ghost > AutoGhost::Fastest) c.auto_ghost = AutoGhost::Off;
    return c;
}
namespace hooks { // any thread writes these
inline std::atomic<bool> native = false;          // and skips the Pak check at the start
inline std::atomic<bool> auto_ghost = false, save_replays = false;
inline std::atomic<bool> fast_results = false;    // A on any page of results goes on to the question after them
inline std::atomic<bool> all_laps = false;        // the times page shows every lap of a race of more than five
inline std::atomic<int> points_percent = 100;     // of the career points for a race
}
inline void configure(const Choices& c) {
    hooks::native = c.native;
    hooks::auto_ghost = c.auto_ghost != AutoGhost::Off;
    hooks::save_replays = c.replays;
    hooks::fast_results = c.fast_results;
    hooks::points_percent = c.points;
    hooks::all_laps = true;
}
}
