#pragma once
#include "graphics_config.h"
#include "perf_metrics.h"
#include "race_telemetry.h"

namespace wdc::ui {
class Canvas;

// Where a panel may draw, in units of a 1080-line screen.
struct Area { float left, top, right, bottom; };
// The part of a `width` by `height` output that the race panel uses: inside the
// game's picture, and no further out than the HUD position setting allows.
Area hud_area(const graphics::Settings& settings, float width, float height);

// The port's race panel. Keeps what moves smoothly between two pictures.
// Presentation thread.
class RaceHud {
public:
    void draw(Canvas& canvas, const telemetry::Snapshot& snapshot, const graphics::Settings& settings, Area area, double now);

private:
    void cluster(Canvas& canvas, const telemetry::Snapshot& s, bool metric, float x, float y, float size);
    void map(Canvas& canvas, const telemetry::Snapshot& s, float left, float bottom);
    void place(Canvas& canvas, const telemetry::Snapshot& s, float left, float top);
    void times(Canvas& canvas, const telemetry::Snapshot& s, float right, float top);
    void delta(Canvas& canvas, const telemetry::Snapshot& s, float x, float top);
    void radar(Canvas& canvas, const telemetry::Snapshot& s, float x, float y);
    void pedals(Canvas& canvas, const telemetry::Snapshot& s, float right, float bottom);
    void target(Canvas& canvas, const telemetry::Snapshot& s, bool metric, float x, float top);

    double before_ = 0;
    float opacity_ = 0, rpm_ = 0, speed_ = 0, delta_ = 0, radar_ = 0, throttle_ = 0, brake_ = 0, steering_ = 0, slide_[2]{};
    float abs_ = 0, traction_ = 0;  // how bright their lamps are
};

// The performance display in the corner of the window. Presentation thread.
void draw_performance(Canvas& canvas, const perf::Snapshot& metrics, bool detailed, float left, float top);

// The document that holds both, below the settings and never in their way.
// Presentation thread: create once after the UI is initialized, update before
// each picture's UI.
void create_overlay();
void update_overlay(bool settings_open);
}
