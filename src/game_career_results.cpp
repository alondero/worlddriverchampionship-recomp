#include "game_career_object.h"

extern "C" {
void func_80015108(uint8_t*, recomp_context*); // seed: where the pseudo-random numbers continue from
void func_80015118(uint8_t*, recomp_context*); // the next pseudo-random number, 27 bits
void func_800563BC(uint8_t*, recomp_context*); // car: its name
void func_800565F8(uint8_t*, recomp_context*); // car, open: opens it in the quick race and versus lists
void func_80056C8C(uint8_t*, recomp_context*); // team, raced: sets whether the driver has raced for it
void func_80056D24(uint8_t*, recomp_context*); // driver: its name
void func_80056D54(uint8_t*, recomp_context*); // driver, float32 seconds: adds to the time raced
void func_8005700C(uint8_t*, recomp_context*); // track, available: sets whether the menus offer it
void func_80057048(uint8_t*, recomp_context*); // track: its best lap, float32 seconds
void func_8005706C(uint8_t*, recomp_context*); // track, float32 seconds: sets its best lap
void func_800570C0(uint8_t*, recomp_context*); // track, name: sets who holds its best lap
void func_80057100(uint8_t*, recomp_context*); // track: its best race time, float32 seconds
void func_80057124(uint8_t*, recomp_context*); // track, float32 seconds: sets its best race time
void func_80057178(uint8_t*, recomp_context*); // track, name: sets who holds its best race time
void func_800571B8(uint8_t*, recomp_context*); // track: its top speed, float32 m/s
void func_800571DC(uint8_t*, recomp_context*); // track, s32 m/s: sets its top speed
void func_80057230(uint8_t*, recomp_context*); // track, name: sets who holds its top speed
void func_800574CC(uint8_t*, recomp_context*); // event: the track of the current round
void func_800574E4(uint8_t*, recomp_context*); // event: moves to the next round
void func_80057544(uint8_t*, recomp_context*); // event: the first rival's qualifying lap, float32 seconds
void func_800575C8(uint8_t*, recomp_context*); // event, place: points for the event's standings
void func_800665E8(uint8_t*, recomp_context*); // career, name: sets who gets the next records
void func_80066B70(uint8_t*, recomp_context*); // career: opens the teams with a car the quick race offers
void func_80066C30(uint8_t*, recomp_context*); // career: own team
void func_80066D54(uint8_t*, recomp_context*); // career: current event
void func_800673D0(uint8_t*, recomp_context*); // career, model: car
void func_800673FC(uint8_t*, recomp_context*); // career, id: track
void func_80067830(uint8_t*, recomp_context*); // career: stores the race's new records
void func_8006794C(uint8_t*, recomp_context*); // career: puts the qualifying lap among the rivals'
void func_800686C0(uint8_t*, recomp_context*); // career: keeps the last race as the ghost
void func_80069184(uint8_t*, recomp_context*); // career: selected track
void func_8006F63C(uint8_t*, recomp_context*); // format, ...: debug print
void wdc_get_count(uint8_t*, recomp_context*); // osGetCount
}

// What the career makes of a finished race: records, standings, the grid after
// qualifying, prizes. The race's results are filed by src/game_race_frame.cpp.
namespace {
using namespace wdc::career;
using wdc::guest::Frame;
using wdc::guest::load_float;
using wdc::guest::store_float;

int32_t race_mode(uint8_t* rdram) { return MEM_W(RaceSetup::mode, next_race); }
float player(uint8_t* rdram, int field) { return load_float(rdram, result(0), field); }
int32_t player_place(uint8_t* rdram) { return MEM_W(Result::place, result(0)); }
void keep_transmission(uint8_t* rdram, int index) {
    const int field = RaceSetup::transmissions + index * 4;
    MEM_W(field, saved_race) = MEM_W(field, next_race);
}
}

