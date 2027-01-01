#include "replay_bar.h"
#include "photo_mode.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>

namespace wdc::ui {
namespace {
constexpr double stays = 3, fades = 0.3;
std::atomic<double> moved{-100};
double now_seconds() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
double seconds_left(const director::Status& s, double now) { return std::max(moved.load(std::memory_order_relaxed), s.touched) + stays - now; }

constexpr float bar_height = 104, button = 44, gap = 8;
constexpr float speed_width = 62, car_width = 132, photo_width = 92;
constexpr float buttons_width = 5 * button + 6 * speed_width + 2 * button + car_width + photo_width + 16 * gap;
constexpr Color ground = rgb(0x0B1017, 0.84f), plain = rgb(0xF5F7FA), dim = rgb(0x8FA0B3), accent = rgb(0xFF9C19), raised = rgb(0x1D2733);

std::string clock(int samples) {
    const int seconds = std::max(samples, 0) / director::samples_each_second;
    char text[16];
    std::snprintf(text, sizeof(text), "%d:%02d", seconds / 60, seconds % 60);
    return text;
}
void triangle(Canvas& canvas, float x, float y, float size, bool right, Color color) {
    const float tip = right ? x + size * 0.5f : x - size * 0.5f, base = right ? x - size * 0.4f : x + size * 0.4f;
    canvas.quad({base, y - size * 0.55f, tip, y, tip, y, base, y + size * 0.55f}, {color, color, color, color});
}
}

std::vector<BarPart> bar_parts(float width, float height) {
    const float wide = std::min(width - 32, buttons_width + 40), left = (width - wide) / 2, top = height - bar_height - 28;
    // A narrow screen gets smaller buttons, not fewer.
    const float scale = std::min((wide - 40) / buttons_width, 1.0f);
    std::vector<BarPart> parts{{BarPart::Timeline, 0, left + 84, top + 14, wide - 168, 22}};
    float x = left + (wide - buttons_width * scale) / 2;
    const auto add = [&](BarPart::Kind kind, float size, float after = gap, int index = 0) {
        parts.push_back({kind, index, x, top + 46, size * scale, button});
        x += (size + after) * scale;
    };
    add(BarPart::Back, button);
    add(BarPart::StepBack, button);
    add(BarPart::Play, button);
    add(BarPart::StepOn, button);
    add(BarPart::Ahead, button, 2.5f * gap);
    for (int i = 0; i < int(director::speeds.size()); ++i) add(BarPart::Speed, speed_width, i + 1 < int(director::speeds.size()) ? 0 : 2.5f * gap, i);
    add(BarPart::PreviousCar, button, 0);
    add(BarPart::CarName, car_width, 0);
    add(BarPart::NextCar, button, 2.5f * gap);
    add(BarPart::Photo, photo_width, 0);
    return parts;
}
std::optional<BarHit> bar_hit(float width, float height, float x, float y) {
    for (const BarPart& part : bar_parts(width, height))
        if (x >= part.x && x <= part.x + part.width && y >= part.y && y <= part.y + part.height)
            return BarHit{part, std::clamp((x - part.x) / part.width, 0.0f, 1.0f)};
    return std::nullopt;
}
void press(const BarHit& hit) {
    using director::Wish;
    switch (hit.part.kind) {
    case BarPart::Timeline: director::seek(int(hit.share * float(director::status().length))); break;
    case BarPart::Back: director::skip(-skip_samples); break;
    case BarPart::StepBack: director::ask(Wish::StepBack); break;
    case BarPart::Play: director::ask(Wish::PlayOrPause); break;
    case BarPart::StepOn: director::ask(Wish::StepOn); break;
    case BarPart::Ahead: director::skip(skip_samples); break;
    case BarPart::Speed: director::set_speed(hit.part.index); break;
    case BarPart::PreviousCar: director::ask(Wish::PreviousCar); break;
    case BarPart::CarName: case BarPart::NextCar: director::ask(Wish::NextCar); break;
    case BarPart::Photo: photo::toggle(); break;
    }
}

void show_bar() { moved.store(now_seconds(), std::memory_order_relaxed); }
bool bar_wanted() {
    const auto status = director::status();
    return status.available && !photo::active() && seconds_left(status, now_seconds()) > 0;
}

void draw_bar(Canvas& canvas, float width, float height, double now) {
    const auto s = director::status();
    const double left = seconds_left(s, now);
    if (!s.available || photo::active() || left <= 0) return;
    canvas.fade(float(std::min(left / fades, 1.0)));
    const auto parts = bar_parts(width, height);
    const BarPart& line = parts.front();
    canvas.rectangle(line.x - 84, line.y - 14, line.width + 168, bar_height, ground, 14);

    const float done = s.length > 1 ? std::clamp(float(s.sample) / float(s.length - 1), 0.0f, 1.0f) : 0, middle = line.y + line.height / 2;
    canvas.text(clock(s.sample), line.x - 14, middle + 7, 20, plain, Align::Right);
    canvas.text(clock(s.length), line.x + line.width + 14, middle + 7, 20, dim);
    canvas.rectangle(line.x, middle - 3, line.width, 6, raised, 3);
    canvas.rectangle(line.x, middle - 3, std::max(line.width * done, 6.0f), 6, s.seeking ? dim : accent, 3);
    canvas.disc(line.x + line.width * done, middle, 9, plain);

    for (const BarPart& part : parts) {
        const float x = part.x + part.width / 2, y = part.y + part.height / 2, text_y = y + 7;
        switch (part.kind) {
        case BarPart::Timeline: break;
        case BarPart::Back: case BarPart::Ahead: {
            const bool right = part.kind == BarPart::Ahead;
            triangle(canvas, x - 8, y, 18, right, plain);
            triangle(canvas, x + 8, y, 18, right, plain);
            break;
        }
        case BarPart::StepBack: case BarPart::StepOn: {
            const bool right = part.kind == BarPart::StepOn;
            canvas.rectangle(right ? x - 11 : x + 7, y - 10, 4, 20, plain);
            triangle(canvas, right ? x + 4 : x - 4, y, 18, right, plain);
            break;
        }
        case BarPart::Play:
            canvas.disc(x, y, part.height / 2, accent);
            if (s.paused) triangle(canvas, x + 2, y, 22, true, rgb(0x0B1017));
            else for (const float at : {-8.0f, 2.0f}) canvas.rectangle(x + at, y - 9, 6, 18, rgb(0x0B1017));
            break;
        case BarPart::Speed: {
            const bool chosen = part.index == s.speed;
            char text[8];
            std::snprintf(text, sizeof(text), "%gx", director::speeds[size_t(part.index)]);
            if (chosen) canvas.rectangle(part.x + 2, part.y + 4, part.width - 4, part.height - 8, raised, 8);
            canvas.text(text, x, text_y, 20, chosen ? accent : dim, Align::Center);
            break;
        }
        case BarPart::PreviousCar: case BarPart::NextCar: triangle(canvas, x, y, 18, part.kind == BarPart::NextCar, s.cars > 1 ? plain : dim); break;
        case BarPart::CarName:
            canvas.text("Car " + std::to_string(s.car + 1) + " of " + std::to_string(s.cars), x, text_y, 20, plain, Align::Center);
            break;
        case BarPart::Photo:
            canvas.rectangle(part.x, part.y + 4, part.width, part.height - 8, raised, 8);
            canvas.text("Photo", x, text_y, 20, plain, Align::Center);
            break;
        }
    }
    canvas.fade(1);
}
}
