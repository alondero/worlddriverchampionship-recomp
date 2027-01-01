#include "photo_mode.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <mutex>
#include <utility>

namespace wdc::photo {
namespace {
constexpr float pace = 7.0f, fast_pace = 25.0f;     // m/s
constexpr float roll_speed = 45 * degree, zoom_speed = 40 * degree, orbit_speed = 75 * degree; // radians/s
constexpr float wheel_step = 1.08f;                 // of the angle of view
constexpr float subject_low = -0.4f, subject_high = 3.0f; // how far off the car's middle an orbit may look

struct Rows { Vector forward, left, up; };
Rows rows(float yaw, float pitch, float roll) {
    const float cy = std::cos(yaw), sy = std::sin(yaw), cp = std::cos(pitch), sp = std::sin(pitch);
    const Vector forward{cp * cy, cp * sy, sp}, level{-sy, cy, 0}, upright = cross(forward, level);
    const float cr = std::cos(roll), sr = std::sin(roll);
    return {forward, level * cr + upright * sr, upright * cr - level * sr};
}
bool finite(Vector v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }
float held(float value) { return std::isfinite(value) ? std::clamp(value, -1.0f, 1.0f) : 0; }
float number(float value) { return std::isfinite(value) ? value : 0; }
}

void Surface::add(Vector a, Vector b, Vector c) {
    if (!finite(a) || !finite(b) || !finite(c) || !(cross(b - a, c - a).z > 1e-6f)) return;
    triangles_.push_back({a, b, c, std::min({a.x, b.x, c.x}), std::max({a.x, b.x, c.x}), std::min({a.y, b.y, c.y}), std::max({a.y, b.y, c.y})});
}
float Surface::height(Vector at) const {
    constexpr float reach = 1.5f;
    float under = -INFINITY, over = INFINITY;
    const auto side = [&](Vector from, Vector to) { return (to.x - from.x) * (at.y - from.y) - (to.y - from.y) * (at.x - from.x); };
    for (const Triangle& t : triangles_) {
        if (at.x < t.low_x || at.x > t.high_x || at.y < t.low_y || at.y > t.high_y) continue;
        if (side(t.a, t.b) < 0 || side(t.b, t.c) < 0 || side(t.c, t.a) < 0) continue;
        const Vector normal = cross(t.b - t.a, t.c - t.a);
        const float z = t.a.z - ((at.x - t.a.x) * normal.x + (at.y - t.a.y) * normal.y) / normal.z;
        if (z <= at.z + reach) under = std::max(under, z);
        else over = std::min(over, z);
    }
    return std::isfinite(under) ? under : std::isfinite(over) ? over : NAN;
}

Vector Camera::place_of(const State& s) const {
    if (mode_ == Mode::Free) return s.place;
    return subject_ + s.place - rows(s.yaw, s.pitch, 0).forward * s.distance;
}

void Camera::start(const Pose& from, Vector subject) {
    first_ = from;
    moved_ = false;
    mode_ = Mode::Free;
    subject_ = subject;
    State s;
    s.place = from.position;
    s.yaw = std::atan2(from.forward.y, from.forward.x);
    s.pitch = std::clamp(std::asin(std::clamp(from.forward.z, -1.0f, 1.0f)), -steepest, steepest);
    const Rows level = rows(s.yaw, s.pitch, 0);
    s.roll = std::atan2(dot(from.left, level.up), dot(from.left, level.left));
    s.angle = std::clamp(from.angle, narrowest, widest);
    wanted_ = shown_ = s;
}

void Camera::choose(Mode mode, Vector subject) {
    if (mode == mode_) return;
    const Vector at = place_of(shown_);
    subject_ = subject;
    State s = shown_;
    if (mode == Mode::Free) {
        s.place = at;
        mode_ = mode;
        wanted_ = shown_ = s;
        moved_ = true;
        return;
    }
    // From where it is, turned to the car.
    const Vector way = subject - at;
    const float length = std::sqrt(dot(way, way));
    s.place = {};
    s.distance = length;
    if (length > 0.01f) {
        const float yaw = std::atan2(way.y, way.x);
        s.yaw += std::remainder(yaw - s.yaw, 2 * 3.14159265f);
        s.pitch = std::asin(std::clamp(way.z / length, -1.0f, 1.0f));
    }
    mode_ = mode;
    // What it showed until now, told as an orbit: it looks past the car.
    State from = s;
    from.yaw = shown_.yaw;
    from.pitch = shown_.pitch;
    from.place = at + rows(from.yaw, from.pitch, 0).forward * length - subject;
    shown_ = from;
    wanted_ = s;
    wanted_.distance = std::clamp(s.distance, nearest_orbit, farthest_orbit);
    wanted_.roll = 0;
    moved_ = true;
}

void Camera::change_car(Vector from, Vector to) {
    subject_ = to;
    moved_ = true;
    if (mode_ != Mode::Free) return;
    wanted_.place = wanted_.place + (to - from);
    shown_.place = shown_.place + (to - from);
}

void Camera::keep_inside(State& s, bool wanted, Vector subject, const Ground& ground) const {
    s.pitch = std::clamp(s.pitch, -steepest, steepest);
    s.angle = std::clamp(s.angle, narrowest, widest);
    const auto lowest = [&](Vector at) {
        const float height = ground ? ground(at) : NAN;
        return (std::isfinite(height) ? height : subject.z - 1.0f) + clearance;
    };
    if (mode_ == Mode::Free) {
        Vector away = s.place - subject;
        if (const float length = std::hypot(away.x, away.y); length > leash) {
            away.x *= leash / length;
            away.y *= leash / length;
            s.place.x = subject.x + away.x;
            s.place.y = subject.y + away.y;
        }
        s.place.z = std::min(s.place.z, subject.z + highest);
        s.place.z = std::max(s.place.z, lowest(s.place));
        return;
    }
    if (wanted) {                               // what is shown may still be on its way in
        s.distance = std::clamp(s.distance, nearest_orbit, farthest_orbit);
        s.place.z = std::clamp(s.place.z, subject_low, subject_high);
    }
    // Around the car and never below the road: the circle ends where it would.
    for (int i = 0; i < 24; ++i) {              // the ground is another where it comes to
        const Vector at = place_of(s);
        const float low = lowest(at);
        if (at.z >= low - 1e-4f) break;
        const float middle = at.z + std::sin(s.pitch) * s.distance;
        s.pitch = std::asin(std::clamp((middle - low) / std::max(s.distance, 0.01f), -1.0f, 1.0f));
    }
    s.pitch = std::max(s.pitch, -steepest);
}

void Camera::advance(const Motion& m, float seconds, Vector subject, const Ground& ground) {
    if (!(seconds > 0) || !finite(subject)) return;
    seconds = std::min(seconds, 0.1f);
    const bool asks = m.right != 0 || m.ahead != 0 || m.rise != 0 || m.roll != 0 || m.widen != 0 || m.yaw != 0 || m.pitch != 0 || m.zoom != 0;
    if (asks) moved_ = true;
    if (!moved_) return;                        // still exactly the picture that it began with
    subject_ = subject;
    State& w = wanted_;
    // Narrow lenses turn slower, as the picture moves faster with them.
    const float fine = std::min(w.angle / (45 * degree), 1.0f);
    w.yaw += number(m.yaw) * (mode_ == Mode::Free ? fine : 1);
    w.pitch += number(m.pitch) * (mode_ == Mode::Free ? fine : 1);
    w.roll = std::remainder(w.roll + held(m.roll) * roll_speed * seconds, 2 * 3.14159265f);
    if (std::fabs(w.roll - shown_.roll) > 3.14159265f) shown_.roll += w.roll > shown_.roll ? 2 * 3.14159265f : -2 * 3.14159265f;
    w.angle = w.angle * std::pow(wheel_step, -std::clamp(number(m.zoom), -40.0f, 40.0f)) + held(m.widen) * zoom_speed * fine * seconds;
    const float way = (m.fast ? fast_pace : pace) * seconds;
    if (mode_ == Mode::Free) {
        const Rows r = rows(w.yaw, w.pitch, 0);
        w.place = w.place + r.forward * (held(m.ahead) * way) - r.left * (held(m.right) * way) + Vector{0, 0, held(m.rise) * way};
    } else {
        w.yaw += held(m.right) * orbit_speed * seconds;
        w.distance *= std::exp(-held(m.ahead) * (m.fast ? 2.5f : 1.0f) * seconds);
        w.place.z += held(m.rise) * 1.5f * seconds;
    }
    keep_inside(w, true, subject, ground);

    State& s = shown_;
    const float share = 1 - std::exp(-settling * seconds);
    const auto follow = [&](float& value, float to) {
        value += (to - value) * share;
        if (std::fabs(to - value) < 1e-5f) value = to;
    };
    for (float Vector::*axis : {&Vector::x, &Vector::y, &Vector::z}) follow(s.place.*axis, w.place.*axis);
    follow(s.yaw, w.yaw);
    follow(s.pitch, w.pitch);
    follow(s.roll, w.roll);
    follow(s.angle, w.angle);
    follow(s.distance, w.distance);
    keep_inside(s, false, subject, ground);
}

Pose Camera::pose() const {
    if (!moved_) return first_;
    const Rows r = rows(shown_.yaw, shown_.pitch, shown_.roll);
    return {r.forward, r.left, r.up, place_of(shown_), shown_.angle};
}

void change(Look& look, Control control, int steps) {
    const Range& range = ranges[int(control)];
    float& value = look.value[int(control)];
    value = std::clamp(value + float(steps) * range.step, range.least, range.most);
}

namespace {
std::mutex mutex;
Asked asked;
View shown;
bool export_wanted = false;
unsigned export_count = 0;
double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
}

void toggle() { std::lock_guard lock(mutex); asked.toggle = !asked.toggle; }
void leave() { std::lock_guard lock(mutex); asked.leave = true; }
void move(const Motion& m) {
    std::lock_guard lock(mutex);
    Motion& to = asked.motion;
    to.right = m.right; to.ahead = m.ahead; to.rise = m.rise; to.roll = m.roll; to.widen = m.widen; to.fast = m.fast;
    to.yaw += m.yaw; to.pitch += m.pitch; to.zoom += m.zoom;
}
void turn(float yaw, float pitch) { std::lock_guard lock(mutex); asked.motion.yaw += yaw; asked.motion.pitch += pitch; }
void zoom(float steps) { std::lock_guard lock(mutex); asked.motion.zoom += steps; }
void next_mode() { std::lock_guard lock(mutex); asked.next_mode = !asked.next_mode; }
void next_car(int by) { std::lock_guard lock(mutex); asked.cars += by; }
void select_control(int by) {
    std::lock_guard lock(mutex);
    constexpr int count = int(Control::Count);
    shown.control = ((shown.control + by) % count + count) % count;
}
void change_control(int by) { std::lock_guard lock(mutex); change(shown.look, Control(shown.control), by); }
void toggle_hud() { std::lock_guard lock(mutex); hud_shown = shown.hud = !shown.hud; }
void toggle_panel() { std::lock_guard lock(mutex); shown.panel = !shown.panel; }
void export_picture() { std::lock_guard lock(mutex); if (shown.active) export_wanted = true; }

Asked take() {
    std::lock_guard lock(mutex);
    Asked result = asked;
    Motion held = asked.motion;
    held.yaw = held.pitch = held.zoom = 0;
    asked = {};
    asked.motion = held;
    return result;
}
View view() { std::lock_guard lock(mutex); return shown; }
void publish(Mode mode, int car, float angle, const postfx::Focus& focus) {
    std::lock_guard lock(mutex);
    shown.mode = mode;
    shown.car = car;
    shown.angle = angle / degree;
    shown.focus = focus;
}
void begin(bool held_before) {
    std::lock_guard lock(mutex);
    asked.motion = {};
    shown = {};
    shown.active = true;
    shown.held_before = held_before;
    hud_shown = false;
    on.store(true, std::memory_order_release);
}
void finish() {
    std::lock_guard lock(mutex);
    asked.motion = {};
    shown.active = false;
    export_wanted = false;
    on.store(false, std::memory_order_release);
}
void note(const std::string& text) {
    std::lock_guard lock(mutex);
    shown.note = text;
    shown.noted = now();
}
bool take_export() { std::lock_guard lock(mutex); return std::exchange(export_wanted, false); }
void exported(const std::string& file) {
    note(file.empty() ? "The picture could not be saved" : "Saved " + file);
    std::lock_guard lock(mutex);
    if (!file.empty()) ++export_count;
}
unsigned exports() { std::lock_guard lock(mutex); return export_count; }
}