// USA func_800660CC(career): files a championship race: its records and time. The quick
// race lists offer its track from now on, and the event moves to the next round.
extern "C" void func_800660CC(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr raced_for = address(0x800A0FB8); // "incrementing play time by %5.2f\n"
    const gpr career = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_80067830, career);
    frame.call(func_80056C8C, frame.call(func_80066C30, career), 1);
    frame.call(func_80056D54, career, player(rdram, Result::seconds));
    const double seconds = player(rdram, Result::seconds);
    frame.call(func_8006F63C, raced_for, 0, wdc::guest::high_word(seconds), wdc::guest::low_word(seconds));
    frame.call(func_8005700C, frame.call(func_800574CC, frame.call(func_80066D54, career)), 1);
    frame.call(func_800574E4, frame.call(func_80066D54, career));
}

// USA func_80066190(career): files a qualifying session: the grid and the time raced.
extern "C" void func_80066190(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    keep_transmission(rdram, 0);
    frame.call(func_8006794C, career);
    frame.call(func_80056D54, career, player(rdram, Result::seconds));
}

// USA func_800661D4(career): files a time attack. It becomes the ghost when there was
// none or when it beat it. The ghost is then car 1.
extern "C" void func_800661D4(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr finished = address(0x800A0FDC), filed = address(0x800A0FF4); // "finished time attack\n"; an oath
    const gpr career = object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8006F63C, finished, career);
    if (MEM_BU(Object::ghost_watched, career) != 0) return;
    if (MEM_BU(Object::ghost_ready, career) == 0 ||
        player(rdram, Result::seconds) < load_float(rdram, result(1), Result::seconds)) {
        MEM_B(Object::ghost_saved, career) = 1;
        frame.call(func_800686C0, career);
    }
    frame.call(func_8006F63C, filed);
}

// USA func_80066254(career): files a versus race. The better player gets a win, up to
// 999, and the race can be saved as a replay.
extern "C" void func_80066254(uint8_t* rdram, recomp_context* ctx) {
    constexpr int32_t most_wins = 999;
    const gpr career = object(ctx->r4);
    keep_transmission(rdram, 0);
    keep_transmission(rdram, 1);
    MEM_B(Object::race_finished, career) = 1;
    const int winner = player_place(rdram) < int32_t(MEM_W(Result::place, result(1))) ? 0 : 1;
    MEM_W(Object::versus_wins + winner * 4, career) = MEM_W(Object::versus_wins + winner * 4, career) + 1;
    for (int i = 0; i < 2; ++i)
        if (int32_t(MEM_W(Object::versus_wins + i * 4, career)) > most_wins)
            MEM_W(Object::versus_wins + i * 4, career) = most_wins;
}

// USA func_800662EC(career): files an arcade race, which can then be saved as a replay.
// A win opens the prize of the car and lap count: a car or a track for the quick race
// lists.
extern "C" void func_800662EC(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr prize_is = address(0x800A100C); // "prize is %d\n"
    const gpr career = object(ctx->r4);
    const Frame frame(rdram, ctx, 0x20);
    keep_transmission(rdram, 0);
    MEM_B(Object::race_finished, career) = 1;
    if (player_place(rdram) != 0) return;
    int32_t prize = 0;
    if (const int32_t laps = MEM_W(RaceSetup::laps, next_race); laps >= 2 && laps <= 5) {
        const int32_t model = MEM_W(RaceSetup::models, next_race);
        wdc_require_guest_index(model, CarModel::count);
        prize = MEM_H(arcade_prize + (laps - 2) * arcade_column_bytes, item(arcade_rows, model, arcade_row_bytes));
    }
    frame.call(func_8006F63C, prize_is, prize);
    if (prize < 0) {
        frame.call(func_800565F8, frame.call(func_800673D0, career, -prize), 1);
        frame.call(func_80066B70, career);
    } else if (prize > 0) {
        frame.call(func_8005700C, frame.call(func_800673FC, career, prize), 1);
    }
}

// USA func_80066440(career): leaves a time attack: there is no ghost to save or to watch.
extern "C" void func_80066440(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr saved_car = address(0x800A101C); // "raceInitSave car is %s\n"
    const gpr career = object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    MEM_B(Object::ghost_saved, career) = 0;
    MEM_B(Object::ghost_watched, career) = 0;
    const gpr car = frame.call(func_800673D0, career, MEM_W(RaceSetup::models, saved_race));
    frame.call(func_8006F63C, saved_car, frame.call(func_800563BC, car));
}

