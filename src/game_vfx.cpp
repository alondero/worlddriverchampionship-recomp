#include "game_vfx.h"
#include "car_dynamics.h"
#include "game_car.h"
#include "game_vfx_draw.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "race_rules.h"
#include "vfx_particles.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <deque>

namespace wdc::vfx {
namespace {
using layout::Car, layout::Wheel;
using namespace render3d;
constexpr int most_cars = 8, grass = 0;
constexpr float limiter = 1256.6371f; // radians/second, src/game_engine.cpp
constexpr float mark_lift = 0.018f;   // metres, over the road

// Reads without writing. Callers pass records of the verified game's own lists.
float real(const uint8_t* rdram, gpr at, int offset) { return std::bit_cast<float>(uint32_t(MEM_W(offset, at))); }
using Axis = layout::Vec3;
Vec3 vector(const uint8_t* rdram, gpr at, int offset = 0) { return {real(rdram, at, offset + Axis::x), real(rdram, at, offset + Axis::y), real(rdram, at, offset + Axis::z)}; }
Vec3 level(const uint8_t* rdram, gpr at) { return {real(rdram, at, Axis::x), real(rdram, at, Axis::y), 0}; }

struct CarState {
    Exhaust exhaust;
    std::array<Rotor, 4> rotors;
};

struct Effects final : Events {
    Particles particles;
    Random random;
    Marks marks;
    std::array<CarState, most_cars> cars;
    std::deque<std::pair<int32_t, int64_t>> steps; // race step, marks before it: for a replay that goes back
    int32_t last_step = -1;
    // A block's triangles, and the model that the GPU keeps of it once it is full.
    struct Shown { uint64_t revision = 0; ModelRef model; bool kept = false; };
    std::array<Shown, Marks::blocks> shown;
    uint64_t next_key = 0x7D1A'0000'0000'0001;

