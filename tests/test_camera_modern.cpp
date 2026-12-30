#undef NDEBUG
#include "game_camera_modern.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_memory.h"
#include "recomp.h"
#include <cassert>
#include <iostream>
#include <limits>
#include <vector>

using namespace wdc::camera::modern;

using layout::Camera, layout::Car, layout::Scene, wdc::guest::load_float, wdc::guest::store_float;

namespace {
void limits() {
    Tuning t;
    assert(normalize(t) == t);
    t = {99, 999, 1, 999, -99, 9999, -5, 500, Mirror(9), MirrorSize(9), 99, true};
    assert(normalize(t) == (Tuning{25, 100, 60, 150, -10, 300, 0, 100, Mirror::Original, MirrorSize::Medium, 30, true}));
}

void lens() {
    Tuning t;
    t.fov_offset = 25;
    t.speed_fov = 100;
    const float authored = 25 * degree;
    float before = 0;
    for (float speed = 0; speed <= 150; speed += 0.25f) {
        const float angle = view_angle(t, authored, speed_share(speed));
        assert(angle >= before && angle < widest);
        before = angle;
    }
    assert(speed_share(0) == 0 && speed_share(150) == 1 && speed_share(std::numeric_limits<float>::quiet_NaN()) == 0);
    assert(view_angle({}, authored, 1) == authored); // stock: the ROM's lens at any speed
}

void shake_settles() {
    Body body;
    body.settle({40, 0, 0, 0, 1});
    body.advance({40, 0.5f, 30, 0.2f, -1}, 1.0f / 30);
    bool moved = false;
    for (int i = 0; i < 300; ++i) {
        body.advance({40, 0.5f, 0, 0, 1}, 1.0f / 30);
        const Feel& f = body.feel();
        moved |= f.shake_pitch != 0;
        for (const float value : {f.shake_pitch, f.shake_roll, f.shake_rise, f.lean}) assert(std::isfinite(value) && std::fabs(value) <= 1);
    }
    assert(moved && body.feel().shake_pitch == 0 && body.feel().shake_roll == 0 && body.feel().shake_rise == 0);
    // Nonsense from a record does not stay in the camera.
    const float bad = std::numeric_limits<float>::quiet_NaN();
    body.advance({bad, bad, bad, bad, 1}, 1.0f / 30);
    for (int i = 0; i < 10; ++i) body.advance({40, 0, 0, 0, 1}, 1.0f / 30);
    assert(std::isfinite(body.feel().speed_share) && std::isfinite(body.feel().lean) && std::isfinite(body.feel().shake_roll));
    const Feel half = blend({0, 0, 0, 0, 0, 1}, {1, -1, 0.5f, 0, 0, 0}, 0.5f);
    assert(half.speed_share == 0.5f && half.lean == -0.5f && half.shake_pitch == 0.25f && half.reach == 0.5f);
}

// One player behind a car that drives along x, with a mirror scene.
std::vector<uint8_t> memory(8 * 1024 * 1024);
uint8_t* const rdram = memory.data();
constexpr uint32_t scene = globals::scenes.address, mirror = scene + Scene::bytes, car = globals::cars.address;
void put(uint32_t address, int32_t value) { MEM_W(0, int32_t(address)) = value; }
void put(uint32_t address, float value) { store_float(rdram, gpr(int64_t(int32_t(address))), 0, value); }
float real(uint32_t address) { return load_float(rdram, gpr(int64_t(int32_t(address))), 0); }
int32_t whole(uint32_t address) { return MEM_W(0, int32_t(address)); }
void make_race(int view) {
    std::fill(memory.begin(), memory.end(), 0);
    put(globals::next_race_kind.address, 3);
    put(globals::cars_simulated.address, 1);
    put(globals::scene_count.address, 2);
    const uint32_t chase = scene + Scene::chase_camera, behind = mirror + Scene::chase_camera;
    put(scene + Scene::view_kind, view);
    put(scene + Scene::camera_mode, int32_t(layout::follows_car));
    put(scene + Scene::car, int32_t(car));
    put(scene + Scene::active_camera, int32_t(chase));
    put(scene + Scene::width, 320);
    put(mirror + Scene::secondary, 1);
    put(mirror + Scene::active_camera, int32_t(behind));
    put(mirror + Scene::left, 104);
    put(mirror + Scene::width, 112);
    put(mirror + Scene::height, 36);
    for (const uint32_t camera : {chase, behind}) {
        put(camera + Camera::forward, 1.0f);
        put(camera + Camera::left + 4, 1.0f);
        put(camera + Camera::up + 8, 1.0f);
        put(camera + Camera::set_angle, 25 * degree);
        put(camera + Camera::lens, 1.0f);
    }
    put(chase + Camera::position, -5.0f);
    put(chase + Camera::position + 8, 1.5f);
    put(car + Car::forward, 1.0f);
    put(car + Car::speed, 60.0f);
}

void pictures() {
    const uint32_t chase = scene + Scene::chase_camera;
    make_race(3);
    const auto stock = memory;
    configure({});
    views().begin(rdram, 1);
    assert(!views().changed() && memory == stock); // stock settings write nothing
    views().end(rdram);

    Tuning t;
    t.fov_offset = 10;
    t.speed_fov = 100;
    t.chase_distance = 80;
    t.chase_height = 40;
    t.sway = t.shake = 100;
    t.chase_stiffness = 200;
    t.mirror = Mirror::EveryView;
    t.mirror_size = MirrorSize::Large;
    t.mirror_detail = true;
    configure(t);
    for (int step = 0; step < 5; ++step) {
        put(globals::race_steps.address, step);
        const auto before = memory;
        views().sample(rdram, 1.0f / 30);
        assert(memory == before);               // it only looks
        views().begin(rdram, 0.4f);
        assert(views().changed() && memory != before);
        assert(real(chase + Camera::half_angle) > 25 * degree);
        assert(real(chase + Camera::position) > -5 && real(chase + Camera::position + 8) > 1.5f * 0.8f);
        assert(whole(mirror + Scene::shown) == 1 && whole(mirror + Scene::width) > 112);
        assert(whole(mirror + Scene::left) + whole(mirror + Scene::width) / 2 == 160);
        views().end(rdram);
        assert(memory == before);               // and leaves the race's own cameras
    }
    // The way to the car stays in the range the settings allow, at every distance.
    for (int distance : {60, 100, 160}) {
        t.chase_distance = distance;
        configure(t);
        views().begin(rdram, 1);
        const float away = -real(chase + Camera::position);
        assert(away > 5 * 0.5f && away < 5 * 1.7f);
        views().end(rdram);
    }
    t.mirror = Mirror::Off;
    configure(t);
    put(mirror + Scene::shown, 1);
    views().begin(rdram, 1);
    assert(whole(mirror + Scene::shown) == 0);
    views().end(rdram);
    assert(whole(mirror + Scene::shown) == 1);

    // Demonstrations keep the ROM's cameras.
    put(globals::next_race_kind.address, 0x11);
    views().begin(rdram, 1);
    assert(!views().changed());
    views().end(rdram);
}
}

int main() {
    limits();
    lens();
    shake_settles();
    pictures();
    std::cout << "modern camera tests passed\n";
}
