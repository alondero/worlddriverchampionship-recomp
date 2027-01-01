#pragma once
#include "guest_call.h"

// Where the port adds to the menus, src/game_menu_extras.cpp. All empty in the
// tests that compare the recovered functions with the ROM's. Game thread.
namespace wdc::menu_modern::hooks {
using guest::Frame;
inline void (*before_buttons)(uint8_t* rdram, const Frame& frame) = nullptr; // of one input sample
inline void (*updated)(uint8_t* rdram, const Frame& frame) = nullptr;        // after the sample's update of the screen
inline void (*preview_moved)(uint8_t* rdram, const Frame& frame, gpr preview) = nullptr; // the camera took its step
inline void (*left)(uint8_t* rdram, const Frame& frame) = nullptr;           // the menus end, for a race or a demo
inline gpr lit_car = 0;                 // its headlights are on by day too

template <typename... Arguments>
void call(void (*hook)(Arguments...), std::type_identity_t<Arguments>... arguments) { if (hook) hook(arguments...); }
}
