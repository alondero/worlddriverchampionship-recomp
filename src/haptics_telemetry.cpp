#include "haptics_telemetry.h"
#include "car_dynamics.h"
#include "game_car.h"
#include "game_driving.h"
#include "game_netplay.h"
#include "haptics_modern.h"
#include "race_rules.h"
#include "wheel_ffb.h"
#include <algorithm>
#include <cmath>

namespace wdc::haptics {
namespace {
using layout::Car;
using layout::PadRecord;
constexpr int players = 2, playing_back = 2; // of replay_activity
constexpr float limiter = 1256.6371f;        // radians/second, src/game_engine.cpp
constexpr uint32_t accelerate = 0x10000, brake = 0x40000; // of PadRecord::actions

struct Player { Synth synth; gpr car = 0; std::array<float, 2> front{}; } feel[players];

Feedback feedback_for(uint8_t* rdram, int number, gpr car, float seconds) {
    const dynamics::Reals record(rdram, car), body(rdram, ADD32(car, Car::physics));
    Player& player = feel[number];
    const bool continues = player.car == car;
    if (!continues) player = {{}, car};

    Physics now;
    now.speed = std::fabs(record[Car::speed]);
    now.engine = std::fabs(record[Car::engine_revolutions]) / limiter;
    const gpr pad = ADD32(globals::current_snapshot, number * PadRecord::bytes);
    const uint32_t actions = uint32_t(MEM_W(PadRecord::actions, pad));
    now.throttle = actions & accelerate ? 1.0f : 0.0f;
    now.brake = actions & brake ? 1.0f : 0.0f;
    // axle_slide adds up how much of their grip both tires use. Smoke begins at 1.3 of 2.
    for (int axle = 0; axle < 2; ++axle) now.slide[size_t(axle)] = std::clamp((body[dynamics::axle_slide + axle * 4] - 1.1f) / 0.9f, 0.0f, 1.0f);
    const float along = std::fabs(record[Car::car_velocity]);
    const float roughest = guest::load_float(rdram, guest::address(globals::surface_bumps.address)); // grass
    for (int wheel = 0; wheel < dynamics::wheels; ++wheel) {
        const auto at = size_t(wheel);
        now.compression[at] = body[dynamics::compression + wheel * 4];
        const float surface_speed = std::fabs(body[dynamics::wheel_speed + wheel * 4]) * body[dynamics::wheel_radius + wheel * 4];
        now.slip[at] = (surface_speed - along) / std::max(along, 3.0f);
        if (MEM_BU(dynamics::grounded + wheel, body.at(0)) == 0) continue;
        const uint32_t polygon = uint32_t(MEM_W(dynamics::probe_polygon + wheel * 4, body.at(0)));
        if (polygon < guest::ram || polygon >= guest::ram_end - dynamics::polygon_bytes) continue;
        const int surface = MEM_BU(dynamics::polygon_surface, int32_t(polygon));
        if (surface < 6 && roughest > 0) now.rough[at] = load_float(rdram, globals::surface_bumps, surface * 4) / roughest;
    }
    now.wall = body[dynamics::wall_impact];
    now.scrape = body[dynamics::scrape];
    now.gear = MEM_W(Car::gear, car);
    now.abs = uint32_t(car) == uint32_t(car::object(netrace::race.own)) && race_rules::abs_active.load(std::memory_order_relaxed);

    wheel::Steering steering;
    if (const uint32_t index = (uint32_t(car) - globals::cars.address) / Car::bytes; index < wheel::front_axles.size()) steering.tires = wheel::front_axles[index];
    steering.angle = body[dynamics::steer_angle];
    steering.speed = now.speed;
    // A bump under one front wheel pulls towards its side.
    if (continues) steering.jolt = ((now.compression[0] - player.front[0]) - (now.compression[1] - player.front[1])) * 12.0f;
    player.front = {now.compression[0], now.compression[1]};
    return {player.synth.advance(now, seconds), wheel::force_for(steering), true};
}
}

void sample(uint8_t* rdram, bool running, float seconds) {
    const int people = std::min<int>(globals::race_human_count(rdram), players);
    for (int i = 0; i < players; ++i) {
        const auto index = i < people ? uint32_t(MEM_W(i * 4, globals::player_cars)) : 8u;
        const bool drives = running && index < 8 && globals::cars_simulated(rdram) != 0 && globals::race_leaving(rdram) == 0 &&
            globals::replay_activity(rdram) != playing_back && MEM_W(Car::computer_drives, car::object(int(index))) == 0;
        if (drives) {
            publish(i, feedback_for(rdram, i, car::object(int(index)), seconds));
        } else {
            feel[i] = {};
            silence(i);
        }
    }
}
}