    void race_loads() override {
        particles.clear();
        marks.clear();
        steps.clear();
        cars = {};
        last_step = -1;
        counts = {};
    }
    void hit(const Hit& h) {
        counts.sparks += uint32_t(spark(particles, random, h));
        counts.hit_x = h.point.x;
        counts.hit_y = h.point.y;
        counts.hit_z = h.point.z;
    }
    static float road_under(const uint8_t* rdram, gpr car) {
        float lowest = 1e9f;
        for (int wheel = 0; wheel < dynamics::wheels; ++wheel) lowest = std::min(lowest, real(rdram, car, dynamics::contact_point + wheel * Axis::bytes + Axis::z));
        const float middle = real(rdram, car, dynamics::position + Axis::z);
        return std::fabs(lowest - middle) < 3 ? lowest : middle - 0.5f;
    }
    void wall_hit(const uint8_t* rdram, gpr car, gpr state, float arm_x, float arm_y, gpr normal, float speed) override {
        const Vec3 centre = vector(rdram, state, dynamics::position), moving = vector(rdram, state, dynamics::velocity);
        const Vec3 away = normalize(level(rdram, normal), {1, 0, 0});
        ++counts.wall_hits;
        hit({centre + Vec3{arm_y, -arm_x, 0}, away, moving - away * dot(moving, away), -speed, road_under(rdram, car)});
    }
    void cars_hit(const uint8_t* rdram, gpr car, gpr other, gpr lever, gpr normal, float speed) override {
        const Vec3 centre = vector(rdram, car, dynamics::position);
        const Vec3 both = (vector(rdram, car, dynamics::velocity) + vector(rdram, other, dynamics::velocity)) * 0.5f;
        ++counts.car_hits;
        hit({centre + level(rdram, lever), normalize(level(rdram, normal), {1, 0, 0}),
            speed < -1.2f ? both : Vec3{}, -speed, road_under(rdram, car)});
    }
    void marked(const uint8_t* rdram, gpr wheel, bool stretches, int32_t strength, int32_t old_strength, int surface) override {
        const uint32_t car = uint32_t(MEM_W(Wheel::car, wheel));
        const uint32_t number = (car - globals::cars.address) / Car::bytes;
        const int which = int32_t(uint32_t(wheel) - car - Car::wheels) / Wheel::bytes;
        if (number >= most_cars || which < 0 || which > 3) return;
        const Vec3 up = normalize(vector(rdram, int32_t(car), Car::ground_normal), {0, 0, 1}) * mark_lift;
        const auto edge = [&](int right, int left, int32_t s) {
            return Marks::Edge{vector(rdram, wheel, left) + up, vector(rdram, wheel, right) + up, std::clamp(float(s) / 255, 0.0f, 1.0f)};
        };
        // With a strip of its own in the game, this piece goes on from the last one.
        const bool joined = MEM_W(Wheel::mark_strip, wheel) != 0;
        marks.add(int(number) * 4 + which, edge(Wheel::old_edges, Wheel::old_edges + layout::Vec3::bytes, old_strength),
            edge(Wheel::right_edge, Wheel::left_edge, strength), uint8_t(surface), stretches, joined);
    }
    void stepped(const uint8_t* rdram, float seconds) override {
        const int32_t step = globals::race_steps(rdram);
        if (step <= last_step) { // a replay went back
            particles.clear();
            while (!steps.empty() && steps.back().first >= step) {
                marks.take_back(steps.back().second);
                steps.pop_back();
            }
        }
        last_step = step;
        if (!(seconds > 0) || seconds > 0.2f) seconds = 1.0f / 30;
        particles.step(seconds);
        const int count = std::clamp<int32_t>(globals::race_car_count(rdram), 0, most_cars);
        for (int i = 0; i < count; ++i) step_car(rdram, i, seconds);
        steps.emplace_back(step, marks.count());
        if (steps.size() > 200000) steps.pop_front();
        counts.mark_strips = marks.strips();
        counts.mark_pieces = marks.pieces();
    }
    void step_car(const uint8_t* rdram, int number, float seconds) {
        const gpr car = wdc::car::object(number), body = ADD32(car, Car::physics);
        if (MEM_W(Car::hidden, car) != 0) return;
        CarState& state = cars[size_t(number)];
        const float speed = std::fabs(real(rdram, car, Car::speed));
        float torque = 0;
        for (int wheel = 0; wheel < 4; ++wheel) {
            torque += real(rdram, body, dynamics::drive_torque + wheel * 4);
            // N m times radians/second is watts.
            const float watts = std::fabs(real(rdram, body, dynamics::brake_torque + wheel * 4) * real(rdram, body, dynamics::wheel_speed + wheel * 4));
            Rotor& rotor = state.rotors[size_t(wheel)];
            rotor.advance(std::isfinite(watts) ? watts : 0, speed, seconds);
            counts.hottest_brake = std::max(counts.hottest_brake, rotor.celsius());
        }
        // The engine's speed beside that at which this car leaves first gear.
        const float engine = std::fabs(real(rdram, car, Car::engine_revolutions));
        const float shifts = real(rdram, body, dynamics::shift_speed) * real(rdram, body, dynamics::gear_ratio) * real(rdram, body, dynamics::final_ratio);
        const float highest = shifts > 300 && shifts < limiter ? shifts : limiter;
        const float pop = state.exhaust.advance(std::min(engine / highest, 1.0f), MEM_W(Car::gear, car), torque > 1 ? 1.0f : 0.0f, engine > limiter * 0.995f, seconds);
        if (pop > 0 && globals::cars_held(rdram) == 0) {
            ++counts.exhaust_pops;
            for (int i = 0; i < 10; ++i) {
                Particle p;
                p.kind = Kind::Flame;
                p.car = int8_t(number);
                p.position = {random.between(-0.05f, 0.02f), i & 1 ? 1.0f : -1.0f, random.between(-0.02f, 0.03f)}; // from the pipe; y: which one
                p.velocity = {-random.between(1.5f, 6.5f) * pop, random.between(-0.3f, 0.3f), random.between(-0.1f, 0.5f)};
                p.life = random.between(0.05f, 0.13f);
                p.size = random.between(0.035f, 0.085f) * (0.6f + pop * 0.6f);
                p.strength = pop;
                particles.add(p);
            }
        }
        if (race_rules::race.rules.wet && speed > 6) spray(rdram, car, body, speed);
    }
    void spray(const uint8_t* rdram, gpr car, gpr body, float speed) {
        const Vec3 moving = vector(rdram, body, dynamics::velocity), ahead = vector(rdram, body, dynamics::forward);
        const float amount = std::clamp((speed - 6) / 40, 0.0f, 1.0f);
        for (int wheel = 0; wheel < 4; ++wheel) {
            if (MEM_BU(dynamics::grounded + wheel, body) == 0) continue;
            const Vec3 contact = vector(rdram, body, dynamics::contact_point + wheel * Axis::bytes);
            const int puffs = wheel < 2 ? 1 : 2;
            for (int i = 0; i < puffs; ++i) {
                if (random() > 0.35f + amount) continue;
                Particle p;
                p.kind = Kind::Spray;
                p.position = contact - ahead * random.between(0.15f, 0.5f) + Vec3{random.between(-0.1f, 0.1f), random.between(-0.1f, 0.1f), 0.12f};
                p.velocity = moving * random.between(0.45f, 0.75f) + Vec3{random.between(-0.9f, 0.9f), random.between(-0.9f, 0.9f), random.between(1.0f, 2.2f + amount * 2)};
                p.life = random.between(0.5f, 1.1f);
                p.size = random.between(0.18f, 0.34f);
                p.strength = (0.35f + 0.65f * amount) * (wheel < 2 ? 0.6f : 1);
                particles.add(p);
                ++counts.spray;
            }
        }
        static_cast<void>(car);
    }

