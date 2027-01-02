#undef NDEBUG
#include "vfx_particles.h"
#include "vfx_rain.h"
#include <cassert>
#include <cmath>

using namespace wdc::vfx;
using wdc::render3d::length;

namespace {
constexpr float step = 1.0f / 30;
bool near(float a, float b, float within) { return std::fabs(a - b) <= within; }

// 10,000 steps with more new particles than the pool holds.
void pool() {
    Particles particles;
    Random random;
    for (int frame = 0; frame < 10000; ++frame) {
        spark(particles, random, {{0, 0, 1}, {1, 0, 0}, {0, 40, 0}, 20, 0});
        if (frame % 50 == 0)
            for (int i = 0; i < 300; ++i) particles.add({.position = {0, 0, 0}, .velocity = {1, 0, 0}, .life = 60, .kind = Kind::Spray});
        particles.step(step);
        assert(particles.all().size() <= Particles::capacity);
    }
    assert(particles.all().size() > 1000);
    particles.add({.position = {NAN, 0, 0}});
    for (const auto& p : particles.all()) assert(std::isfinite(p.position.x));
    for (int i = 0; i < 61 * 30; ++i) particles.step(step);
    assert(particles.all().empty());
}

void sparks_fly_and_expire() {
    Particles one;
    one.add({.position = {0, 0, 10}, .velocity = {3, -2, 4}, .life = 1, .floor = -100});
    float t = 0;
    for (int i = 0; i < 25; ++i) { one.step(0.01f); t += 0.01f; }
    const auto& p = one.all()[0];
    assert(near(p.position.x, 3 * t, 1e-3f) && near(p.position.y, -2 * t, 1e-3f));
    assert(near(p.position.z, 10 + 4 * t - 0.5f * 9.81f * t * t, 0.02f)); // as thrown things fall
    for (int i = 0; i < 80; ++i) one.step(0.01f);
    assert(one.all().empty());

    Particles low;
    low.add({.position = {0, 0, 0.1f}, .velocity = {0, 0, -5}, .life = 2, .floor = 0});
    low.step(0.05f);
    assert(low.all()[0].position.z == 0 && low.all()[0].velocity.z > 0); // off the road again

    Particles none;
    Random random;
    assert(spark(none, random, {{}, {1, 0, 0}, {}, 0.3f}) == 0);      // a touch at walking pace
    const int soft = spark(none, random, {{5, 6, 7}, {1, 0, 0}, {0, 10, 0}, 1});
    const int hard = spark(none, random, {{5, 6, 7}, {1, 0, 0}, {0, 10, 0}, 12});
    assert(soft > 0 && hard > soft && none.all().size() == size_t(soft + hard));
    for (const auto& s : none.all()) assert(length(s.position - wdc::render3d::Vec3{5, 6, 7}) < 0.4f);
}

// draw_flames moves a flame from its pipe, by its age.
void flames_stay_at_their_pipe() {
    Particles particles;
    Particle p;
    p.kind = Kind::Flame;
    p.position = {0, -1, 0};
    p.velocity = {-5, 20, 1};
    p.life = 1;
    particles.add(p);
    particles.step(0.1f);
    assert(particles.all().size() == 1 && particles.all()[0].position.x == 0 && particles.all()[0].position.y == -1 && particles.all()[0].age > 0);
}

// The disc's equation is m c T' = P - k (T - air): it settles at air + P / k.
void rotor() {
    Rotor heated;
    const float watts = 60000, speed = 30, k = 14 + 3.2f * speed;
    for (int i = 0; i < 60 * 300; ++i) heated.advance(watts, speed, 1.0f / 60);
    assert(near(heated.celsius(), 25 + watts / k, 1));
    for (float seconds : {1.0f / 240, 1.0f / 30, 0.5f}) { // the same for every length of a step
        Rotor r;
        for (float t = 0; t < 10 - seconds / 2; t += seconds) r.advance(watts, speed, seconds);
        assert(near(r.celsius(), 25 + watts / k + (30 - 25 - watts / k) * std::exp(-k / 552 * 10), 2));
    }
    const float hot = heated.celsius();
    assert(hot > 430 && heated.glow() > 0);
    heated.advance(0, speed, 5);
    assert(heated.celsius() < hot);
    for (int i = 0; i < 600; ++i) heated.advance(0, speed, 1);
    assert(near(heated.celsius(), 25, 0.1f) && heated.glow() == 0);
    for (int i = 0; i < 1000; ++i) heated.advance(1e9f, 0, 1);
    assert(heated.celsius() <= 1100 && heated.glow() == 1);
}

void exhaust() {
    Exhaust e;
    int pops = 0;
    const auto run = [&](float revolutions, int gear, float throttle, bool limited, int samples) {
        pops = 0;
        for (int i = 0; i < samples; ++i) pops += e.advance(revolutions, gear, throttle, limited, step) > 0;
        return pops;
    };
    assert(run(0.3f, 0, 1, false, 30) == 0);
    assert(run(0.5f, 2, 1, false, 30) == 0);          // up at low revolutions
    assert(run(0.9f, 2, 1, false, 30) == 0);
    assert(run(0.92f, 1, 0.9f, false, 30) == 1);      // down at high ones
    assert(run(0.3f, 0, 1, false, 30) == 0);          // down at low ones
    assert(run(1, 0, 1, true, 30) >= 5);              // again and again at the limiter
    assert(run(0.95f, 0, 0, false, 30) >= 2);         // off the accelerator: a few
    assert(run(0.95f, 0, 0, false, 30) == 0);
}

void marks() {
    using Edge = Marks::Edge;
    const auto at = [](float x) { return Edge{{x, 0.1f, 0}, {x, -0.1f, 0}, 1}; };
    Marks m;
    m.add(0, at(0), at(1), 2, false, false);
    m.add(0, at(1), at(2), 2, true, true); // longer, not more
    assert(m.pieces() == 1 && m.strips() == 1 && m.all()[0].pieces[0].from.left.x == 0 && m.all()[0].pieces[0].to.left.x == 2);
    m.add(0, at(2), at(3), 0, true, true); // on other ground it is another piece
    m.add(1, at(0), at(1), 2, false, false);
    assert(m.pieces() == 3 && m.strips() == 2);
    const int64_t here = m.count();
    for (int i = 0; i < 700; ++i) m.add(2, at(float(i)), at(float(i + 1)), 2, false, i != 0);
    assert(m.pieces() == 703);
    m.take_back(here); // a replay went back
    assert(m.pieces() == 3 && m.count() == here);

    // 2048 strips of 20 pieces: the first is still there.
    m.clear();
    for (int strip = 0; strip < 2048; ++strip)
        for (int i = 0; i < 20; ++i) m.add(strip % 32, at(float(strip)), at(float(strip) + 0.5f), 2, false, i != 0);
    assert(m.strips() == 2048 && m.pieces() == 2048 * 20 && m.all()[0].pieces[0].from.left.x == 0);
    // Without end: bounded, and the newest are there.
    constexpr size_t most = Marks::block_pieces * Marks::blocks;
    for (int i = 0; i < 200000; ++i) {
        m.add(i % 32, at(float(i)), at(float(i) + 1), 2, i % 3 != 0, true);
        assert(m.pieces() <= most);
    }
    assert(m.pieces() > most - 2 * Marks::block_pieces);
    assert(m.all()[m.newest_block()].pieces.size() == size_t((m.count() - 1) % int64_t(Marks::block_pieces)) + 1);
    m.take_back(0); // no further than there is something
    m.add(0, at(0), at(1), 2, true, true);
    m.clear();
    assert(m.pieces() == 0 && m.strips() == 0);
}

void rain_falls_outside() {
    using namespace wdc::render3d;
    Cover cover;
    cover.begin({-50, -50, 0}, {50, 50, 0});
    cover.add({-50, -50, 0}, {50, -50, 0}, {0, 50, 0});    // the road
    cover.add({0, -30, 8}, {40, -30, 8}, {40, 30, 8});     // a roof over a part of it
    assert(!cover.dry({-10, -20, 1}) && cover.dry({30, -10, 1}) && !cover.dry({30, -10, 9}) && !cover.dry({900, 0, 1}));
    View view;
    view.camera.position = {-10, 0, 1.5f};
    wdc::vfx::rain(view, cover, {});
    assert(view.sprites.empty()); // it is dry
    view.weather.rain = 1;
    wdc::vfx::rain(view, cover, {});
    assert(view.sprites.size() > 300);
    for (const Sprite& s : view.sprites) {
        assert(dot(s.position - view.camera.position, view.camera.forward) > 0 && !cover.dry(s.position));
        assert(length(s.position - view.camera.position) < 40 && s.stretch.z < 0);
    }
    // At speed the drops come from ahead.
    View fast = view;
    fast.sprites.clear();
    wdc::vfx::rain(fast, cover, {60, 0, 0});
    assert(fast.sprites[0].stretch.x < -0.5f && length(fast.sprites[0].stretch) < 1.5f);
    // A drop that is seen twice is where it was: the viewer moves, not the rain.
    View moved = view;
    moved.sprites.clear();
    moved.camera.position.x += 0.5f;
    wdc::vfx::rain(moved, cover, {});
    int same = 0;
    for (const Sprite& a : view.sprites)
        for (const Sprite& b : moved.sprites) same += length(a.position - b.position) < 0.01f;
    assert(same > int(view.sprites.size()) * 8 / 10);
}
}

int main() {
    pool();
    sparks_fly_and_expire();
    flames_stay_at_their_pipe();
    rotor();
    exhaust();
    marks();
    rain_falls_outside();
}
