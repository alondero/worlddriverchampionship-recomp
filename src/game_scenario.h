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
// Game thread, after each sample that the race took.
void race_step(const uint8_t* rdram);
// Game thread, with the race placed for a picture that is due at this time.
void race_picture(const uint8_t* rdram, double due);
void dispatcher_tick(const uint8_t* rdram);
void vi_tick(unsigned vi);
void graphics_task();
void presentation();
}