    ModelRef model_of(const Marks::Block& block, bool kept) {
        auto model = std::make_shared<Model>();
        Material tar;
        tar.base = {0.012f, 0.012f, 0.013f, 1};
        tar.surface = Surface::Rubber;
        tar.roughness = 0.62f;
        tar.blend = Blend::Translucent;
        tar.two_sided = true;
        Material soil = tar;
        soil.base = {0.075f, 0.052f, 0.03f, 1};
        soil.roughness = 1;
        model->materials = {tar, soil};
        for (int soft = 0; soft < 2; ++soft) {
            Vec3 low{1e9f, 1e9f, 1e9f}, high{-1e9f, -1e9f, -1e9f};
            Range range;
            range.first = uint32_t(model->indices.size());
            range.material = uint32_t(soft);
            for (const auto& piece : block.pieces) {
                if ((piece.ground == grass) != (soft == 1)) continue;
                const uint32_t first = uint32_t(model->vertices.size());
                // Each edge fades out over a fifth of the width.
                for (const auto* edge : {&piece.from, &piece.to}) {
                    for (const auto [share, full] : {std::pair{-0.05f, 0.0f}, {0.15f, 1.0f}, {0.85f, 1.0f}, {1.05f, 0.0f}}) {
                        render3d::Vertex v{};
                        v.position = edge->right + (edge->left - edge->right) * share;
                        v.normal = {0, 0, 127, 0};
                        v.color = {255, 255, 255, uint8_t(std::lround(std::clamp(std::sqrt(edge->strength) * 0.8f * full, 0.0f, 1.0f) * 255))};
                        low = {std::min(low.x, v.position.x), std::min(low.y, v.position.y), std::min(low.z, v.position.z)};
                        high = {std::max(high.x, v.position.x), std::max(high.y, v.position.y), std::max(high.z, v.position.z)};
                        model->vertices.push_back(v);
                    }
                }
                for (uint32_t i = 0; i < 3; ++i)
                    for (uint32_t corner : {i, i + 4, i + 5, i, i + 5, i + 1}) model->indices.push_back(first + corner);
            }
            range.count = uint32_t(model->indices.size()) - range.first;
            range.middle = (low + high) * 0.5f;
            range.radius = length(high - low) * 0.5f;
            if (range.count) model->ranges.push_back(range);
        }
        if (model->indices.empty()) return nullptr;
        for (const auto& v : model->vertices) model->radius = std::max(model->radius, length(v.position));
        model->half = {model->radius, model->radius, model->radius};
        model->key = kept ? next_key++ : 0;
        return model;
    }
};
Effects effects;
}

Events& game_events() { return effects; }

float brake_glow(int car, int wheel) { return car < 0 || car >= most_cars || wheel < 0 || wheel > 3 ? 0 : effects.cars[size_t(car)].rotors[size_t(wheel)].glow(); }

void draw_marks(View& view) {
    const auto blocks = effects.marks.all();
    const size_t newest = effects.marks.newest_block();
    for (size_t i = 0; i < blocks.size(); ++i) {
        auto& shown = effects.shown[i];
        if (blocks[i].pieces.empty()) { shown = {}; continue; }
        // The newest two still change: a wheel's piece may begin in the one before.
        const bool kept = i != newest && i != (newest + blocks.size() - 1) % blocks.size();
        if (!shown.model || shown.revision != blocks[i].revision || shown.kept != kept) shown = {blocks[i].revision, effects.model_of(blocks[i], kept), kept};
        if (!shown.model) continue;
        Draw draw;
        draw.model = shown.model;
        draw.world = true;
        draw.casts_shadow = false;
        draw.opacity = view.weather.rain > 0 ? 0.5f : 1;
        view.draws.push_back(std::move(draw));
    }
}

void draw_particles(View& view) {
    for (const Particle& p : effects.particles.all()) {
        if (p.kind == Kind::Flame) continue;
        const float away = length(p.position - view.camera.position);
        if (!(away < 260)) continue;
        const float left = 1 - p.age / p.life;
        Sprite s;
        s.position = p.position;
        if (p.kind == Kind::Spark) {
            s.size = p.size + 0.0006f * away;
            const float speed = length(p.velocity);
            s.stretch = p.velocity * (std::min(speed * 0.014f, 0.45f) / std::max(speed, 1e-3f));
            s.softness = 0;
            const float hot = left * p.strength;
            s.color = {7 * hot + 1.2f * left, 4.2f * hot * hot + 0.35f * left, 1.6f * hot * hot * hot, 1};
            s.shine = 1;
            s.picture = 1;
        } else {
            s.size = p.size * (1 + 3.2f * (1 - left));
            s.softness = 1;
            s.color = {0.8f, 0.83f, 0.87f, 0.2f * p.strength * left * std::min(p.age * 20, 1.0f)};
        }
        view.sprites.push_back(s);
    }
}

void draw_flames(View& view, int car, const Pose& pose, Vec3 pipe) {
    float brightest = 0;
    for (const Particle& p : effects.particles.all()) {
        if (p.kind != Kind::Flame || p.car != car) continue;
        const float left = 1 - p.age / p.life;
        const Vec3 start{pipe.x, pipe.y * (p.position.y < 0 ? -1.0f : 1.0f), pipe.z};
        Sprite s;
        s.position = pose.point(start + Vec3{p.position.x - 0.05f, 0, p.position.z} + Vec3{p.velocity.x * p.age, p.velocity.y * p.age, p.velocity.z * p.age});
        s.size = p.size * (0.6f + 0.8f * (1 - left));
        s.stretch = pose.x * (-p.size * 2.2f);
        s.softness = 0;
        // Blue where it begins, yellow and then red where it ends.
        s.color = left > 0.75f ? Vec4{1.6f, 2.4f, 7, 1} : Vec4{9 * left, 3.8f * left * left, 0.7f * left * left, 1};
        s.shine = 1;
        s.picture = 1;
        view.sprites.push_back(s);
        brightest = std::max(brightest, left * p.strength);
    }
    if (brightest > 0.1f)
        view.lights.push_back({pose.point({pipe.x - 0.4f, 0, pipe.z + 0.1f}), 6, -pose.x, -0.3f, -0.9f, Vec3{1, 0.5f, 0.18f} * (brightest * 2.5f)});
}
}
