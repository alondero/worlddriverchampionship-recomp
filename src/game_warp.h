#pragma once
#include "ghost_format.h"
#include <cstdint>
#include <string_view>

namespace wdc::warp {
enum class Mode { Arcade = 3, Versus = 4, TimeAttack = 5, Practice = 8 };
// The ROM's numbers for a settled gearbox. Usual: its options decide, or the player at the start.
enum class Gearbox : uint8_t { Usual = 0, Automatic = 1, Manual = 2 };
struct Request {
    int track = 1; // 1..58, ROM course id + 1 (includes reverse layouts).
    int car = 0;   // 0..34, ROM model id. Both players' in a versus race.
    Mode mode = Mode::Practice;
    int laps = 0;  // 0 = course default; Arcade accepts 2..5, TimeAttack and Versus 1..20.
    Gearbox gearbox = Gearbox::Usual; // not in a versus race
};
// Of the race that a request started, for src/game_countdown.cpp, until the menus open
// another. Game thread.
inline Gearbox race_gearbox = Gearbox::Usual;
bool parse(std::string_view text, Request& result);
bool request(Request value); // Thread-safe; newest pending request wins.
// A recorded race: a race against its ghost in the same car, or the recording itself.
struct RecordingRequest {
    ghosts::Recording recording; // one that src/ghost_format.h has no problem with
    bool watch = false;
};
void request(RecordingRequest value); // Thread-safe, as above.
// Game thread: puts the recording and its setup into the game's race buffer and saved
// race. src/game_native_saves.cpp sets it.
inline bool (*place_recording)(uint8_t* rdram, const ghosts::Recording& recording) = nullptr;
void repeat();               // Repeat the last requested setup.
bool configure_from_environment(); // Call on the main thread before starting the guest.
int32_t race_laps(uint8_t* rdram, int32_t course_laps); // Race setup query, game thread.
void leave_menu(uint8_t* rdram); // Menu frame, game thread: exits it for a pending request.
bool boot_pending(); // Boot scene: a request skips its dialogs and logo.
void vi_tick(unsigned vi);         // Host VI callback publishes the optional scripted repeat.
}
