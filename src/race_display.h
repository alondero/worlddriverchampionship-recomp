#pragma once
#include "picture_readback.h"
#include "race_motion.h"
#include "recomp.h"
#include <cstdint>

// Draws races at the display's rate. The race keeps its own clock: one step for
// each 1/30 second input sample, exactly as on the console. The game's own
// drawing runs whenever a picture is due and shows the race between its last
// two samples. src/game_race_frame.cpp owns the loop, race_clock.h the timing and
// race_motion.h the placement. docs/reference/timing.md has the whole contract.
//
// Game thread, except where stated. Without a display rate every function here
// leaves the ROM's frame alone.
namespace wdc::race_display {
struct Picture {
    unsigned samples; // to take before drawing it
    double shown;     // of the last sample, above 0 and up to 1
};

// Whether this frame is to be drawn at the display's rate. Looks at the setting
// each time, so a change during a race takes effect with the next picture.
bool active(uint8_t* rdram);
Picture next_picture(uint8_t* rdram);
// Lets the other game threads run, for at most a millisecond.
void wait(uint8_t* rdram);
// The replay director shows this share of the last sample instead.
void show(double share);
// Before a sample is taken.
void remember(const uint8_t* rdram);
// Of an online race, see RaceMotion::shift.
render::RaceMotion& motion();
// Around the drawing of a picture, in race_draw_frame. `finish` presents the
// picture when it is due and puts the race back to its sample.
void begin_drawing(uint8_t* rdram);
void finish_drawing(uint8_t* rdram, recomp_context* ctx);
// Whether a picture of this kind is being drawn, and what became of the one before
// it. Only pictures that begin a sample and have a light's mark in them are copied
// back to RDRAM, because the copy makes the CPU wait for the GPU.
bool drawing();
render::PictureReadback::Last last_picture();
// A light's mark is in the picture being drawn. Before its drawing task is submitted.
void light_marked();
// Gives the screen back to the ROM's swap on the retrace.
void release(const char* reason);
// Input worker thread, for each sample that a race accepts.
void sample_arrived();
}
