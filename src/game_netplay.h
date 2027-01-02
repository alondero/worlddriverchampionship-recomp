#pragma once
#include "guest_call.h"
#include <cstdint>
#include <string>
#include <vector>

// An online race in the game: what src/netplay.h agreed on, as a race of the ROM
// with up to eight cars that people drive. src/game_netplay.cpp has the race; the
// recovered sources ask `race` what differs while one is on. Everything here belongs to
// the game thread unless a comment says otherwise. docs/reference/netplay.md.
//
// A race is either simulation or picture. Simulation is the same on every computer
// and may be taken back and repeated: countdown, cars, laps, places. Picture is what
// this player alone sees and hears: views, tire marks, smoke, HUD. It runs once for
// each tick and never reaches the simulation.
namespace wdc::netrace {
inline constexpr int most_cars = 8;
inline constexpr float tick_seconds = 1.0f / 30.0f;

// How a person drives a car in one tick.
struct Control {
    bool person = false;            // otherwise the computer does
    bool taken_over = false;        // from this tick on the computer does
    int8_t steering = 0;            // stick units, to the right of the course as it is simulated
    uint32_t actions = 0;           // driving actions of layout::PadRecord
    float throttle = 0, brake = 0;  // 0 to 1, for their actions
    uint32_t hidden = 0;            // presses that count only once, kept from tick to tick
};

struct Race {
    bool active = false;            // from the load to the end of an online race
    int own = 0;                    // the car that this player drives and sees; 0 in every other race
    uint8_t people = 0, manual = 0; // a bit for each car: a person starts in it; without automatic gearbox
    int weather = 0;                // as race_config::Choices::weather
    bool contact = true;            // cars touch

    // src/game_netplay.cpp sets these. A race is not active without them.
    bool (*wanted)() = nullptr;     // one was announced and is to be loaded now
    bool (*expected)() = nullptr;   // any thread: a group is open, so the start of the game does not wait
    void (*prepare)(uint8_t* rdram, const recomp_context& ctx) = nullptr; // fills globals::next_race and this
    void (*latch_rules)() = nullptr; // src/race_rules.h, for prepare()'s race
    float (*respond)(uint8_t* rdram, const guest::Frame& frame) = nullptr; // one input sample; returns the seconds simulated
    void (*ended)() = nullptr;      // another scene takes over
};
inline Race race;
inline bool person(int car) { return (race.people >> car & 1) != 0; }

// Simulation, src/game_race_sample.cpp and src/game_countdown.cpp.
void simulate(uint8_t* rdram, const guest::Frame& frame, Control (&controls)[most_cars]);
void step_countdown(uint8_t* rdram);
// Picture, the same files: reads the pads and chooses the view before a sample's
// steps; then marks, smoke and cameras after each.
void look(uint8_t* rdram, const guest::Frame& frame);
void show(uint8_t* rdram, const guest::Frame& frame);
void show_countdown(uint8_t* rdram, const guest::Frame& frame);

// For the page and the overlay. Any thread.
struct Racer {
    std::string name;               // empty for a computer's car
    int car = 0;                    // model
    int place = 0;                  // from 0
    bool own = false, person = false, finished = false, left = false;
    float seconds = 0, best_lap = 0; // once finished
    float behind = 0;               // the leader, metres; 0 once finished
    int laps = 0;
};
struct Status {
    bool active = false;
    bool waiting = false;           // for the others to load
    bool over = false;              // `racers` holds the results
    bool leaving = false;
    int laps = 0;
    double closes_in = 0;           // seconds until the race ends for those still driving, 0 when nobody has finished
    double leaves_in = 0;           // seconds that the results stay
    std::vector<Racer> racers;      // by place
};
Status status();
void leave();                       // out of the race and back to the menu
// The settings page for it, if the program has one. SDL or game thread.
inline void (*close_page)() = nullptr;     // any thread
inline void (*open_page)() = nullptr;

void install();                     // main thread, once, before the game starts
// For tests: WDC_NET_TEST, docs/runtime-verification.md. False when it is wrong.
bool configure_from_environment();
bool testing();                     // the test ends the program
}