// USA func_800674E0(career): adds a championship race's points to the event's standings
// and sorts them. When the player ties with the next entrant, the player goes behind.
extern "C" void func_800674E0(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    const Frame frame(rdram, ctx, 0x38);
    const auto at = [&](int place) { return int32_t(MEM_W(Object::standings + place * 4, career)); };
    const auto points = [&](int32_t entrant) {
        const gpr total = ADD32(career, Object::entrants + uint32_t(entrant) * Object::entrant_bytes + 4);
        wdc_require_guest_range(total, 4, 4);
        return total;
    };
    const auto points_at = [&](int place) { return int32_t(MEM_W(0, points(at(place)))); };
    const auto swap = [&](int a, int b) {
        const int32_t entrant = at(a);
        MEM_W(Object::standings + a * 4, career) = at(b);
        MEM_W(Object::standings + b * 4, career) = entrant;
    };

    for (int i = 0; i < grid_size; ++i) {
        const gpr finish = ADD32(result(at(i)), Result::place);
        wdc_require_guest_range(finish, 4, 4);
        const int32_t place = MEM_W(0, finish);
        const int32_t won = frame.call(func_800575C8, frame.call(func_80066D54, career), place);
        const gpr total = points(at(i));
        MEM_W(0, total) = MEM_W(0, total) + won;
    }
    for (int a = 0; a < grid_size - 1; ++a)
        for (int b = a + 1; b < grid_size; ++b)
            if (points_at(a) < points_at(b)) swap(a, b);
    int place = 0;
    while (place < grid_size && at(place) != 0) ++place;
    if (place < grid_size - 1 && points_at(place) == points_at(place + 1)) swap(place, place + 1);
}

// USA func_80067710(career, u8[3] out): marks the records that the player's race has
// beaten: race time, best lap, top speed. Returns whether there are any. Only a
// championship race, arcade, versus and time attack count.
extern "C" void func_80067710(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4, beaten = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    const int32_t mode = race_mode(rdram);
    ctx->r2 = 0;
    if (mode < Championship || mode > TimeAttack) return;
    gpr track = frame.call(func_80069184, career);
    if (race_mode(rdram) == Championship) track = frame.call(func_800574CC, frame.call(func_80066D54, career));
    wdc_require_guest_range(beaten, 3);
    bool any = false;
    const auto mark = [&](int record) {
        MEM_B(record, beaten) = 1;
        any = true;
    };
    const float race = frame.call_float(func_80057100, track);
    if (player(rdram, Result::seconds) < race) mark(0);
    const float lap = frame.call_float(func_80057048, track);
    if (player(rdram, Result::best_lap) < lap) mark(1);
    const float speed = frame.call_float(func_800571B8, track);
    if (speed < player(rdram, Result::top_speed)) mark(2);
    ctx->r2 = any;
}

// USA func_80067830(career): stores the records the player's race has beaten, under the
// name chosen for them. In a championship that is the driver's. The top speed loses
// its fraction of a metre per second.
extern "C" void func_80067830(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4, holder = ADD32(career, Object::record_holder);
    const Frame frame(rdram, ctx, 0x30);
    const gpr track = frame.call(func_80069184, career);
    if (race_mode(rdram) == Championship) frame.call(func_800665E8, career, frame.call(func_80056D24, career));
    const float race = frame.call_float(func_80057100, track);
    if (player(rdram, Result::seconds) < race) {
        frame.call(func_80057124, track, player(rdram, Result::seconds));
        frame.call(func_80057178, track, holder);
    }
    const float lap = frame.call_float(func_80057048, track);
    if (player(rdram, Result::best_lap) < lap) {
        frame.call(func_8005706C, track, player(rdram, Result::best_lap));
        frame.call(func_800570C0, track, holder);
    }
    const float speed = frame.call_float(func_800571B8, track);
    if (speed < player(rdram, Result::top_speed)) {
        frame.call(func_800571DC, track, TRUNC_W_S(player(rdram, Result::top_speed)));
        frame.call(func_80057230, track, holder);
    }
}

