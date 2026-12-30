#include "game_career_object.h"

extern "C" {
void random_set_seed(uint8_t*, recomp_context*); // seed: where the pseudo-random numbers continue from
void random_next(uint8_t*, recomp_context*); // the next pseudo-random number, 27 bits
void career_car_name(uint8_t*, recomp_context*); // car: its name
void career_car_set_open_in_quick_race(uint8_t*, recomp_context*); // car, open: opens it in the quick race and versus lists
void career_team_set_raced(uint8_t*, recomp_context*); // team, raced: sets whether the driver has raced for it
void career_driver_name(uint8_t*, recomp_context*); // driver: its name
void career_driver_add_time_raced(uint8_t*, recomp_context*); // driver, float32 seconds: adds to the time raced
void career_track_set_available(uint8_t*, recomp_context*); // track, available: sets whether the menus offer it
void career_track_best_lap(uint8_t*, recomp_context*); // track: its best lap, float32 seconds
void career_track_set_best_lap(uint8_t*, recomp_context*); // track, float32 seconds: sets its best lap
void career_track_set_best_lap_holder(uint8_t*, recomp_context*); // track, name: sets who holds its best lap
void career_track_best_race(uint8_t*, recomp_context*); // track: its best race time, float32 seconds
void career_track_set_best_race(uint8_t*, recomp_context*); // track, float32 seconds: sets its best race time
void career_track_set_best_race_holder(uint8_t*, recomp_context*); // track, name: sets who holds its best race time
void career_track_top_speed(uint8_t*, recomp_context*); // track: its top speed, float32 m/s
void career_track_set_top_speed(uint8_t*, recomp_context*); // track, s32 m/s: sets its top speed
void career_track_set_top_speed_holder(uint8_t*, recomp_context*); // track, name: sets who holds its top speed
void career_event_current_track(uint8_t*, recomp_context*); // event: the track of the current round
void career_event_next_round(uint8_t*, recomp_context*); // event: moves to the next round
void career_event_qualifying_time(uint8_t*, recomp_context*); // event: the first rival's qualifying lap, float32 seconds
void career_event_standings_points(uint8_t*, recomp_context*); // event, place: points for the event's standings
void career_set_record_holder_name(uint8_t*, recomp_context*); // career, name: sets who gets the next records
void career_open_quick_race_teams(uint8_t*, recomp_context*); // career: opens the teams with a car the quick race offers
void career_own_team(uint8_t*, recomp_context*); // career: own team
void career_current_event(uint8_t*, recomp_context*); // career: current event
void career_car_by_model(uint8_t*, recomp_context*); // career, model: car
void career_track_by_id(uint8_t*, recomp_context*); // career, id: track
void career_store_beaten_records(uint8_t*, recomp_context*); // career: stores the race's new records
void career_make_grid_from_qualifying(uint8_t*, recomp_context*); // career: puts the qualifying lap among the rivals'
void career_keep_race_as_ghost(uint8_t*, recomp_context*); // career: keeps the last race as the ghost
void career_selected_track(uint8_t*, recomp_context*); // career: selected track
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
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

// career_file_championship_race(career): files a championship race: its records and time. The quick
// race lists offer its track from now on, and the event moves to the next round.
extern "C" void career_file_championship_race(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr raced_for = address(0x800A0FB8); // "incrementing play time by %5.2f\n"
    const gpr career = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(career_store_beaten_records, career);
    frame.call(career_team_set_raced, frame.call(career_own_team, career), 1);
    frame.call(career_driver_add_time_raced, career, player(rdram, Result::seconds));
    const double seconds = player(rdram, Result::seconds);
    frame.call(sdk_rmonPrintf_empty, raced_for, 0, wdc::guest::high_word(seconds), wdc::guest::low_word(seconds));
    frame.call(career_track_set_available, frame.call(career_event_current_track, frame.call(career_current_event, career)), 1);
    frame.call(career_event_next_round, frame.call(career_current_event, career));
}

// career_file_qualifying(career): files a qualifying session: the grid and the time raced.
extern "C" void career_file_qualifying(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    keep_transmission(rdram, 0);
    frame.call(career_make_grid_from_qualifying, career);
    frame.call(career_driver_add_time_raced, career, player(rdram, Result::seconds));
}

// career_file_time_attack(career): files a time attack. It becomes the ghost when there was
// none or when it beat it. The ghost is then car 1.
extern "C" void career_file_time_attack(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr finished = address(0x800A0FDC), filed = address(0x800A0FF4); // "finished time attack\n"; an oath
    const gpr career = object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(sdk_rmonPrintf_empty, finished, career);
    if (MEM_BU(Object::ghost_watched, career) != 0) return;
    if (MEM_BU(Object::ghost_ready, career) == 0 ||
        player(rdram, Result::seconds) < load_float(rdram, result(1), Result::seconds)) {
        MEM_B(Object::ghost_saved, career) = 1;
        frame.call(career_keep_race_as_ghost, career);
    }
    frame.call(sdk_rmonPrintf_empty, filed);
}

// career_file_versus_race(career): files a versus race. The better player gets a win, up to
// 999, and the race can be saved as a replay.
extern "C" void career_file_versus_race(uint8_t* rdram, recomp_context* ctx) {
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

// career_file_arcade_race(career): files an arcade race, which can then be saved as a replay.
// A win opens the prize of the car and lap count: a car or a track for the quick race
// lists.
extern "C" void career_file_arcade_race(uint8_t* rdram, recomp_context* ctx) {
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
    frame.call(sdk_rmonPrintf_empty, prize_is, prize);
    if (prize < 0) {
        frame.call(career_car_set_open_in_quick_race, frame.call(career_car_by_model, career, -prize), 1);
        frame.call(career_open_quick_race_teams, career);
    } else if (prize > 0) {
        frame.call(career_track_set_available, frame.call(career_track_by_id, career, prize), 1);
    }
}

// career_leave_time_attack(career): leaves a time attack: there is no ghost to save or to watch.
extern "C" void career_leave_time_attack(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr saved_car = address(0x800A101C); // "raceInitSave car is %s\n"
    const gpr career = object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    MEM_B(Object::ghost_saved, career) = 0;
    MEM_B(Object::ghost_watched, career) = 0;
    const gpr car = frame.call(career_car_by_model, career, MEM_W(RaceSetup::models, saved_race));
    frame.call(sdk_rmonPrintf_empty, saved_car, frame.call(career_car_name, car));
}

// career_add_points_and_sort(career): adds a championship race's points to the event's standings
// and sorts them. When the player ties with the next entrant, the player goes behind.
extern "C" void career_add_points_and_sort(uint8_t* rdram, recomp_context* ctx) {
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
        const int32_t won = frame.call(career_event_standings_points, frame.call(career_current_event, career), place);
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

// career_find_beaten_records(career, u8[3] out): marks the records that the player's race has
// beaten: race time, best lap, top speed. Returns whether there are any. Only a
// championship race, arcade, versus and time attack count.
extern "C" void career_find_beaten_records(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4, beaten = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    const int32_t mode = race_mode(rdram);
    ctx->r2 = 0;
    if (mode < Championship || mode > TimeAttack) return;
    gpr track = frame.call(career_selected_track, career);
    if (race_mode(rdram) == Championship) track = frame.call(career_event_current_track, frame.call(career_current_event, career));
    wdc_require_guest_range(beaten, 3);
    bool any = false;
    const auto mark = [&](int record) {
        MEM_B(record, beaten) = 1;
        any = true;
    };
    const float race = frame.call_float(career_track_best_race, track);
    if (player(rdram, Result::seconds) < race) mark(0);
    const float lap = frame.call_float(career_track_best_lap, track);
    if (player(rdram, Result::best_lap) < lap) mark(1);
    const float speed = frame.call_float(career_track_top_speed, track);
    if (speed < player(rdram, Result::top_speed)) mark(2);
    ctx->r2 = any;
}

// career_store_beaten_records(career): stores the records the player's race has beaten, under the
// name chosen for them. In a championship that is the driver's. The top speed loses
// its fraction of a metre per second.
extern "C" void career_store_beaten_records(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4, holder = ADD32(career, Object::record_holder);
    const Frame frame(rdram, ctx, 0x30);
    const gpr track = frame.call(career_selected_track, career);
    if (race_mode(rdram) == Championship) frame.call(career_set_record_holder_name, career, frame.call(career_driver_name, career));
    const float race = frame.call_float(career_track_best_race, track);
    if (player(rdram, Result::seconds) < race) {
        frame.call(career_track_set_best_race, track, player(rdram, Result::seconds));
        frame.call(career_track_set_best_race_holder, track, holder);
    }
    const float lap = frame.call_float(career_track_best_lap, track);
    if (player(rdram, Result::best_lap) < lap) {
        frame.call(career_track_set_best_lap, track, player(rdram, Result::best_lap));
        frame.call(career_track_set_best_lap_holder, track, holder);
    }
    const float speed = frame.call_float(career_track_top_speed, track);
    if (speed < player(rdram, Result::top_speed)) {
        frame.call(career_track_set_top_speed, track, TRUNC_W_S(player(rdram, Result::top_speed)));
        frame.call(career_track_set_top_speed_holder, track, holder);
    }
}

// career_make_grid_from_qualifying(career): makes the grid from the player's qualifying time. Every event
// has a time for the first rival; the next three follow at 1.07 to 2.19 seconds each and
// the last four at 0.48 to 1.67. A tie goes to the player. The results then get these
// times and places. The gaps do not disturb the race's pseudo-random numbers.
extern "C" void career_make_grid_from_qualifying(uint8_t* rdram, recomp_context* ctx) {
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
        times[0] = frame.call_float(career_event_qualifying_time, frame.call(career_current_event, career));

    const int32_t seed = MEM_W(0, race_seed);
    frame.call(random_set_seed, frame.call(wdc_get_count));
    for (int i = 1; i < grid_size; ++i) {
        const gpr gap = i < 4 ? near_gap : far_gap;
        const float steps = float(int32_t(frame.call(random_next)) >> 24); // 0 to 7
        times[i] = times[i - 1] + load_float(rdram, gap) * steps + load_float(rdram, gap, 4);
    }
    frame.call(random_set_seed, seed);

    int place = 0;
    for (; place < grid_size; ++place) {
        const double mine = own, rival = times[place];
        frame.call(sdk_rmonPrintf_empty, compared, 0, wdc::guest::high_word(mine), wdc::guest::low_word(mine),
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
        const gpr name = frame.call(career_car_name, car(career, MEM_W(0, model)));
        const double seconds = load_float(rdram, result_at(i), Result::seconds);
        frame.call(sdk_rmonPrintf_empty, listed, i + 1, name, 0, wdc::guest::high_word(seconds), wdc::guest::low_word(seconds));
    }
}

// career_make_up_qualifying_time(career, place): makes up a qualifying time that gives about this
// place, from 0. The ROM never calls it.
extern "C" void career_make_up_qualifying_time(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr your_time = address(0x800A1084); // "your time is %f\n"
    const gpr career = ctx->r4;
    const int32_t place = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    if (race_mode(rdram) == Qualifying) {
        const float first = frame.call_float(career_event_qualifying_time, frame.call(career_current_event, career));
        store_float(rdram, result(0), Result::seconds, first - 1.0f + float(place) * 1.5f);
    }
    const double seconds = player(rdram, Result::seconds);
    frame.call(sdk_rmonPrintf_empty, your_time, 0, wdc::guest::high_word(seconds), wdc::guest::low_word(seconds));
}
