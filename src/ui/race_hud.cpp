#include "race_hud.h"
#include "canvas.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

namespace wdc::ui {
namespace {
using telemetry::Snapshot;
constexpr float pi = 3.14159265f, degree = pi / 180;
constexpr Color ink = rgb(0xF5F7FA), quiet = rgb(0xF5F7FA, 0.62f), faint = rgb(0xF5F7FA, 0.2f);
constexpr Color glass_top = rgb(0x0B1017, 0.52f), glass_bottom = rgb(0x0B1017, 0.72f);
constexpr Color accent = rgb(0xFFB81C), good = rgb(0x3DDC84), bad = rgb(0xFF4B4B), cool = rgb(0x4DA3FF);

std::string clock_text(float seconds) {
    if (!(seconds > 0)) return "-:--.--";
    const int hundredths = int(std::min(seconds, 5999.0f) * 100.0f + 0.001f);
    char text[24];
    std::snprintf(text, sizeof(text), "%d:%02d.%02d", hundredths / 6000, hundredths / 100 % 60, hundredths % 100);
    return text;
}
std::string difference_text(float seconds) {
    char text[24];
    std::snprintf(text, sizeof(text), "%s%.2f", seconds < 0 ? "\u2212" : "+", double(std::min(std::fabs(seconds), 99.99f)));
    return text;
}
void glass(Canvas& c, float x, float y, float width, float height, float radius = 10) {
    c.rectangle(x, y, width, height, glass_top, glass_bottom, radius);
}
const char* ending(int place) { return place == 1 ? "ST" : place == 2 ? "ND" : place == 3 ? "RD" : "TH"; }
}

Area hud_area(const graphics::Settings& settings, float width, float height) {
    const float picture = settings.aspect == 0 ? std::min(width, height * 4 / 3) : width;
    const float widest = settings.hud == 0 ? height * 4 / 3 : settings.hud == 1 ? height * 16 / 9 : picture;
    const float used = std::min(picture, widest), margin = 44;
    return {(width - used) / 2 + margin, margin, (width + used) / 2 - margin, height - margin};
}

void RaceHud::draw(Canvas& canvas, const Snapshot& s, const graphics::Settings& settings, Area area, double now) {
    const float seconds = float(std::clamp(now - before_, 0.0, 0.1));
    before_ = now;
    const auto follow = [&](float& value, float wanted, float per_second) {
        value += (wanted - value) * (1 - std::exp(-per_second * seconds));
    };
    if (!s.shown || s.number == 0) {
        opacity_ = 0; // a menu or a cut must not show the last of it
        rpm_ = s.engine_rpm;
        speed_ = s.speed;
        radar_ = 0;
        return;
    }
    follow(opacity_, 1, 10);
    follow(rpm_, std::max(s.engine_rpm, 800.0f), 22);
    follow(speed_, s.speed, 25);
    follow(delta_, s.has_delta ? s.delta : 0, 8);
    follow(throttle_, s.throttle, 25);
    follow(brake_, s.brake, 25);
    follow(steering_, s.mirrored ? -s.steering : s.steering, 20);
    for (int axle = 0; axle < 2; ++axle) follow(slide_[axle], std::min(s.slide[axle], 1.0f), 15);
    follow(abs_, s.abs, 14);
    follow(traction_, s.traction, 14);
    float nearest = 1e9f;
    for (int i = 0; i < s.cars; ++i)
        if (unsigned(i) != s.own && s.car[i].present && !s.car[i].ghost) nearest = std::min(nearest, std::hypot(s.car[i].ahead, s.car[i].left));
    follow(radar_, telemetry::radar_strength(nearest), 9);

    const bool metric = settings.hud_units == graphics::HudUnits::Game ? s.metric : settings.hud_units == graphics::HudUnits::Metric;
    const bool minimal = settings.hud_style == graphics::HudStyle::Minimal;
    const float middle = (area.left + area.right) / 2, size = minimal ? 0.8f : 1.0f;
    canvas.fade(opacity_);
    cluster(canvas, s, metric, area.right - 150 * size, area.bottom - 142 * size, size);
    // Below the mirror, wherever that ends.
    const float height = area.top + area.bottom, below_mirror = std::max(area.top, s.mirror_bottom * height + 14);
    if (s.target_speed > 0) target(canvas, s, metric, middle, below_mirror + (settings.hud_delta && !minimal ? 74 : 0));
    if (minimal || !s.full) return;
    if (settings.hud_telemetry_bars) pedals(canvas, s, area.right - 322, area.bottom);
    if (s.track) map(canvas, s, area.left, area.bottom);
    if (s.race_kind != 1) place(canvas, s, area.left, area.top);
    times(canvas, s, area.right, area.top);
    if (settings.hud_delta && s.has_delta) delta(canvas, s, middle, below_mirror);
    if (settings.hud_radar && radar_ > 0.01f) radar(canvas, s, middle, area.bottom - 104);
}

// Revolutions on an arc with the change-up lights around it, and inside it the
// gear over the speed.
void RaceHud::cluster(Canvas& c, const Snapshot& s, bool metric, float x, float y, float size) {
    const float top = std::ceil((s.highest_shift_rpm + 700) / 1000) * 1000;
    constexpr float from = 140 * degree, sweep = 260 * degree;
    const float outer = 122 * size, inner = 104 * size;
    const auto angle = [&](float rpm) { return from + sweep * std::clamp(rpm / top, 0.0f, 1.0f); };
    c.disc(x, y, 142 * size, rgb(0x0B1017, 0.74f), rgb(0x0B1017, 0.5f));
    c.arc(x, y, inner, outer, from, from + sweep, rgb(0xFFFFFF, 0.12f), rgb(0xFFFFFF, 0.12f));
    c.arc(x, y, inner, outer, angle(s.highest_shift_rpm), from + sweep, bad.faded(0.45f), bad.faded(0.6f));
    const float at = angle(rpm_);
    const bool over = rpm_ >= s.shift_rpm * 0.985f && s.gear > 0 && s.gear < s.gears;
    c.arc(x, y, inner, outer, from, at, over ? bad : rgb(0xDDE6F0, 0.85f), over ? bad : mix(ink, accent, (rpm_ / s.highest_shift_rpm - 0.5f) * 2));
    c.arc(x, y, inner - 6 * size, outer + 3 * size, at - 0.012f, at + 0.012f, ink, ink);
    for (int thousand = 0; float(thousand) * 1000 <= top; ++thousand) {
        const float a = angle(float(thousand) * 1000), cosine = std::cos(a), sine = std::sin(a);
        c.line(x + cosine * (inner - 3 * size), y + sine * (inner - 3 * size), x + cosine * (inner + 6 * size), y + sine * (inner + 6 * size), 2 * size,
            rgb(0x0B1017, 0.8f));
        const bool red = float(thousand) * 1000 >= s.highest_shift_rpm;
        c.text(std::to_string(thousand), x + cosine * 90 * size, y + sine * 90 * size + 6 * size, 17 * size, red ? bad : quiet, Align::Center);
    }

    constexpr int lamps = 9;
    const int lit = s.gear > 0 && s.gear < s.gears ? telemetry::shift_lights(rpm_, s.shift_rpm, lamps) : 0;
    const bool flash = over && std::fmod(before_, 0.12) < 0.06;
    for (int i = 0; i < lamps; ++i) {
        const float middle = (-90 + float(i - lamps / 2) * 13) * degree, half = 5 * degree;
        const Color color = i < 4 ? good : i < 7 ? accent : bad;
        const Color shown = i < lit ? (flash ? ink : color) : rgb(0xFFFFFF, 0.13f);
        c.arc(x, y, 128 * size, 136 * size, middle - half, middle + half, shown, shown);
    }

    const std::string gear = s.gear < 0 ? "R" : s.gear == 0 ? "N" : std::to_string(s.gear);
    c.text(gear, x, y + 6 * size, 92 * size, over ? bad : ink, Align::Center);
    c.text(std::to_string(telemetry::shown_speed(speed_, metric)), x, y + 62 * size, 54 * size, ink, Align::Center);
    c.text(metric ? "km/h" : "mph", x, y + 84 * size, 18 * size, quiet, Align::Center);
    const auto lamp = [&](const char* text, float left, float light) {
        if (light < 0.02f) return;
        c.rectangle(left - 21 * size, y + 96 * size, 42 * size, 20 * size, accent.faded(light), 5 * size);
        c.text(text, left, y + 112 * size, 15 * size, rgb(0x14181E, light), Align::Center);
    };
    lamp("ABS", x - 25 * size, abs_);
    lamp("TC", x + 25 * size, traction_);
}

void RaceHud::map(Canvas& c, const Snapshot& s, float left, float bottom) {
    const auto& track = *s.track;
    constexpr float most = 236, inset = 14;
    const float width = std::max(track.high.x - track.low.x, 1.0f), height = std::max(track.high.y - track.low.y, 1.0f);
    const float scale = most / std::max(width, height);
    const float wide = width * scale, tall = height * scale, flip = s.mirrored ? -1.0f : 1.0f;
    const float x = left + inset + wide / 2, y = bottom - inset - tall / 2;
    const telemetry::Point middle{(track.low.x + track.high.x) / 2, (track.low.y + track.high.y) / 2};
    const auto to = [&](telemetry::Point p) {
        return telemetry::Point{x + (p.x - middle.x) * scale * flip, y - (p.y - middle.y) * scale};
    };
    std::vector<float> points;
    points.reserve(track.line.size() * 2);
    telemetry::Point last{-1e9f, 0};
    for (const auto& world : track.line) {
        const auto p = to(world);
        if (std::hypot(p.x - last.x, p.y - last.y) < 1.5f) continue;
        points.push_back(p.x);
        points.push_back(p.y);
        last = p;
    }
    const std::size_t count = points.size() / 2;
    if (count < 3) return;
    c.path(points.data(), count, true, 13, rgb(0x0B1017, 0.62f));
    c.path(points.data(), count, true, 5, rgb(0xEAF0F6, 0.92f));
    // The line across the start.
    const float dx = points[2] - points[0], dy = points[3] - points[1], length = std::max(std::hypot(dx, dy), 0.01f);
    c.line(points[0] - dy / length * 9, points[1] + dx / length * 9, points[0] + dy / length * 9, points[1] - dx / length * 9, 3, accent);

    const auto dot = [&](int i, Color color, float radius) {
        const auto p = to(s.car[i].world);
        c.disc(p.x, p.y, radius + 2.5f, rgb(0x0B1017, 0.9f));
        c.disc(p.x, p.y, radius, color);
    };
    for (int i = 0; i < s.cars; ++i)
        if (unsigned(i) != s.own && s.car[i].present)
            dot(i, s.car[i].ghost ? rgb(0xFFFFFF, 0.5f) : s.placed && s.car[i].place < s.place ? bad : cool, 6);
    // Its own car points where it heads.
    const auto& own = s.car[s.own];
    const auto p = to(own.world);
    const float a = own.heading, fx = std::cos(a) * flip, fy = -std::sin(a);
    const auto arrow = [&](float reach, Color color) {
        const float corners[] = {p.x + fx * reach * 1.25f, p.y + fy * reach * 1.25f, p.x - fx * reach * 0.8f - fy * reach * 0.8f, p.y - fy * reach * 0.8f + fx * reach * 0.8f,
            p.x - fx * reach * 0.35f, p.y - fy * reach * 0.35f, p.x - fx * reach * 0.8f + fy * reach * 0.8f, p.y - fy * reach * 0.8f - fx * reach * 0.8f};
        const Color colors[] = {color, color, color, color};
        c.quad(corners, colors);
    };
    arrow(15, rgb(0x0B1017, 0.95f));
    arrow(11, accent);
}

void RaceHud::place(Canvas& c, const Snapshot& s, float left, float top) {
    float x = left;
    if (s.placed) {
        const std::string number = std::to_string(s.place);
        const float wide = c.text_width(number, 66);
        const float width = wide + 104;
        glass(c, x, top, width, 78);
        c.rectangle(x, top, 5, 78, accent, 2.5f);
        c.text(number, x + 20, top + 62, 66, ink);
        c.text(ending(s.place), x + 25 + wide, top + 36, 20, quiet);
        c.text("/ " + std::to_string(s.cars), x + 25 + wide, top + 62, 26, quiet);
        x += width + 10;
    }
    const std::string lap = std::to_string(s.lap), laps = " / " + std::to_string(s.laps);
    const float wide = c.text_width(lap, 44), rest = c.text_width(laps, 26);
    glass(c, x, top, std::max(wide + rest + 36, 96.0f), 78);
    c.text("LAP", x + 18, top + 26, 17, quiet);
    c.text(lap, x + 18, top + 64, 44, ink);
    c.text(laps, x + 18 + wide, top + 64, 26, quiet);
}

void RaceHud::times(Canvas& c, const Snapshot& s, float right, float top) {
    struct Row { const char* name; float value; Color color; };
    std::vector<Row> rows;
    if (s.race_kind == 1) rows.push_back({"TO QUALIFY", s.target_time, accent});
    rows.push_back({"LAST", s.last_lap, s.last_lap > 0 && s.last_lap <= s.best_lap ? good : ink});
    rows.push_back({"BEST", s.best_lap, ink});
    if (s.record_time > 0) rows.push_back({"RECORD", s.record_time, quiet});
    if (s.race_kind != 1) rows.push_back({"RACE", s.race_time, quiet});
    constexpr float width = 262, line = 30;
    const float left = right - width;
    glass(c, left, top, width, 70 + float(rows.size()) * line);
    c.text("LAP TIME", left + 18, top + 26, 17, quiet);
    c.text(clock_text(s.lap_time), right - 18, top + 48, 42, ink, Align::Right);
    float y = top + 84;
    c.rectangle(left + 18, top + 60, width - 36, 1.5f, faint);
    for (const Row& row : rows) {
        c.text(row.name, left + 18, y, 17, quiet);
        c.text(clock_text(row.value), right - 18, y + 1, 23, row.color, Align::Right);
        y += line;
    }
}

// Green to the right while ahead, red to the left while behind.
void RaceHud::delta(Canvas& c, const Snapshot&, float x, float top) {
    constexpr float half = 130, whole = 1.5f; // seconds for a full bar
    const Color color = delta_ < 0 ? good : bad;
    const float reach = std::clamp(-delta_ / whole, -1.0f, 1.0f) * half;
    glass(c, x - half - 10, top, half * 2 + 20, 14, 7);
    c.rectangle(reach < 0 ? x + reach : x, top + 3, std::fabs(reach), 8, color, 4);
    c.rectangle(x - 1.5f, top, 3, 14, ink);
    const std::string text = difference_text(delta_);
    glass(c, x - 58, top + 20, 116, 40, 9);
    c.text(text, x, top + 50, 30, mix(ink, color, std::fabs(delta_) * 20), Align::Center);
}

// The cars around the player's, from above, with their own heading.
void RaceHud::radar(Canvas& c, const Snapshot& s, float x, float y) {
    constexpr float radius = 96, scale = radius / telemetry::radar_range;
    constexpr float car_length = 4.6f, car_width = 2.0f; // metres, about any of the game's cars
    c.fade(opacity_ * radar_);
    c.disc(x, y, radius, rgb(0x0B1017, 0.68f), rgb(0x0B1017, 0.16f));
    c.line(x - radius * 0.86f, y, x + radius * 0.86f, y, 1.2f, faint);
    c.line(x, y - radius * 0.86f, x, y + radius * 0.86f, 1.2f, faint);
    const float flip = s.mirrored ? -1.0f : 1.0f;
    // A side where another car overlaps lights up.
    for (int side : {-1, 1}) {
        float nearest = 1e9f;
        for (int i = 0; i < s.cars; ++i) {
            const auto& car = s.car[i];
            if (unsigned(i) == s.own || !car.present || car.ghost || std::fabs(car.ahead) > car_length || car.left * flip * float(side) <= 0) continue;
            nearest = std::min(nearest, std::fabs(car.left));
        }
        const float alarm = std::clamp((6.0f - nearest) / 3.0f, 0.0f, 1.0f);
        if (alarm <= 0) continue;
        const float middle = side > 0 ? pi : 0; // left of the screen, or right
        c.arc(x, y, radius * 0.82f, radius * 0.95f, middle - 0.6f, middle + 0.6f, bad.faded(alarm * 0.85f), bad.faded(alarm * 0.85f));
    }
    const auto body = [&](float ahead, float left, float turned, Color color) {
        const float px = x - left * flip * scale, py = y - ahead * scale;
        // Forward on the screen is up; a turn to the left goes to its left.
        const float fx = -std::sin(turned) * flip, fy = -std::cos(turned), half = car_length * 0.5f * scale, side = car_width * 0.5f * scale;
        const float corners[] = {px + fx * half - fy * side, py + fy * half + fx * side, px + fx * half + fy * side, py + fy * half - fx * side,
            px - fx * half + fy * side, py - fy * half - fx * side, px - fx * half - fy * side, py - fy * half + fx * side};
        const Color dark = mix(color, rgb(0x0B1017, color.a), 0.35f);
        const Color colors[] = {color, color, dark, dark};
        c.quad(corners, colors);
    };
    for (int i = 0; i < s.cars; ++i) {
        const auto& car = s.car[i];
        const float distance = std::hypot(car.ahead, car.left);
        if (unsigned(i) == s.own || !car.present || car.ghost || distance > telemetry::radar_range) continue;
        const float edge = std::clamp((telemetry::radar_range - distance) / 2.5f, 0.0f, 1.0f);
        body(car.ahead, car.left, car.turned, mix(ink, bad, (7.5f - distance) / 4).faded(edge));
    }
    body(0, 0, 0, accent);
    c.fade(opacity_);
}

void RaceHud::pedals(Canvas& c, const Snapshot&, float right, float bottom) {
    constexpr float width = 176, height = 128;
    const float left = right - width, top = bottom - height;
    glass(c, left, top, width, height);
    const auto upright = [&](float x, float value, Color color, const char* name) {
        constexpr float tall = 82;
        c.rectangle(x, top + 14, 16, tall, rgb(0xFFFFFF, 0.12f), 4);
        c.rectangle(x, top + 14 + tall * (1 - value), 16, tall * value, color, 4);
        c.text(name, x + 8, top + 116, 15, quiet, Align::Center);
    };
    upright(left + 18, std::clamp(brake_, 0.0f, 1.0f), bad, "BRK");
    upright(left + 54, std::clamp(throttle_, 0.0f, 1.0f), good, "THR");
    const float x = left + 88, wide = 72;
    c.rectangle(x, top + 14, wide, 10, rgb(0xFFFFFF, 0.12f), 4);
    c.disc(x + wide / 2 - std::clamp(steering_, -1.0f, 1.0f) * (wide / 2 - 5), top + 19, 7, ink);
    c.text("STEER", x + wide / 2, top + 42, 15, quiet, Align::Center);
    const auto grip = [&](float y, float slide, const char* name) {
        c.rectangle(x, y, wide, 9, rgb(0xFFFFFF, 0.12f), 4);
        c.rectangle(x, y, wide * (1 - slide), 9, mix(good, bad, slide * 1.6f), 4);
        c.text(name, x + wide / 2, y + 24, 15, quiet, Align::Center);
    };
    grip(top + 54, std::clamp(slide_[0], 0.0f, 1.0f), "FRONT");
    grip(top + 92, std::clamp(slide_[1], 0.0f, 1.0f), "REAR");
}

// The speed to reach. The colours change where the ROM's sign does.
void RaceHud::target(Canvas& c, const Snapshot& s, bool metric, float x, float top) {
    const float ratio = s.speed / s.target_speed;
    const Color color = ratio > 1.2f ? bad : ratio > 1.1f ? accent : ink;
    glass(c, x - 92, top, 184, 88);
    c.text("TARGET SPEED", x, top + 24, 17, quiet, Align::Center);
    const std::string speed = std::to_string(telemetry::shown_speed(s.target_speed, metric)), unit = metric ? " km/h" : " mph";
    const float wide = c.text_width(speed, 52), whole = wide + c.text_width(unit, 20);
    c.text(speed, x - whole / 2, top + 74, 52, color);
    c.text(unit, x - whole / 2 + wide, top + 74, 20, quiet);
}
}
