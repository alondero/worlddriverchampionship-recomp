#pragma once
#include "render3d_types.h"

// What src/game_vfx.cpp adds to a view of the modern renderer. Game thread.
namespace wdc::vfx {
void draw_particles(render3d::View& view);
void draw_marks(render3d::View& view);
// Of car number 0 to 7: the flames at its exhausts, `pipe` in its own axes (the
// other one is across), and how brightly a brake disc glows, 0 to 1.
void draw_flames(render3d::View& view, int car, const render3d::Pose& pose, render3d::Vec3 pipe);
float brake_glow(int car, int wheel);
}
