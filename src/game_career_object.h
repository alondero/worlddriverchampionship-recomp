#pragma once
#include "game_career_records.h"

// The career object at 80097D00 as a whole, and the two globals it works
// with: the setup of the next race and the results of the last one. Its
// records are in src/game_career_records.h. Runtime-owned, word-swapped RDRAM;
// game thread; no pointer outlives a call.
namespace wdc::career {
struct Object : Career { // the driver is at its start
    static constexpr int teams = 0x2C;           // 15 records, seven of GT2 first
    static constexpr int own_team = 0x284;       // s32 id
    static constexpr int events = 0x288;         // 20 records, ten of GT2 first
    static constexpr int current_event = 0xB48;  // s32, 0 to 9 in the open series
    static constexpr int cars = 0xB4C, tracks = 0xE08; // 35 and 58 records
    static constexpr int own_car = 0xFD8;        // car record
    static constexpr int employed = 0xFDD;       // u8, a team employs the driver
    static constexpr int lineup_start = 0xFE0;   // s32, the first rival's place in `pace_order`
    static constexpr int news_count = 0xFE4;     // s32
    static constexpr int news = 0xFE8, news_bytes = 8, news_room = 8; // s32 team id, s32 Message
    static constexpr int news_read = 0x1028;     // s32, the next one to show
    static constexpr int record_holder = 0x102C; // up to 12 characters and a zero
    static constexpr int gt1_news = 0x1039;      // u8, GT1 has just opened
    static constexpr int team10_closed = 0x103A; // u8
    static constexpr int team3_stage = 0x103B;   // u8, a TeamStage
    static constexpr int versus_cars = 0x103C;   // s32 model and paint, for each player
    static constexpr int versus_wins = 0x104C;   // s32[2], up to 999
    static constexpr int pace_rank = 0x1054;     // s32, a place in `pace_order`
    static constexpr int challenge = 0x1058;     // u8, the last race was against the Interceptor
    static constexpr int last_series = 0x105C;   // s32, a Series
    static constexpr int replay_loaded = 0x1064; // u8, the race setup is a loaded replay's
    static constexpr int race_finished = 0x1065; // u8, an arcade or versus race can be saved as a replay
    static constexpr int quick_track = 0x1068, quick_car = 0x106C, quick_team = 0x1070; // s32
    static constexpr int ghost_saved = 0x1074;   // u8, the last time attack left a new ghost
    static constexpr int ghost_ready = 0x1075;   // u8, there is a ghost to race
    static constexpr int ghost_watched = 0x1076; // u8, the ghost is shown as a replay
    static constexpr int entrants = 0x107C, entrant_bytes = 8; // s32 car, s32 points; the player is entrant 0
    static constexpr int standings = 0x10BC;     // s32[8], entrants from first to last
    static constexpr int grid = 0x10DC;          // s32[8], entrants from the pole back
    static constexpr int mirror_once = 0x10FC;   // u8, the next quick race is mirrored
    static constexpr int bytes = 0x1104;
};
enum Series : int32_t { Gt1 = 0, Gt2 = 1 };
enum TeamStage { NeverJoined = 0, Joined = 1, Left = 2 };
inline constexpr int gt2_teams = 7, all_events = 20, series_events = 10, grid_size = 8;
inline constexpr int longest_name = 12;
inline constexpr int challenger = 16, mystic = 33, interceptor = 34; // models
inline constexpr gpr open_series = address(0x80099AF0);   // s32, a Series

inline gpr object(gpr career) {
    wdc_require_guest_range(career, Object::bytes, 4);
    return career;
}
// Unchecked addresses inside the object, as the ROM computes them.
inline gpr team(gpr career, int32_t id) { return ADD32(career, Object::teams + uint32_t(id) * TeamRecord::bytes); }
inline gpr event(gpr career, int32_t id) { return ADD32(career, Object::events + uint32_t(id) * EventRecord::bytes); }
inline gpr car(gpr career, int32_t model) { return ADD32(career, Object::cars + uint32_t(model) * CarRecord::bytes); }
inline gpr track(gpr career, int32_t id) { return ADD32(career, Object::tracks + uint32_t(id) * TrackRecord::bytes); }

// The race to start next, or the one just finished. src/game_race_load.cpp reads it.
struct RaceSetup {
    static constexpr int humans = 0x0, cars = 0x4;
    static constexpr int models = 0x8, paints = 0x28, slots = 0x48; // s32[8]; a slot is a place on the grid
    static constexpr int transmissions = 0x68;   // s32[2]
    static constexpr int course = 0x70, layout = 0x74, mirrored = 0x78, reversed = 0x7C, laps = 0x80;
    static constexpr int mode = 0x84, replay = 0x88;
    static constexpr int qualifying = 0x8C, total = 0x90; // float32 seconds
    static constexpr int event = 0x94, round = 0x98;      // they choose the rivals' pace
    static constexpr int catch_up = 0x9C;
    static constexpr int bytes = 0xA0;
};
enum RaceMode : int32_t {
    Qualifying = 1, Championship = 2, Arcade = 3, Versus = 4, TimeAttack = 5, TestDrive = 9,
    Credits = 11, Gt2Ending = 15, Gt1Ending = 16,
};
inline constexpr gpr next_race = address(0x80092360);     // a RaceSetup
inline constexpr gpr saved_race = address(0x80099B54);    // the copy that replays, ghosts and retries use

// One for each car of the last race, the player's first.
struct Result {
    static constexpr int seconds = 0x78, best_lap = 0x7C; // float32
    static constexpr int place = 0x80;                    // s32, from 0
    static constexpr int top_speed = 0x88;                // float32 m/s
    static constexpr int bytes = 0x8C;
};
inline constexpr uint32_t results = 0x8007E0B0;
inline gpr result(int32_t car) { return item(results, car, Result::bytes); }

// The arcade race's row for each model: the lineup's first place, then for 2, 3, 4 and 5
// laps the rivals' pace (event * 6 + round) and the prize: a track, minus a model, or 0.
inline constexpr uint32_t arcade_rows = 0x800962BC;       // s16[35][9]
inline constexpr int arcade_row_bytes = 18, arcade_pace = 2, arcade_prize = 4, arcade_column_bytes = 4;
inline constexpr uint32_t pace_order = 0x80096230;        // s32[35], the models from slow to fast
}
