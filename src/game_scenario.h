#pragma once
#include <cstdint>
#include <optional>
#include <string>

namespace wdc::scenario {
// Does one line of WDC_SCENARIO_HOST, for what is no button of the N64. Game thread;
// src/scenario_host.cpp sets it.
inline void (*host_action)(const std::string& line) = nullptr;
bool configure(); // Before runtime threads start.
bool enabled();
bool read_input(int port, uint16_t* buttons, float* x, float* y);
unsigned input_polls();
// SDL main thread only. Deliver the scripted setting once, during a race.
std::optional<int> take_draw_distance_change();
// Input worker thread: a race accepted a sample.
void race_sample();
// Game thread, before a sample is recorded and used: a scenario's autopilot takes the
// controls of the human players in globals::current_snapshot.
void drive(uint8_t* rdram);
// The same autopilot for any car, for src/game_netplay.cpp: stick units to the right and
// driving actions of layout::PadRecord. Nothing before the first step of a race.
struct Controls { int steering = 0; uint32_t actions = 0; };
std::optional<Controls> controls_for(const uint8_t* rdram, int car);
// Game thread, after each sample that the race took.
void race_step(const uint8_t* rdram);
// Game thread, with the race placed for a picture that is due at this time.
void race_picture(const uint8_t* rdram, double due);
void dispatcher_tick(const uint8_t* rdram);
void vi_tick(unsigned vi);
void graphics_task();
void presentation();
}
