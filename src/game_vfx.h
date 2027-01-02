#pragma once
#include "recomp.h"
#include <cstdint>

// Where the game tells the effects of src/vfx_particles.h what happened. Game
// thread, inside or after one race step. Nothing of it changes guest memory, so a
// race is the same with and without them. `events` is null in tests and tools that
// have no effects; src/main.cpp sets it once, before the game starts.
namespace wdc::vfx {
struct Events {
    virtual ~Events() = default;
    virtual void race_loads() = 0;
    // A car's state (src/car_dynamics.h, float32, world) hit a wall at `arm_x`,
    // `arm_y`: metres from its centre, turned left a quarter, (-y, x). `normal`:
    // float32[3] toward the car. `speed` in m/s, negative while they close in.
    virtual void wall_hit(const uint8_t* rdram, gpr car, gpr state, float arm_x, float arm_y, gpr normal, float speed) = 0;
    // Two cars' physics records touch at `lever`, float32[2] metres from the first
    // one's centre, world axes. `normal`: float32[2].
    virtual void cars_hit(const uint8_t* rdram, gpr car, gpr other, gpr lever, gpr normal, float speed) = 0;
    // A wheel (layout::Wheel) draws its mark from its old edges to its new ones.
    // Strengths 0 to 255; `surface` is the ground's number, 0 grass.
    virtual void marked(const uint8_t* rdram, gpr wheel, bool stretches, int32_t strength, int32_t old_strength, int surface) = 0;
    virtual void stepped(const uint8_t* rdram, float seconds) = 0; // after the whole step
};
inline Events* events = nullptr;
inline bool muted = false; // while steps are computed a second time

// What there was since the race loaded, for scenarios. Game thread.
struct Counts {
    uint32_t sparks = 0, wall_hits = 0, car_hits = 0, exhaust_pops = 0, spray = 0;
    uint32_t rain_drops = 0; // the most in one view
    uint32_t mod_cars = 0, mod_props = 0; // models of mods, the most in one view
    uint64_t mark_strips = 0, mark_pieces = 0;
    float hottest_brake = 0; // degrees Celsius
    float hit_x = 0, hit_y = 0, hit_z = 0; // where the newest hit was
};
inline Counts counts;

inline Events* listening() { return muted ? nullptr : events; }
Events& game_events();       // src/game_vfx.cpp
}
