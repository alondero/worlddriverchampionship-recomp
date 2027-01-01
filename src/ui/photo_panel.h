#pragma once
#include "canvas.h"

// What photo mode shows over the picture, never in an exported one: its
// controls, how they work, and where the last picture went. And while the race
// is paused, how to get there. Presentation thread.
namespace wdc::ui {
bool photo_panel_wanted();
void draw_photo_panel(Canvas& canvas, float width, float height, double now);
}
