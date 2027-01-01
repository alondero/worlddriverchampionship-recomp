#include "photo_panel.h"
#include "input.h"
#include "photo_mode.h"
#include "race_telemetry.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace wdc::ui {
namespace {
constexpr Color ground = rgb(0x0B1017, 0.82f), plain = rgb(0xF5F7FA), dim = rgb(0x8FA0B3), accent = rgb(0xFF9C19), raised = rgb(0x1D2733);
constexpr double note_stays = 4;

void line(Canvas& canvas, const std::string& text, float width, float y) {
    constexpr float size = 22;
    const float wide = canvas.text_width(text, size, false) + 44;
    canvas.rectangle((width - wide) / 2, y - 30, wide, 42, ground, 10);
    canvas.text(text, width / 2, y, size, plain, Align::Center, false);
}
std::string value_text(int control, float value) {
    char text[24];
    if (control == int(photo::Control::Exposure)) std::snprintf(text, sizeof(text), "%+.2g", double(value));
    else std::snprintf(text, sizeof(text), "%.0f%%", double(value));
    return value == 0 && control == 0 ? "0" : text;
}
bool paused() {
    const auto race = telemetry::latest();
    return race.racing && race.held;
}
}

bool photo_panel_wanted() { return photo::active() || paused(); }

void draw_photo_panel(Canvas& canvas, float width, float height, double now) {
    const bool pad = input::used_gamepad();
    const auto s = photo::view();
    if (!s.active) {
        if (paused()) line(canvas, pad ? "Y: photo mode" : "P: photo mode", width, height - 40);
        return;
    }
    if (const double age = now - s.noted; !s.note.empty() && age < note_stays) {
        canvas.fade(float(std::min((note_stays - age) / 0.4, 1.0)));
        line(canvas, s.note, width, 62);
        canvas.fade(1);
    }
    if (!s.panel) return;
    constexpr float wide = 348, row = 46, top = 120;
    const float x = width - wide - 28, tall = 92 + row * float(photo::Control::Count);
    canvas.rectangle(x, top, wide, tall, ground, 14);
    canvas.text("Photo mode", x + 20, top + 36, 24, plain);
    char text[48];
    std::snprintf(text, sizeof(text), "%s  %.0f\u00B0", s.mode == photo::Mode::Free ? "Free" : "Around the car", double(s.angle));
    canvas.text(text, x + 20, top + 66, 19, dim, Align::Left, false);
    for (int i = 0; i < int(photo::Control::Count); ++i) {
        const auto& range = photo::ranges[i];
        const float value = s.look.value[i], y = top + 84 + row * float(i);
        const bool chosen = i == s.control;
        if (chosen) canvas.rectangle(x + 8, y, wide - 16, row - 4, raised, 8);
        canvas.text(range.name, x + 20, y + 21, 19, chosen ? accent : plain, Align::Left, false);
        canvas.text(value_text(i, value), x + wide - 20, y + 21, 19, plain, Align::Right);
        const float share = (value - range.least) / (range.most - range.least), from = range.least < 0 ? 0.5f : i == int(photo::Control::Contrast) ? 0.5f : 0.0f;
        canvas.rectangle(x + 20, y + 31, wide - 40, 4, chosen ? dim.faded(0.5f) : raised, 2);
        canvas.rectangle(x + 20 + (wide - 40) * std::min(share, from), y + 31, std::max((wide - 40) * std::fabs(share - from), 2.0f), 4, accent, 2);
    }
    line(canvas, pad ? "Sticks: move, look   Triggers: zoom   LB RB: roll   D-pad: picture   Y: around the car   X: next car" :
        "WASD R F: move   Drag: look   Wheel: zoom   Q E: roll   Arrows: picture   Tab: around the car   C: next car", width, height - 88);
    line(canvas, pad ? "A: save   Left stick click: race display   Right stick click: hide this   B: leave" :
        "Enter: save   H: race display   P: hide this   Esc: leave", width, height - 40);
}
}
