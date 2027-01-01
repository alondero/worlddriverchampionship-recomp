#pragma once
#include "ghost_format.h"
#include "guest_call.h"
#include "saves_config.h"
#include <cstdint>
#include <string>
#include <type_traits>

// Where the recovered menu and race code tells the port's own saves what the
// game does. src/game_native_saves.cpp sets the functions before the game
// starts; they stay null in tests of the recovered code. All run on the game thread.
namespace wdc::saves::hooks {
using guest::Frame;
inline void (*menus_began)(uint8_t* rdram, const Frame& frame) = nullptr;     // once, after the career was prepared and the Pak read
inline void (*menu_updated)(uint8_t* rdram, const Frame& frame) = nullptr;    // after each update of the menus
inline void (*career_began)(uint8_t* rdram) = nullptr;                        // a new driver has a name
inline void (*career_loaded)(uint8_t* rdram, const Frame& frame) = nullptr;   // the career goes on from the Controller Pak
inline void (*race_filed)(uint8_t* rdram, const Frame& frame) = nullptr;      // the career has changed after a race, and the menus or the next race follow
inline void (*race_driven)(uint8_t* rdram, const Frame& frame) = nullptr;     // a time attack, arcade or versus race is over, not a replay
inline void (*new_best)(const std::string& file, const ghosts::Recording& race) = nullptr; // a ghost of the player's own was saved
inline bool (*load_ghost)(uint8_t* rdram, const Frame& frame) = nullptr;      // a time attack without a ghost is set up: whether it loaded one

template <typename... Arguments>
void call(void (*hook)(Arguments...), std::type_identity_t<Arguments>... arguments) { if (hook) hook(arguments...); }
}
