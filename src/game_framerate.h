#pragma once
#include <cstdint>

// What the game's per-picture logic needs to know about the picture it is on.
// Races and menus advance by input samples, so their speed does not depend on
// pictures. The ROM also counts some things once a picture, at its 30 a second:
// blinking, fades of the menus, sounds, the age of tire marks. Those ask here.
// docs/reference/timing.md lists them. No guest memory.
namespace wdc::framerate {
// SDL thread: whether the player wants more than the original 30 pictures a
// second. The menus take it over when their input worker starts.
void configure(bool faster_menus);
// Game thread, before an input worker starts. `callback` and `divider` are the
// ROM's: 0 and 0 in the menus, which sample at 60 Hz.
void start_worker(uint32_t callback, int32_t divider);
// Game thread, at the start of a menu picture that took this many samples.
void begin_menu_picture(int32_t samples);

// Game thread. Whether what the ROM counts once a picture counts this one.
bool counts_picture();
// The time this picture stands for, in samples of 1/30 second. 1 at the
// original rate, whatever the picture took.
double picture_samples();
// src/race_display.cpp, for each picture of a race.
void set_picture(bool counts, double samples);
}
