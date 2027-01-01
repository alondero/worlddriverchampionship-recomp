#pragma once
#include "ghost_format.h"

// A time attack that never happened, in the shape the game records one.
inline wdc::ghosts::Recording test_ghost(int32_t total_ms, int place = 1, int car = 14, int laps = 2) {
    namespace ghosts = wdc::ghosts;
    ghosts::Recording r;
    r.player = "TESTER";
    r.created = 1700000000;
    r.total_ms = total_ms;
    r.best_lap_ms = total_ms / laps;
    r.lap_ms.assign(size_t(laps), total_ms / laps);
    const auto put = [](uint8_t* at, uint32_t value) { for (int i = 0; i < 4; ++i) at[i] = uint8_t(value >> (24 - 8 * i)); };
    const auto set = [&](size_t at, int value) { put(&r.setup[at], uint32_t(value)); }; // RaceSetup of src/game_career_object.h
    set(0x0, 1); set(0x4, 1); set(0x8, car); set(0x68, 1); set(0x70, place); set(0x74, 1); set(0x80, laps); set(0x84, ghosts::TimeAttack);
    r.stream.assign(200, 0x5A);
    put(r.stream.data(), 200);
    return r;
}
