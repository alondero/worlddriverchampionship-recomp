#pragma once
#include "guest_call.h"

// Joins photo mode (src/photo_mode.h) to the race. Game thread.
namespace wdc::photo {
// At the start of each frame of a race: enters and leaves. It holds the race as the
// pause menu does, and gives back a pause that was there before.
void frame(uint8_t* rdram, const guest::Frame& frame);
bool holds_menu();                      // the pause menu takes no buttons now
// Around the drawing of one picture: the player's camera takes the place of the
// first view's, and every word goes back.
void place(uint8_t* rdram);
void restore(uint8_t* rdram);
}
