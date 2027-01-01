#pragma once
#include "guest_call.h"
#include <cstdint>

// Joins the replay director (src/replay_director.h) to the race's frame,
// src/game_race_frame.cpp. Game thread.
namespace wdc::director {
void install();                         // main thread, before the game starts

// At the start of each frame of a race: takes the wishes, and turns the cameras to
// another car. Whether the director decides about this frame's samples. Without it
// the race runs as the ROM runs it.
bool begin_frame(uint8_t* rdram, const guest::Frame& frame);

// What the next picture takes, `passed` samples of real time after the last.
struct Plan { unsigned samples; double shown; };
Plan plan(double passed);
// Whether to go on to the next sample without a picture: on the way to another
// moment, as long as this picture's time lasts.
bool hurries(const uint8_t* rdram);
// Around one input sample's response: does it run a step of the race?
void respond(bool step);
void responded();
}
