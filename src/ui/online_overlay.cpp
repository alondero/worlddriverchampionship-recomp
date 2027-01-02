#include "online_overlay.h"
#include "game_names.h"
#include "game_netplay.h"
#include "graphics_config.h"
#include "netplay.h"
#include <algorithm>
#include <cstdio>
#include <tuple>

namespace wdc::ui {
namespace {
std::string clock_text(float seconds) {
    const int milliseconds = int(seconds * 1000);
    char text[32];
    std::snprintf(text, sizeof(text), "%d:%02d.%03d", milliseconds / 60000, milliseconds / 1000 % 60, milliseconds % 1000);
    return text;
}
constexpr Color panel = rgb(0x0B1017, 0.80f), ink = rgb(0xF5F7FA), dim = rgb(0xA9B4C2), own_color = rgb(0x4FC3F7), bad = rgb(0xFF8A65);

// Not longer than a row has room for.
std::string shortened(const Canvas& canvas, std::string text, float size, float room, bool bold) {
    if (canvas.text_width(text, size, bold) <= room) return text;
    while (!text.empty() && canvas.text_width(text + "...", size, bold) > room) {
        do text.pop_back(); while (!text.empty() && (uint8_t(text.back()) & 0xC0) == 0x80); // whole UTF-8 letters
        if (!text.empty() && uint8_t(text.back()) >= 0xC0) text.pop_back();
    }
    return text + "...";
}
void draw_results(Canvas& canvas, const netrace::Status& status, float width, float height) {
    constexpr float wide = 1040, line = 50, head = 128, foot = 66;
    const float tall = head + line * float(status.racers.size()) + foot, left = (width - wide) / 2, top = (height - tall) / 2;
    canvas.rectangle(left, top, wide, tall, rgb(0x0B1017, 0.90f), 14);
    canvas.text("Race results", left + 36, top + 58, 38, ink);
    for (const auto& [text, x, align] : {std::tuple{"Driver", 100.0f, Align::Left}, {"Car", 410.0f, Align::Left}, {"Time", 830.0f, Align::Right}, {"Best lap", 1004.0f, Align::Right}})
        canvas.text(text, left + x, top + 106, 20, dim, align, false);
    float y = top + head;
    for (const auto& racer : status.racers) {
        if (racer.own) canvas.rectangle(left + 16, y, wide - 32, line - 4, rgb(0x4FC3F7, 0.18f), 8);
        const Color color = racer.own ? own_color : racer.person ? ink : dim;
        const float base = y + 33;
        canvas.text(std::to_string(racer.place + 1), left + 60, base, 26, color, Align::Right);
        canvas.text(shortened(canvas, racer.name.empty() ? "Computer" : racer.name, 26, 295, racer.person), left + 100, base, 26, color, Align::Left, racer.person);
        canvas.text(shortened(canvas, car_names[std::min<size_t>(size_t(racer.car), car_names.size() - 1)], 22, 250, false), left + 410, base, 22, dim, Align::Left, false);
        char behind[32];
        std::snprintf(behind, sizeof(behind), "%.0f m behind", double(racer.behind));
        canvas.text(racer.finished ? clock_text(racer.seconds) : racer.left ? "Left" : behind, left + 830, base, 24, color, Align::Right, racer.finished);
        canvas.text(racer.best_lap > 0 ? clock_text(racer.best_lap) : "-", left + 1004, base, 24, dim, Align::Right, false);
        y += line;
    }
    canvas.text("Accept or Start: back to your group", left + 36, top + tall - 26, 22, ink, Align::Left, false);
    canvas.text(std::to_string(int(status.leaves_in)) + " s", left + wide - 36, top + tall - 26, 22, dim, Align::Right, false);
}
// Who is where. Below the modern display's lap times, at the left.
void draw_order(Canvas& canvas, const netrace::Status& status, const graphics::Settings& settings, float width, float height) {
    constexpr float wide = 290, line = 32;
    const float picture = settings.aspect == 0 ? std::min(width, height * 4 / 3) : width;
    const float left = (width - picture) / 2 + 44, tall = line * float(status.racers.size()) + 16, top = (height - tall) / 2;
    canvas.rectangle(left, top, wide, tall, rgb(0x0B1017, 0.55f), 10);
    float y = top + 8;
    for (const auto& racer : status.racers) {
        const Color color = racer.own ? own_color : racer.person ? ink : dim;
        canvas.text(std::to_string(racer.place + 1), left + 30, y + 23, 20, color, Align::Right);
        canvas.text(shortened(canvas, racer.name.empty() ? "Computer" : racer.name, 20, 160, racer.person), left + 44, y + 23, 20, color, Align::Left, racer.person);
        char gap[32] = "";
        if (racer.left && !racer.finished) std::snprintf(gap, sizeof(gap), "left");
        else if (racer.finished) std::snprintf(gap, sizeof(gap), "done");
        else if (racer.behind >= 1) std::snprintf(gap, sizeof(gap), "%.0f m", double(racer.behind));
        canvas.text(gap, left + wide - 12, y + 23, 18, dim, Align::Right, false);
        y += line;
    }
}
void draw_line(Canvas& canvas, const std::string& text, float width, float y, Color color, float size = 26) {
    const float wide = canvas.text_width(text, size, false) + 48;
    canvas.rectangle((width - wide) / 2, y, wide, size + 22, panel, 10);
    canvas.text(text, width / 2, y + size + 7, size, color, Align::Center, false);
}
}

bool online_wanted() { return netrace::status().active || !netplay::service().view().notices.empty(); }
void draw_online(Canvas& canvas, float width, float height) {
    const auto status = netrace::status();
    const auto view = netplay::service().view();
    const double now = netplay::now();
    canvas.fade(1);
    if (status.active && !status.leaving) {
        if (status.over) draw_results(canvas, status, width, height);
        else {
            draw_order(canvas, status, graphics::snapshot(), width, height);
            float y = height * 0.24f;
            const auto line = [&](const std::string& text, Color color) { draw_line(canvas, text, width, y, color); y += 58; };
            if (status.waiting) line("Waiting for the others to load", ink);
            else if (view.silence > 0.4) line("Connection trouble. Waiting for the others", bad);
            else if (view.ping > 200 && !view.alone) line("Slow connection, " + std::to_string(view.ping) + " ms", bad);
            if (status.closes_in > 0) line("The race ends in " + std::to_string(int(status.closes_in) + 1) + " s", ink);
        }
    }
    // The newest at the bottom, each for some seconds.
    float y = height - 120 - 56 * float(view.notices.size());
    for (const auto& notice : view.notices) {
        canvas.fade(float(std::clamp(std::min((now - notice.at) / 0.25, (6 - (now - notice.at)) / 0.5), 0.0, 1.0)));
        draw_line(canvas, notice.text, width, y, notice.bad ? bad : ink, 24);
        y += 56;
    }
    canvas.fade(1);
}
}
