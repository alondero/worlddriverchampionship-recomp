#pragma once
#include "game_career.h"
#include "guest_call.h"
#include "guest_memory.h"

// Every field of the career's records, and the ROM tables they index. The
// records live in the career object (80097D00); the tables are part of the
// loaded program, and the track records in them are written during play.
// Game thread; no pointer outlives a call.
namespace wdc::career {
using guest::address;

// A car of the career: 35 of them, from career+0xB4C, one for each model.
struct CarRecord : Car {
    static constexpr int bytes = 0x14;
    static constexpr int palette = 0x4;      // s32: one of three paints
    static constexpr int podiums = 0xC;      // s32: events finished in the first three; reset with its team
    static constexpr int events = 0x10;      // s32: events finished
};
// `companion` opens a car in the quick race and versus lists. A car the
// career makes available is always open there too.

// A car model: 0x80 bytes at 80081030. The texts are for the details page.
struct CarModel {
    static constexpr uint32_t table = 0x80081030;
    static constexpr int bytes = 0x80, count = 35;
    static constexpr int name = 0x0;
    static constexpr int specification = 0x3C;  // s32: 2, 1, 0 for the C, B and A car of a team
    static constexpr int unlock_rank = 0x40;    // s32: driver rank, 30 to 1
    static constexpr int top_speed = 0x44, acceleration = 0x48, handling = 0x4C, weight_bar = 0x50; // s32: 2 to 10
    static constexpr int engine = 0x54, torque = 0x58, power = 0x5C, gearbox = 0x60, wheelbase = 0x64,
        track = 0x68, weight = 0x6C, tires = 0x70, brakes = 0x74; // strings
    static constexpr int team = 0x78;           // s32
};

// 15 teams: seven of GT2 from career+0x2C, then eight of GT1. `car_class` is
// the number of cars the team lends.
struct TeamRecord : Team {
    static constexpr int count = 15;
    static constexpr int cars = 0x4;          // three car records; the last ones may be unset
    static constexpr int selected = 0x18;     // s32: the car a menu shows
    static constexpr int message = 0x1C;      // s32 Message: news for the driver
    static constexpr int raced = 0x20;        // u8: raced for since joining; the ROM never reads it
    static constexpr int events = 0x24;       // s32: events finished for the team since joining
};
// What a team owner says. The first three say which car is on offer.
enum Message : int32_t {
    Welcome = 0, NewCar = 1, BestCar = 2, PleaseStay = 3, Goodbye = 4, Won = 5, Lost = 6, Signed = 7, NoMessage = 8,
};
constexpr uint32_t team_names = 0x80095690, owner_names = 0x800956CC; // strings, one for each team

// The driver, at the start of the career object.
struct Driver {
    static constexpr int name = 0x0, name_length = 12; // text and its zero
    static constexpr int points = 0x10;       // s32, up to 100000000
    static constexpr int rank = 0x14;         // s32: rank when last stored
    static constexpr int cups = 0x18;         // s32[3]: gold, silver and bronze
    static constexpr int seconds = 0x24;      // s32: total time raced
    static constexpr int events = 0x28;       // s32: events finished
    static constexpr int bytes = 0x2C;
};
constexpr uint32_t rank_points = 0x80095744;  // s32[30]: points for ranks 30 to 1
constexpr int ranks = 30;

struct TrackRecord : Track {  // 58 of them, from career+0xE08
    static constexpr int bytes = 0x8;
    static constexpr int qualified = 0x4;     // u8: qualifying for its race is done
};
// A track: 0x50 bytes at 80096534. The best results and their holders are
// written in place, and a Controller Pak keeps them.
struct TrackInfo {
    static constexpr uint32_t table = 0x80096534;
    static constexpr int bytes = 0x50, count = 58;
    static constexpr int course = 0x0;        // s32
    static constexpr int open = 0x4;          // u8: offered in a new game
    static constexpr int laps = 0x8;          // s32
    static constexpr int reversed = 0xC;      // u8
    static constexpr int layout = 0x10;       // s32: 0 to 2 are A to C
    static constexpr int lap_seconds = 0x14, lap_holder = 0x18;     // float32; text of up to 12 characters
    static constexpr int race_seconds = 0x28, race_holder = 0x2C;
    static constexpr int top_speed = 0x3C, speed_holder = 0x40;     // m/s
};
constexpr uint32_t courses = 0x80090950, course_bytes = 0x44; // +0 the name

struct EventRecord : Event {  // ten of GT2 from career+0x288, then ten of GT1
    static constexpr int count = 20, longest = 6;
    static constexpr int tracks = 0x0;        // track records, one for each round
    static constexpr int round = 0x18;        // s32
    static constexpr int rounds = 0x54;       // s32
    static constexpr int prize = 0x68;        // s32: multiplies the points of a place
    static constexpr int best = 0x6C;         // s32: 0 to 2 for a cup won, 3 for none
};
// An event: 0x20 bytes at 80095C90.
struct EventInfo {
    static constexpr uint32_t table = 0x80095C90;
    static constexpr int bytes = 0x20;
    static constexpr int prize = 0x0, rounds = 0x4;
    static constexpr int tracks = 0x8;        // s32[6]
};
constexpr uint32_t event_names = 0x80095AC0;
constexpr uint32_t race_points = 0x80095B10;  // s32[8]: career points for a place, before `prize`
constexpr uint32_t event_points = 0x80095B30; // s32[8]: standings points for a place
constexpr uint32_t event_bonuses = 0x80095B50, bonus_bytes = 0x10; // s32: gold, silver, bronze, pole
constexpr uint32_t qualifying_seconds = 0x80095F10; // s32[20][6]: the first rival's lap
constexpr uint32_t needed_cups = 0x800960F0;  // s32[20][3]: gold, silver, bronze

// Item `index` of a table.
inline gpr item(uint32_t table, int32_t index, uint32_t stride = 4) {
    return address(table + uint32_t(index) * stride);
}
}
