// The photo camera, its ground and its picture files, without the game.
#include "photo_mode.h"
#include "picture_export.h"
#include "miniz.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>

using namespace wdc::photo;
namespace {
void require(bool ok, const char* what) {
    if (!ok) throw std::runtime_error(what);
}
bool near(float a, float b, float by = 1e-3f) { return std::fabs(a - b) <= by; }
float length(Vector v) { return std::sqrt(dot(v, v)); }
constexpr Vector car{100, 200, 1};
float flat(Vector) { return 0.5f; }
constexpr float picture = 1 / 60.0f;

// Axes of length 1 at right angles, the same hand as the game's.
void require_axes(const Pose& p) {
    require(near(length(p.forward), 1) && near(length(p.left), 1) && near(length(p.up), 1), "an axis is not of length 1");
    require(near(dot(p.forward, p.left), 0) && near(dot(p.forward, p.up), 0) && near(dot(p.left, p.up), 0), "the axes are not square");
    require(near(length(cross(p.forward, p.left) - p.up), 0), "the axes changed hands");
}
Pose behind_car() {
    Pose p;
    p.position = {92, 200, 3};
    p.angle = 44.3f * degree;
    return p;
}
Camera started() {
    Camera c;
    c.start(behind_car(), car);
    return c;
}
void run(Camera& c, const Motion& m, float seconds, const Ground& ground = flat) {
    for (float t = 0; t < seconds; t += picture) {
        c.advance(m, picture, car, ground);
        const Pose p = c.pose();
        require_axes(p);
        require(p.angle >= narrowest - 1e-5f && p.angle <= widest + 1e-5f, "the lens left its range");
        require(p.position.z >= 0.5f + clearance - 0.01f, "the camera is in the ground");
        const Vector away = p.position - car;
        require(std::hypot(away.x, away.y) <= leash + 0.01f && away.z <= highest + 0.01f, "the camera left its car");
    }
}

void begins_unmoved() {
    Camera c = started();
    for (int i = 0; i < 100; ++i) c.advance({}, picture, car, flat);
    require(c.pose() == behind_car(), "the picture changed before anything was asked");
    // A start that rolls, looks up and has a wide lens comes back the same from the angles.
    Motion m;
    m.zoom = 1e-4f;
    c.advance(m, 1e-4f, car, flat);
    const Pose p = c.pose(), q = behind_car();
    require(near(length(p.position - q.position), 0) && near(length(p.forward - q.forward), 0) && near(p.angle, q.angle), "the first motion jumps");
}

void moves_freely() {
    Camera c = started();
    Motion m;
    m.ahead = 1;
    run(c, m, 0.5f);
    c.settle();
    require(near(c.pose().position.x, 92 + 3.5f, 0.2f) && near(c.pose().position.y, 200, 0.01f), "ahead is not along the view");
    c = started();
    m = {};
    m.right = 1;
    run(c, m, 0.5f);
    c.settle();
    require(near(c.pose().position.y, 200 - 3.5f, 0.2f), "right is not to the right");
    c = started();
    m = {};
    m.yaw = 0.5f;
    c.advance(m, picture, car, flat);
    c.settle();
    require(c.pose().forward.y > 0.3f, "left is not to the left");
    m = {};
    m.pitch = 100;
    run(c, m, 1);
    require(near(std::asin(c.pose().forward.z), steepest, 0.01f), "looks past straight up");
    m.pitch = -200;
    run(c, m, 1);
    require(near(std::asin(c.pose().forward.z), -steepest, 0.01f), "looks past straight down");
    c = started();
    m = {};
    m.roll = 1;
    run(c, m, 1);
    c.settle();
    require(near(std::atan2(c.pose().left.z, c.pose().up.z), 45 * degree, 0.03f), "rolls by another angle");
    run(c, m, 20); // any number of turns
}

void keeps_bounds() {
    Camera c = started();
    Motion m;
    m.widen = 1;
    run(c, m, 10);
    require(near(c.pose().angle, widest), "does not reach 100 degrees");
    m = {};
    m.zoom = 30;
    run(c, m, 2);
    require(near(c.pose().angle, narrowest), "does not reach 15 degrees");
    for (const float right : {-1.0f, 1.0f})
        for (const float rise : {-1.0f, 1.0f}) {
            c = started();
            m = {};
            m.ahead = -1;
            m.right = right;
            m.rise = rise;
            m.fast = true;
            run(c, m, 20);
        }
    // Ground that rises under it lifts it; without ground it stays over the car's wheels.
    c = started();
    m = {};
    m.ahead = 1;
    m.fast = true;
    const Ground hill = [](Vector at) { return std::max(0.5f, (at.x - 95) * 0.5f); };
    for (int i = 0; i < 120; ++i) {
        c.advance(m, picture, car, hill);
        require(c.pose().position.z >= hill(c.pose().position) + clearance - 0.01f, "flies into a hill");
    }
    c = started();
    m = {};
    m.rise = -1;
    for (int i = 0; i < 180; ++i) c.advance(m, picture, car, [](Vector) { return NAN; });
    require(near(c.pose().position.z, car.z - 1 + clearance, 0.01f), "falls without ground");
    // Bad numbers do nothing.
    c = started();
    m = {};
    m.ahead = m.yaw = m.zoom = NAN;
    c.advance(m, picture, car, flat);
    c.advance({}, NAN, car, flat);
    require(std::isfinite(c.pose().position.x) && std::isfinite(c.pose().angle), "a bad number reached the camera");
}

void orbits() {
    Camera c = started();
    const Pose before = c.pose();
    c.choose(Mode::Orbit, car);
    const Pose turned = c.pose();
    require(near(length(turned.position - before.position), 0) && near(length(turned.forward - before.forward), 0), "choosing the orbit jumps");
    run(c, {}, 2);
    const float distance = length(c.pose().position - car);
    require(near(length(car - c.pose().position - c.pose().forward * distance), 0, 0.01f), "does not look at the car");
    // A quarter of a circle around the car at the same distance.
    Motion m;
    m.yaw = 90 * degree;
    c.advance(m, picture, car, flat);
    run(c, {}, 2);
    require(near(length(c.pose().position - car), distance, 0.01f) && near(std::fabs(c.pose().position.y - car.y), 8, 0.2f), "90 degrees is no quarter circle");
    m = {};
    m.pitch = 3;                    // under the road
    run(c, m, 1);
    m = {};
    m.ahead = 1;
    run(c, m, 5);
    require(near(length(c.pose().position - car), nearest_orbit, 0.05f), "comes closer than it may");
    m.ahead = -1;
    run(c, m, 10);
    require(length(c.pose().position - car) <= farthest_orbit + 0.05f, "goes farther than it may");
    const Pose last = c.pose();
    c.choose(Mode::Free, car);
    require(near(length(c.pose().position - last.position), 0) && near(length(c.pose().forward - last.forward), 0), "leaving the orbit jumps");
    c.change_car(car, car + Vector{10, 0, 0});
    require(near(c.pose().position.x, last.position.x + 10), "does not go along to the next car");
}

void settles_smoothly() {
    Camera c = started();
    Motion m;
    m.yaw = 1;
    c.advance(m, picture, car, flat);
    float before = 0, step = 1;
    for (int i = 0; i < 90; ++i) {
        const Pose p = c.pose();
        const float yaw = std::atan2(p.forward.y, p.forward.x);
        require(yaw >= before - 1e-5f && yaw <= 1.0f, "overshoots");
        if (i > 1) require(yaw - before <= step + 1e-5f, "does not slow down");
        step = i > 0 ? yaw - before : 1;
        before = yaw;
        c.advance({}, picture, car, flat);
    }
    require(near(before, 44.3f / 45, 0.01f), "does not arrive");
    // The same way at another picture rate.
    Camera slow = started(), fast = started();
    slow.advance(m, 1 / 30.0f, car, flat);
    fast.advance(m, 1 / 120.0f, car, flat);
    for (int i = 0; i < 5; ++i) slow.advance({}, 1 / 30.0f, car, flat);
    for (int i = 0; i < 23; ++i) fast.advance({}, 1 / 120.0f, car, flat);
    require(near(length(slow.pose().forward - fast.pose().forward), 0, 0.005f), "depends on the picture rate");
}

void knows_ground() {
    Surface s;
    require(std::isnan(s.height({0, 0, 0})), "ground out of nothing");
    s.add({0, 0, 0}, {10, 0, 0}, {0, 10, 10});      // slope
    s.add({0, 0, 20}, {10, 0, 20}, {0, 10, 20});    // a bridge over it
    s.add({0, 0, 5}, {0, 10, 5}, {10, 0, 5});       // a ceiling
    require(s.size() == 2, "a ceiling is ground");
    require(near(s.height({1, 5, 6}), 5) && near(s.height({1, 5, 25}), 20) && near(s.height({1, 5, -9}), 5), "another height");
    require(std::isnan(s.height({9, 9, 0})), "ground beside the triangle");
}

void asks_and_answers() {
    export_picture();
    require(!take_export(), "exports without photo mode");
    begin(true);
    require(active() && view().active && view().held_before && view().panel && !view().hud, "does not begin");
    Motion m;
    m.ahead = 1;
    m.yaw = 1;
    move(m);
    turn(0.5f, 0);
    Asked a = take();
    require(a.motion.ahead == 1 && a.motion.yaw == 1.5f, "motions do not add up");
    a = take();
    require(a.motion.ahead == 1 && a.motion.yaw == 0, "a turn is taken twice");
    change_control(1);
    require(view().look.value[0] == 0.25f, "the exposure stays");
    for (int i = 0; i < 99; ++i) change_control(-1);
    require(view().look.value[0] == -2, "the exposure leaves its range");
    select_control(-1);
    require(view().control == int(Control::Blur), "the controls do not go round");
    export_picture();
    require(take_export() && !take_export(), "one wish is not one export");
    exported("x.png");
    require(exports() == 1 && view().note == "Saved x.png", "an export is not told");
    finish();
    require(!active() && take().motion.ahead == 0, "does not end");
}

void adds_looks() {
    wdc::postfx::Constants c{};
    require(!wdc::postfx::add({}, c), "a neutral look needs an effect");
    require(wdc::postfx::add({1, 1, 0, 0, {}}, c) && near(c.exposure, 2), "one stop is not twice the light");
}

void writes_pictures() {
    constexpr uint32_t width = 5, height = 3, row = 32;
    std::vector<uint8_t> pixels(row * height, 0xEE);
    for (uint32_t y = 0; y < height; ++y)
        for (uint32_t x = 0; x < width; ++x) {
            uint8_t* p = &pixels[y * row + x * 4];
            p[0] = uint8_t(x), p[1] = uint8_t(y), p[2] = 200, p[3] = 0;
        }
    const auto png = wdc::picture_export::encode_png(pixels.data(), width, height, row);
    const uint8_t signature[] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    require(png.size() > 60 && std::memcmp(png.data(), signature, 8) == 0 && png[19] == width && png[23] == height, "no PNG");
    size_t at = 8;
    while (std::memcmp(&png[at + 4], "IDAT", 4) != 0) at += 12 + (size_t(png[at + 2]) << 8 | png[at + 3]);
    std::vector<uint8_t> rows(height * (1 + width * 3));
    mz_ulong size = mz_ulong(rows.size());
    require(mz_uncompress(rows.data(), &size, &png[at + 8], mz_ulong(size_t(png[at + 2]) << 8 | png[at + 3])) == MZ_OK && size == rows.size(), "cannot be unpacked");
    for (uint32_t y = 0; y < height; ++y) require(rows[y * (1 + width * 3)] == 0 && rows[y * (1 + width * 3) + 1] == 200 && rows[y * (1 + width * 3) + 1 + 4] == y && rows[y * (1 + width * 3) + 1 + 5] == 1, "other pixels");
    const auto folder = std::filesystem::temp_directory_path() / ("wdc-photo-" + std::to_string(reinterpret_cast<uintptr_t>(&png)));
    const std::string a = wdc::picture_export::save(folder, png), b = wdc::picture_export::save(folder, png);
    require(!a.empty() && !b.empty() && a != b, "a second picture replaces the first");
    std::ifstream file(folder / a, std::ios::binary);
    require(std::vector<uint8_t>{std::istreambuf_iterator<char>(file), {}} == png, "the file is another");
    file.close();
    std::filesystem::remove_all(folder);
}
}

int main() {
    try {
        begins_unmoved();
        moves_freely();
        keeps_bounds();
        orbits();
        settles_smoothly();
        knows_ground();
        asks_and_answers();
        adds_looks();
        writes_pictures();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
    std::puts("photo mode: ok");
}
