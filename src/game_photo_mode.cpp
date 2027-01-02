#include "game_photo_mode.h"
#include "photo_mode.h"
#include "game_car.h"
#include "game_track.h"
#include "game_netplay.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "log.h"
#include "race_globals.h"
#include <algorithm>
#include <bit>
#include <chrono>
#include <cstring>
#include <utility>
#include <vector>

extern "C" {
void pause_or_resume_race(uint8_t*, recomp_context*); // player: pauses or resumes, from the next frame on
}

namespace wdc::photo {
namespace {
using guest::address;
using layout::Car, layout::Scene, layout::GroundTriangle, layout::Display;
using SceneCamera = layout::Camera;
namespace track = wdc::track;
constexpr uint32_t first_demonstration = 10;    // race kinds from here on are no races
constexpr uint32_t chasing = 3;                 // a Scene::view_kind that shows the car itself
constexpr float middle = 0.35f;                 // of a car, over its body's origin
constexpr float car_radius = 2.9f;

uint32_t word(const uint8_t* rdram, uint32_t at) { return render::race::word(rdram, at); }
float real(const uint8_t* rdram, uint32_t at) { return std::bit_cast<float>(word(rdram, at)); }
Vector vector_at(const uint8_t* rdram, uint32_t at) { return {real(rdram, at), real(rdram, at + 4), real(rdram, at + 8)}; }

struct Studio {
    photo::Camera camera;
    Surface surface;
    Vector surface_middle;
    int car = -1;               // the one it looks at
    Vector subject;
    bool started = false, held_before = false;
    Asked asked;
    double last = 0;
    std::vector<std::pair<uint32_t, uint32_t>> undo; // address, word
} s;

uint32_t car_at(int index) { return globals::cars.address + uint32_t(index) * uint32_t(Car::bytes); }
int car_count(const uint8_t* rdram) { return std::clamp(int(word(rdram, globals::race_car_count.address)), 1, 8); }

void write(uint8_t* rdram, uint32_t at, uint32_t value) {
    s.undo.emplace_back(at, word(rdram, at));
    std::memcpy(rdram + (at - guest::ram), &value, sizeof(value));
}
void write(uint8_t* rdram, uint32_t at, float value) { write(rdram, at, std::bit_cast<uint32_t>(value)); }
void write(uint8_t* rdram, uint32_t at, Vector v) {
    write(rdram, at, v.x);
    write(rdram, at + 4, v.y);
    write(rdram, at + 8, v.z);
}

// The track's ground mesh around a place, float32 metres, read from the loaded
// track (src/game_ground_probe.cpp has its layout). It does not change in a race.
void survey(uint8_t* rdram, Vector around) {
    constexpr float reach = leash + 20;
    s.surface.clear();
    s.surface_middle = around;
    // A mesh that is not whole only costs the camera its ground.
    const auto there = [](uint32_t at, uint64_t count, uint32_t bytes) {
        return at >= guest::ram && at < guest::ram_end && (at & 3) == 0 && count * bytes <= guest::ram_end - at;
    };
    const uint32_t loaded = globals::track(rdram);
    if (!there(loaded, 1, track::data_bytes)) return;
    const gpr group = ADD32(loaded, track::ground), table = MEM_W(track::entries, group);
    const int32_t sections = MEM_W(track::entry_count, group);
    if (sections < 0 || !there(uint32_t(table), uint32_t(sections), 4)) return;
    for (int32_t i = 0; i < sections; ++i) {
        const gpr section = MEM_W(i * 4, table);
        if (section == 0) continue;
        if (!there(uint32_t(section), 1, track::links + 4)) continue;
        const gpr corners = MEM_W(track::vertices, section), first = MEM_W(track::triangles, section);
        const uint32_t vertices = MEM_W(track::vertex_count, section), triangles = MEM_W(track::triangle_count, section);
        if (!there(uint32_t(corners), vertices, track::vertex_bytes) || !there(uint32_t(first), triangles, GroundTriangle::bytes)) continue;
        for (uint32_t t = 0; t < triangles; ++t) {
            Vector v[3];
            bool whole = true;
            for (int corner = 0; corner < 3; ++corner) {
                const gpr number = MEM_HU(GroundTriangle::vertices + corner * 2, ADD32(first, t * GroundTriangle::bytes));
                if (!(whole = number < vertices)) break;
                v[corner] = vector_at(rdram, uint32_t(ADD32(corners, number * track::vertex_bytes)));
            }
            if (!whole) continue;
            const auto apart = [](float a, float b, float c, float from) { return std::min({a, b, c}) > from + reach || std::max({a, b, c}) < from - reach; };
            if (apart(v[0].x, v[1].x, v[2].x, around.x) || apart(v[0].y, v[1].y, v[2].y, around.y)) continue;
            s.surface.add(v[0], v[1], v[2]);
        }
    }
}

bool possible(const uint8_t* rdram) {
    return !netrace::race.active && word(rdram, globals::next_race_kind.address) < first_demonstration && word(rdram, globals::cars_simulated.address) != 0 &&
        word(rdram, globals::race_leaving.address) == 0 && word(rdram, globals::results_page.address) == 0 &&
        int32_t(word(rdram, globals::race_steps.address)) > 0;
}

// Where the car is in the picture, for a blur around it. Right of the middle is
// positive; a mirrored course is drawn the other way round.
postfx::Focus focus_of(const Pose& pose, Vector subject, float shape, bool mirrored) {
    const Vector way = subject - pose.position;
    const float depth = dot(way, pose.forward), tall = 2 * std::tan(pose.angle / 2);
    if (!(depth > 0.5f)) return {0.5f, 0.5f, 4};    // behind the camera: nothing to single out
    const float right = -dot(way, pose.left) / (depth * tall) * (mirrored ? -1.0f : 1.0f);
    return {0.5f + right / shape, 0.5f - dot(way, pose.up) / (depth * tall), car_radius / (depth * tall)};
}
}

bool holds_menu() { return active(); }

void frame(uint8_t* rdram, const guest::Frame& frame) {
    const Asked asked = take();
    const bool held = word(rdram, globals::race_held.address) != 0 || word(rdram, globals::pause_next.address) != 0;
    if (!active()) {
        if (!asked.toggle || !possible(rdram)) return;
        s = {};
        s.held_before = held;
        if (!held) frame.call(pause_or_resume_race, 0);
        begin(held);
        log(LogLevel::Info, "[wdc:photo] opened at step %d\n", int(word(rdram, globals::race_steps.address)));
        return;
    }
    if (asked.toggle || asked.leave || !held || !possible(rdram)) {
        if (held && !s.held_before) frame.call(pause_or_resume_race, 0);
        finish();
        log(LogLevel::Info, "[wdc:photo] closed at step %d\n", int(word(rdram, globals::race_steps.address)));
        return;
    }
    // Both wishes of one frame count, and the picture takes them.
    s.asked.next_mode ^= asked.next_mode;
    s.asked.cars += asked.cars;
    const float yaw = s.asked.motion.yaw + asked.motion.yaw, pitch = s.asked.motion.pitch + asked.motion.pitch, zoom = s.asked.motion.zoom + asked.motion.zoom;
    s.asked.motion = asked.motion;
    s.asked.motion.yaw = yaw;
    s.asked.motion.pitch = pitch;
    s.asked.motion.zoom = zoom;
}

void place(uint8_t* rdram) {
    s.undo.clear();
    if (!active()) return;
    const uint32_t scene = globals::scenes.address, camera = word(rdram, scene + Scene::active_camera);
    if (camera < guest::ram || camera > guest::ram_end - SceneCamera::bytes || (camera & 3)) return;
    const int cars = car_count(rdram);
    const auto subject_of = [&](int car) { return vector_at(rdram, car_at(car) + Car::position) + Vector{0, 0, middle}; };
    const double now = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    if (!s.started) {
        s.started = true;
        s.car = std::clamp(int((word(rdram, scene + Scene::car) - globals::cars.address) / uint32_t(Car::bytes)), 0, cars - 1);
        s.subject = subject_of(s.car);
        s.camera.start({vector_at(rdram, camera + SceneCamera::forward), vector_at(rdram, camera + SceneCamera::left), vector_at(rdram, camera + SceneCamera::up),
            vector_at(rdram, camera + SceneCamera::position), 2 * real(rdram, camera + SceneCamera::half_angle)}, s.subject);
        survey(rdram, s.subject);
        s.last = now;
    }
    const Asked asked = std::exchange(s.asked, {});
    s.asked.motion = asked.motion;
    s.asked.motion.yaw = s.asked.motion.pitch = s.asked.motion.zoom = 0;
    if (asked.cars != 0) {
        s.car = ((s.car + asked.cars) % cars + cars) % cars;
        const Vector next = subject_of(s.car);
        s.camera.change_car(s.subject, next);
        s.subject = next;
        survey(rdram, next);
    }
    if (asked.next_mode) s.camera.choose(s.camera.mode() == Mode::Free ? Mode::Orbit : Mode::Free, s.subject);
    Motion motion = asked.motion;
    const bool mirrored = word(rdram, globals::race_track_mirrored.address) != 0;
    if (mirrored) {
        motion.right = -motion.right;
        motion.yaw = -motion.yaw;
        motion.roll = -motion.roll;
    }
    s.camera.advance(motion, float(now - s.last), s.subject, [](Vector at) { return s.surface.height(at); });
    s.last = now;

    const Pose pose = s.camera.pose();
    write(rdram, camera + SceneCamera::forward, pose.forward);
    write(rdram, camera + SceneCamera::left, pose.left);
    write(rdram, camera + SceneCamera::up, pose.up);
    write(rdram, camera + SceneCamera::position, pose.position);
    // All of a camera's lens words agree, so that what is left out fits what is shown.
    // The drawing writes the horizontal extent and the scale itself; here they are only kept.
    write(rdram, scene + Scene::pixels_per_unit, word(rdram, scene + Scene::pixels_per_unit));
    const float half = pose.angle / 2, sine = std::sin(half), cosine = std::cos(half);
    write(rdram, camera + SceneCamera::horizontal_extent, word(rdram, camera + SceneCamera::horizontal_extent));
    write(rdram, camera + SceneCamera::half_angle, half);
    write(rdram, camera + SceneCamera::sine, sine);
    write(rdram, camera + SceneCamera::cosine, cosine);
    write(rdram, camera + SceneCamera::tangent, sine / cosine);
    write(rdram, camera + SceneCamera::cotangent, cosine / sine);
    // The track is listed around the scene's car, and a view from behind shows that car too.
    write(rdram, scene + Scene::car, car_at(s.car));
    write(rdram, scene + Scene::view_kind, chasing);
    write(rdram, scene + Scene::look_back, 0u);
    write(rdram, scene + Scene::camera_mode, uint32_t(layout::follows_car));
    if (!hud_shown.load(std::memory_order_relaxed)) {
        write(rdram, scene + Scene::hud_overridden, 1u);
        write(rdram, scene + Scene::override_level, 0u);
    }
    for (uint32_t other = 1; other < std::min(word(rdram, globals::scene_count.address), 4u); ++other)
        write(rdram, scene + other * Scene::bytes + Scene::shown, 0u);

    const uint32_t screen = word(rdram, globals::display.address);
    float shape = 4.0f / 3;
    if (screen >= guest::ram && screen < guest::ram_end - Display::bytes) {
        shape = std::max(real(rdram, screen + Display::picture_aspect), 1.0f);
        // The whole picture, also of a letterboxed or a divided one.
        const uint32_t width = word(rdram, screen + Display::width), height = word(rdram, screen + Display::height);
        for (const auto& [field, value] : {std::pair{Scene::left, 0u}, {Scene::top, 0u}, {Scene::width, width}, {Scene::height, height}, {Scene::right, width}, {Scene::bottom, height}})
            write(rdram, scene + field, value);
    }
    publish(s.camera.mode(), s.car, pose.angle, focus_of(pose, s.subject, shape, mirrored));
}

void restore(uint8_t* rdram) {
    for (auto it = s.undo.rbegin(); it != s.undo.rend(); ++it)
        std::memcpy(rdram + (it->first - guest::ram), &it->second, sizeof(it->second));
    s.undo.clear();
}
}
