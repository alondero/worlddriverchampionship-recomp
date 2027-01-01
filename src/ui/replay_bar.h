#pragma once
#include "canvas.h"
#include "replay_director.h"
#include <optional>
#include <vector>

// The bar that directs a replay: its time line and buttons. It shows while the
// mouse moves or a key directs the replay, and for three seconds after. Sizes in
// units of a 1080-line screen.
namespace wdc::ui {
struct BarPart {
    enum Kind { Timeline, Back, StepBack, Play, StepOn, Ahead, Speed, PreviousCar, CarName, NextCar, Photo } kind;
    int index = 0;                      // of a speed
    float x = 0, y = 0, width = 0, height = 0;
};
// The same places for the picture and the mouse. SDL and presentation threads.
std::vector<BarPart> bar_parts(float width, float height);
struct BarHit { BarPart part; float share; }; // along it, 0 to 1
std::optional<BarHit> bar_hit(float width, float height, float x, float y);
constexpr int skip_samples = 5 * director::samples_each_second;
void press(const BarHit& hit);

void show_bar();                        // any thread: the mouse moved
bool bar_wanted();                      // any thread
void draw_bar(Canvas& canvas, float width, float height, double now);
}