// USA func_8006794C(career): makes the grid from the player's qualifying time. Every event
// has a time for the first rival; the next three follow at 1.07 to 2.19 seconds each and
// the last four at 0.48 to 1.67. A tie goes to the player. The results then get these
// times and places. The gaps do not disturb the race's pseudo-random numbers.
extern "C" void func_8006794C(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr race_seed = address(0x8007E700);
    constexpr gpr compared = address(0x800A106C), listed = address(0x800A1078); // "%f < %f\n", "%d - %s %f\n"
    constexpr gpr finishing_cars = address(0x8007E510); // s32[8], the car at each place
    constexpr gpr near_gap = address(0x800A12C4), far_gap = address(0x800A12CC); // float32 0.16, 1.07; 0.17, 0.48
    constexpr float no_event = 10.0f;
    const gpr career = object(ctx->r4);
    const Frame frame(rdram, ctx, 0xB0);
    const float own = player(rdram, Result::seconds);
    float times[grid_size] = {no_event};
    if (race_mode(rdram) == Qualifying)
        times[0] = frame.call_float(func_80057544, frame.call(func_80066D54, career));

    const int32_t seed = MEM_W(0, race_seed);
    frame.call(func_80015108, frame.call(wdc_get_count));
    for (int i = 1; i < grid_size; ++i) {
        const gpr gap = i < 4 ? near_gap : far_gap;
        const float steps = float(int32_t(frame.call(func_80015118)) >> 24); // 0 to 7
        times[i] = times[i - 1] + load_float(rdram, gap) * steps + load_float(rdram, gap, 4);
    }
    frame.call(func_80015108, seed);

    int place = 0;
    for (; place < grid_size; ++place) {
        const double mine = own, rival = times[place];
        frame.call(func_8006F63C, compared, 0, wdc::guest::high_word(mine), wdc::guest::low_word(mine),
            wdc::guest::high_word(rival), wdc::guest::low_word(rival));
        if (own < times[place]) break;
    }
    if (place == grid_size) place = grid_size - 1;
    for (int i = grid_size - 1; i > place; --i) {
        MEM_W(Object::grid + i * 4, career) = MEM_W(Object::grid + (i - 1) * 4, career);
        times[i] = times[i - 1];
    }
    MEM_W(Object::grid + place * 4, career) = 0;
    times[place] = own;

    const auto entrant = [&](int position) { return int32_t(MEM_W(Object::grid + position * 4, career)); };
    const auto result_at = [&](int position) {
        const gpr filed = result(entrant(position));
        wdc_require_guest_range(filed, Result::bytes, 4);
        return filed;
    };
    for (int i = 0; i < grid_size; ++i) {
        store_float(rdram, result_at(i), Result::seconds, times[i]);
        MEM_W(i * 4, finishing_cars) = entrant(i);
        MEM_W(Result::place, result_at(i)) = i;
    }
    for (int i = 0; i < grid_size; ++i) {
        const gpr model = ADD32(next_race, RaceSetup::models + uint32_t(entrant(i)) * 4);
        wdc_require_guest_range(model, 4, 4);
        const gpr name = frame.call(func_800563BC, car(career, MEM_W(0, model)));
        const double seconds = load_float(rdram, result_at(i), Result::seconds);
        frame.call(func_8006F63C, listed, i + 1, name, 0, wdc::guest::high_word(seconds), wdc::guest::low_word(seconds));
    }
}

// USA func_80067D14(career, place): makes up a qualifying time that gives about this
// place, from 0. The ROM never calls it.
extern "C" void func_80067D14(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr your_time = address(0x800A1084); // "your time is %f\n"
    const gpr career = ctx->r4;
    const int32_t place = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    if (race_mode(rdram) == Qualifying) {
        const float first = frame.call_float(func_80057544, frame.call(func_80066D54, career));
        store_float(rdram, result(0), Result::seconds, first - 1.0f + float(place) * 1.5f);
    }
    const double seconds = player(rdram, Result::seconds);
    frame.call(func_8006F63C, your_time, 0, wdc::guest::high_word(seconds), wdc::guest::low_word(seconds));
}
