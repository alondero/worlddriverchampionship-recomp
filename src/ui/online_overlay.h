#pragma once
#include "canvas.h"

// What an online race shows over the picture: messages, the order of the cars, waiting
// and the results. Sizes in units of a 1080-line screen.
namespace wdc::ui {
bool online_wanted();                   // any thread: there is something to draw
void draw_online(Canvas& canvas, float width, float height); // presentation thread
}
