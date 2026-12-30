#include "canvas.h"
#include "race_hud.h"
#include <algorithm>
#include <cstdio>

namespace wdc::ui {
namespace {
constexpr Color ink = rgb(0xF5F7FA), quiet = rgb(0xF5F7FA, 0.65f), good = rgb(0x3DDC84), slow = rgb(0xFFB81C), bad = rgb(0xFF4B4B);
template <typename... Args>
std::string print(const char* format, Args... args) {
    char text[96];
    std::snprintf(text, sizeof(text), format, args...);
    return text;
}
Color judge(float milliseconds, float target) {
    return target <= 0 || milliseconds <= target * 1.15f ? good : milliseconds <= target * 1.6f ? slow : bad;
}
}

void draw_performance(Canvas& c, const perf::Snapshot& m, bool detailed, float left, float top) {
    const float mean = m.pictures.mean_ms;
    const std::string fps = print("%.0f", double(m.pictures.fps));
    if (!detailed) {
        c.rectangle(left, top, 92, 30, rgb(0x0B1017, 0.7f), 7);
        c.text(fps, left + 48, top + 23, 22, judge(mean, m.target_ms), Align::Right);
        c.text("FPS", left + 53, top + 22, 15, quiet);
        return;
    }
    constexpr float width = 344, height = 262, graph_height = 84;
    c.rectangle(left, top, width, height, rgb(0x0B1017, 0.78f), 10);
    c.text(fps, left + 16, top + 44, 42, judge(mean, m.target_ms));
    c.text("FPS", left + 22 + c.text_width(fps, 42), top + 43, 17, quiet);
    c.text(print("1%% low %.0f", double(m.pictures.low_fps)), left + width - 16, top + 28, 18, ink, Align::Right);
    c.text(print("%.1f ms, worst %.1f", double(mean), double(m.pictures.worst_ms)), left + width - 16, top + 50, 16, quiet, Align::Right);

    // One bar for each picture, the newest at the right, with a line at the wanted time.
    const float x = left + 16, y = top + 64, wide = width - 32;
    const float target = m.target_ms > 0 ? m.target_ms : std::max(mean, 1.0f), full = target * 3;
    c.rectangle(x, y, wide, graph_height, rgb(0xFFFFFF, 0.06f), 3);
    constexpr std::size_t bars = 156;
    const std::size_t count = std::min(m.graph_count, bars);
    const float step = wide / float(bars);
    for (std::size_t i = 0; i < count; ++i) {
        const float value = m.graph[m.graph_count - count + i], tall = std::clamp(value / full, 0.02f, 1.0f) * graph_height;
        c.rectangle(x + wide - float(count - i) * step, y + graph_height - tall, step * 0.8f, tall, judge(value, m.target_ms).faded(0.9f));
    }
    c.rectangle(x, y + graph_height - graph_height / 3, wide, 1.5f, rgb(0xFFFFFF, 0.55f));

    float row = y + graph_height + 24;
    const auto line = [&](const char* name, const std::string& value) {
        c.text(name, x, row, 17, quiet, Align::Left, false);
        c.text(value, x + wide, row, 17, ink, Align::Right);
        row += 21;
    };
    line("Graphics card", print("%.1f ms", double(m.gpu_ms)));
    line("Resolution", m.resolution > 0 ? print(m.dynamic ? "%.1fx dynamic" : "%.0fx", double(m.resolution)) : std::string("Auto"));
    line("Race steps, pictures late", m.steps_per_second > 0 ? print("%.1f / s, %u", double(m.steps_per_second), m.late) : std::string("-"));
    line("Free drawing memory", m.arena_free ? print("%u + %u KB", m.arena_free / 1024, m.second_arena_free / 1024) : std::string("-"));
}
}
