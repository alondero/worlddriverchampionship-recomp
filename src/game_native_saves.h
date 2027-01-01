#pragma once
#include "ghost_format.h"
#include <cstdint>
#include <string>
#include "recomp.h"

// Joins the port's own saves (src/native_saves.h) to the running game: it takes
// over what the career and a finished race left in guest memory, and gives the
// game drivers, records, ghosts and replays back.
namespace wdc::saves::game {
void install();                             // main thread, after the store is open and before the game starts
// Any thread. The driver whose career goes on, or nothing.
std::string active_profile();
// Any thread. The career goes on with this driver once the main menu is open.
void continue_profile(const std::string& id);
std::string waiting_profile();
// Any thread. Leaves the menu or race, and races against a ghost or shows a
// recording. Why it cannot, or nothing.
std::string play(ghosts::Kind kind, const std::string& file, bool watch);
std::string play(const ghosts::Recording& recording, bool watch);
// Ends the recording of the race that runs, before its finish, and shows that. Between
// two frames of the game thread, for scenarios.
std::string watch_so_far(uint8_t* rdram, recomp_context* ctx);
}
