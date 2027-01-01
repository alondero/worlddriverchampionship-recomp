#include "game_save_hooks.h"
#include "game_race_results.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_texts.h"
#include <initializer_list>
#include <algorithm>

extern "C" {
void results_fade_to_song(uint8_t*, recomp_context*); // song: fades to it
void scene_request_layout(uint8_t*, recomp_context*); // layout, players: next layout of the views
void career_car_name(uint8_t*, recomp_context*); // car record: name
void career_car_model(uint8_t*, recomp_context*); // car record: model
void career_car_team_id(uint8_t*, recomp_context*); // car record: team id
void career_team_name(uint8_t*, recomp_context*); // team: name
void career_driver_name(uint8_t*, recomp_context*); // driver record: name
void career_driver_points(uint8_t*, recomp_context*); // driver record: career points
void career_driver_rank_from_points(uint8_t*, recomp_context*); // driver record: rank from the career points, 1 is best
void career_driver_next_rank_points(uint8_t*, recomp_context*); // driver record: points of the next rank, 0 at the top
void career_event_name(uint8_t*, recomp_context*); // event: name
void career_event_current_round(uint8_t*, recomp_context*); // event: current round, from 0
void career_event_is_last_round(uint8_t*, recomp_context*); // event: whether the current round is the last
void career_event_career_points(uint8_t*, recomp_context*); // event, place from 0: career points of one race
void career_event_pole_points(uint8_t*, recomp_context*); // event: career points for the pole
void career_event_standings_points(uint8_t*, recomp_context*); // event, place: points for the event's standings
void career_event_cup_points(uint8_t*, recomp_context*); // event, 0 gold 1 silver 2 bronze: career points
void career_event_keep_better_cup(uint8_t*, recomp_context*); // event, cup: keeps it if it is the best one yet
void career_interceptor_race_was_set_up(uint8_t*, recomp_context*); // career: whether the last race was against the Interceptor
void career_driver(uint8_t*, recomp_context*); // career: driver record
void career_own_car(uint8_t*, recomp_context*); // career: own car
void career_team_by_id(uint8_t*, recomp_context*); // career, id: team
void career_current_event(uint8_t*, recomp_context*); // career: current event
void career_standings_car(uint8_t*, recomp_context*); // career, place in the standings from 0: car record
void career_standings_place(uint8_t*, recomp_context*); // career, model: its place in the standings from 0
void career_standings_points_at(uint8_t*, recomp_context*); // career, place in the standings from 0: points
void career_car_points(uint8_t*, recomp_context*); // career, model: its points in the event
void career_car_by_model(uint8_t*, recomp_context*); // career, model: car record
void career_find_beaten_records(uint8_t*, recomp_context*); // career, u8 flags[3]: sets those of new records, returns whether any
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
}

// The texts of each page of results. A list has eight rows: a number in text
// i, a time or points in time i, the driver in text 8 + i and the car in text
// 16 + i, in the player's row gold.
namespace {
using namespace wdc::race_texts;

constexpr int names = 8, car_names = 16, list_texts = 24; // of a list of eight
constexpr int title = 25, unit = 26, title_slot = 8, unit_slot = 9;

// A player's view, and how the race shows its panels there: `panels` for the
// player's choice, unless a replay or the results take over with their own.
using layout::Scene;
constexpr int player_view_bytes = 2 * Scene::bytes; // with the mirror's
constexpr int letterboxed = 1;                            // view layout

struct Rows : Texts {
    int32_t car_at(int32_t place) const {
        const int32_t car = MEM_W(place * 4, globals::race_finishing_cars);
        wdc_require_guest_index(car, cars);
        return car;
    }
    static gpr own_result() { return result(0); }
    int32_t own_place() const { return MEM_W(Result::place, own_result()); }
    gpr car_record(int32_t car) const {
        return frame.call(career_car_by_model, globals::career, int32_t(MEM_W(RaceSetup::models + car * 4, globals::next_race)));
    }
    gpr car_name(int32_t car) const { return frame.call(career_car_name, car_record(car)); }
    gpr driver() const { return frame.call(career_driver, globals::career); }
    gpr driver_name() const { return frame.call(career_driver_name, driver()); }
    gpr event() const { return frame.call(career_current_event, globals::career); }
    gpr team_name(int32_t id) const { return frame.call(career_team_name, frame.call(career_team_by_id, globals::career, id)); }

    void color_row(int32_t row, Color value) const {
        color(text(row), value);
        color(time(row), value);
        color(text(names + row), value);
        color(text(car_names + row), value);
    }
    void color_all(Color value) const {
        for (int32_t i = 0; i < get(globals::results_texts_used); ++i) color(text(i), value);
    }
    void color_times(Color value) const {
        for (int32_t i = 0; i < get(globals::results_times_used); ++i) color(time(i), value);
    }
    void set_title(uint32_t string) const {
        set(title, title_slot, string);
        color(text(title), gold);
    }
    void set_unit(uint32_t string) const {
        set(unit, unit_slot, string);
        color(text(unit), silver);
    }

    // The results cover the views: letterboxed, and without the race's panels.
    void clear_views() const {
        if (globals::option_resolution(rdram) != 'L') frame.call(scene_request_layout, letterboxed, get(globals::scene_count) / 2);
        for (int player = 0; player < 2; ++player) {
            const gpr view = address(globals::scenes.address + player * player_view_bytes);
            MEM_W(Scene::hud_level, view) = 0;
            MEM_W(Scene::override_level, view) = 0;
            MEM_W(Scene::hud_overridden, view) = 1;
        }
    }
    // The time in row `place`, as "minutes:seconds". It also prints the car.
    void set_result_time(int32_t place, int32_t car, gpr line, uint32_t message, uint32_t pattern) const {
        const float seconds = load_float(rdram, result(car), Result::seconds);
        const int32_t minutes = frame.call(float_truncate, seconds / 60.0f);
        const gpr name = car_name(car);
        const double shown = seconds, rest = seconds - float(int32_t(uint32_t(minutes) * 60));
        frame.call(sdk_rmonPrintf_empty, address(message), name, car, 0, wdc::guest::high_word(shown), wdc::guest::low_word(shown));
        set_time(place, format(line, pattern, minutes, 0, wdc::guest::high_word(rest), wdc::guest::low_word(rest)));
    }
};
}

// The laps in sight, in the five rows there are, and where the fastest is. Only with more
// laps than that and hooks::all_laps.
namespace {
constexpr int first_lap_text = 7, shown_laps = 5;
int first_shown_lap = 0;                     // not in guest memory: the ROM has no place for it
void show_laps(const Rows& texts) {
    uint8_t* const rdram = texts.rdram;
    const gpr own = Rows::own_result();
    globals::results_best_lap_row(rdram) = -1;
    for (int32_t row = 0; row < shown_laps; ++row) {
        const int32_t lap = first_shown_lap + row;
        const float seconds = load_float(rdram, own, lap * 4);
        texts.set(first_lap_text + row, first_lap_text + row, texts.format_time(texts.frame.local(0x34), rom_text::number_number_real.address, seconds, lap + 1));
        const bool best = seconds == load_float(rdram, own, Result::best_lap);
        texts.color(Texts::text(first_lap_text + row), best ? gold : silver);
        if (best) globals::results_best_lap_row(rdram) = row;
    }
}
}

void wdc::race_texts::scroll_lap_list(uint8_t* rdram, recomp_context* ctx) {
    const int32_t by = ctx->r4;
    const Frame frame(rdram, ctx, 0x48);
    const Rows texts{rdram, frame};
    const int32_t wanted = std::clamp<int32_t>(first_shown_lap + by, 0, std::max<int32_t>(texts.get(globals::next_race_laps) - shown_laps, 0));
    const bool moved = wanted != first_shown_lap;
    if (moved) {
        first_shown_lap = wanted;
        show_laps(texts);
    }
    ctx->r2 = moved;
}

// results_page_two_player_race(): the results of a race of two players: four rows, with
// the driver in texts 4 to 7 and the car in 8 to 11. When the two tie, the
// second player's time shows a hundredth of a second less.
extern "C" void results_page_two_player_race(uint8_t* rdram, recomp_context* ctx) {
    constexpr int rows = 4, second = 1;
    const Frame frame(rdram, ctx, 0x60);
    const Rows texts{rdram, frame};
    texts.clear_views();
    globals::results_times_used(rdram) = 8;
    globals::results_texts_used(rdram) = 3 * rows;
    texts.number_rows(rows, rom_text::text_1.address);
    const float time = load_float(rdram, result(second), Result::seconds);
    if (time == load_float(rdram, result(0), Result::seconds))
        store_float(rdram, result(second), Result::seconds, time - 0.01f);
    for (int32_t row = 0; row < rows; ++row) {
        const int32_t car = texts.car_at(row);
        // "%s, car slot = %d, time = %f\n", "%03d:%05.2f"
        texts.set_result_time(row, car, frame.local(0x44), rom_text::text_car_slot_number_time_real.address, rom_text::number_real_3.address);
        frame.call(career_car_team_id, texts.car_record(car));
        const auto finished = [&](int32_t player) { return int32_t(MEM_W(Result::place, result(player))) == row; };
        texts.set(rows + row, row, finished(0) ? rom_text::player_1.address : finished(second) ? rom_text::player_2.address : rom_text::computer.address); // "player 1", "player 2", "computer"
        texts.set_small(2 * rows + row, row, texts.car_name(car));
    }
    texts.color_all(silver);
    texts.color_times(silver);
    texts.set_title(rom_text::race_results.address); // "Race Results"
}

// results_page_player_times(): the player's own times: the race, its top and average
// speed, and the laps, with the fastest one gold. New records are noted for the
// drawer. From six laps on only five show and none is gold; they are the ones
// before the last, but numbered from 1. The port shows all of them, in a list
// that results_step_page and the buttons move.
extern "C" void results_page_player_times(uint8_t* rdram, recomp_context* ctx) {
    constexpr int first_lap = first_lap_text, new_record = 13;
    const Frame frame(rdram, ctx, 0x48);
    const Rows texts{rdram, frame};
    const gpr line = frame.local(0x34), own = Rows::own_result();
    globals::results_best_lap_row(rdram) = -1;
    for (int i = 0; i < 3; ++i) MEM_B(i, globals::record_flags) = 0;
    globals::record_name_wanted(rdram) = frame.call(career_find_beaten_records, globals::career, globals::record_flags);
    texts.clear_views();
    globals::results_texts_used(rdram) = 14;
    texts.set(0, 0, rom_text::total_time.address); // "Total Time"
    texts.set(1, 1, rom_text::lap_times.address); // "Lap Times"
    texts.set(2, 2, rom_text::top_speed_2.address); // "Top Speed"
    texts.set(3, 3, rom_text::average_speed.address); // "average speed"
    texts.set(4, 4, texts.format_time(line, rom_text::number_real_4.address, load_float(rdram, own, Result::seconds))); // "%03d:%05.2f"
    const auto speed = [&](int text, uint32_t miles, uint32_t kilometres, int field) { // "%5.2f mph", "%5.2f kph"
        texts.set(text, text, texts.format_speed(line, miles, kilometres, [&] { return load_float(rdram, own, field); }));
    };
    speed(5, rom_text::real_mph_2.address, rom_text::real_kph_2.address, Result::top_speed);
    speed(6, rom_text::real_mph_3.address, rom_text::real_kph_3.address, Result::average_speed);

    // The laps' seconds are at the start of the result.
    const auto set_lap = [&](int32_t row, uint32_t pattern, float seconds) { // "%d  %03d:%05.2f"
        texts.set(first_lap + row, first_lap + row, texts.format_time(line, pattern, seconds, row + 1));
    };
    const int32_t raced = texts.get(globals::next_race_laps);
    if (raced <= shown_laps) {
        frame.call(sdk_rmonPrintf_empty, rom_text::number_is_less_than_number, raced, shown_laps); // "%d is less than %d\n"
        for (int32_t lap = 0; lap < texts.get(globals::next_race_laps); ++lap) {
            const gpr seconds = ADD32(own, lap * 4);
            wdc_require_guest_range(seconds, 4, 4);
            set_lap(lap, rom_text::number_number_real.address, load_float(rdram, seconds));
            if (load_float(rdram, own, Result::best_lap) == load_float(rdram, seconds)) globals::results_best_lap_row(rdram) = lap;
        }
    } else {
        frame.call(sdk_rmonPrintf_empty, rom_text::number_is_greater_than_number, raced, shown_laps); // "%d is greater than %d\n"
        for (int32_t row = 0; row < shown_laps && !wdc::saves::hooks::all_laps; ++row) {
            const gpr seconds = ADD32(own, (texts.get(globals::next_race_laps) - shown_laps - 1 + row) * 4);
            wdc_require_guest_range(seconds, 4, 4);
            set_lap(row, rom_text::number_number_real_2.address, load_float(rdram, seconds));
        }
    }
    texts.set_small(new_record, 0, rom_text::new_record); // "New Record!"
    texts.color_all(silver);
    if (raced > shown_laps && wdc::saves::hooks::all_laps) {
        first_shown_lap = 0;
        show_laps(texts);
        return;
    }
    if (texts.get(globals::results_best_lap_row) >= 0) texts.color(Texts::text(first_lap + texts.get(globals::results_best_lap_row)), gold);
}

// results_page_race_results(): the times of a race of eight. After a race against the
// Interceptor, which has no other cars, it first files places 3 to 8 for them,
// with times from 3:02 on.
extern "C" void results_page_race_results(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x60);
    const Rows texts{rdram, frame};
    if (frame.call(career_interceptor_race_was_set_up, globals::career) != 0) {
        for (int32_t car = 2; car < cars; ++car) {
            store_float(rdram, result(car), Result::seconds, float(car) + 180.0f);
            MEM_W(Result::place, result(car)) = car;
            MEM_W(car * 4, globals::race_finishing_cars) = car;
        }
    }
    globals::results_times_used(rdram) = cars;
    globals::results_texts_used(rdram) = list_texts;
    texts.number_rows(cars, rom_text::text_1_2.address);
    for (int32_t place = 0; place < cars; ++place) {
        const int32_t car = texts.car_at(place);
        // "%s, car slot = %d, time = %f\n", "%03d:%05.2f"
        texts.set_result_time(place, car, frame.local(0x48), rom_text::text_car_slot_number_time_real_2.address, rom_text::number_real_5.address);
        const int32_t team = frame.call(career_car_team_id, texts.car_record(car));
        const bool own = texts.own_place() == place && texts.mode_is(wdc::career::RaceMode::Championship);
        texts.set(names + place, place, own ? texts.driver_name() : texts.team_name(team));
        texts.set_small(car_names + place, place, texts.car_name(car));
    }
    texts.color_all(silver);
    texts.color_times(silver);
    for (int column : {0, names, car_names}) texts.color(Texts::text(column + texts.own_place()), gold);
    texts.color(Texts::time(texts.own_place()), gold);
    texts.set_title(rom_text::race_results_2.address); // "Race Results"
}

// results_page_race_points(): the points of a championship race: each driver's in the
// event so far, and what this place adds.
extern "C" void results_page_race_points(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x78);
    const Rows texts{rdram, frame};
    globals::results_texts_used(rdram) = list_texts;
    texts.number_rows(cars, rom_text::text_1_3.address);
    for (int32_t place = 0; place < cars; ++place) {
        const int32_t car = texts.car_at(place);
        const int32_t before = frame.call(career_car_points, globals::career,
            int32_t(MEM_W(RaceSetup::models + car * 4, globals::next_race)));
        const int32_t added = frame.call(career_event_standings_points, texts.event(), place);
        texts.set_time(place, texts.format(frame.local(0x44), rom_text::number_plus_number.address, before, added)); // "%02d + %02d"
        const int32_t team = frame.call(career_car_team_id, texts.car_record(car));
        texts.set(names + place, place, texts.own_place() == place ? texts.driver_name() : texts.team_name(team));
        texts.set_small(car_names + place, place, texts.car_name(car));
        texts.color_row(place, silver);
    }
    texts.color_row(texts.own_place(), gold);
    texts.set_title(rom_text::race_points.address); // "Race Points"
    texts.set_unit(rom_text::pts.address);  // "pts"
}

// results_page_event_standings(): the event's standings, once they have this race's
// points.
extern "C" void results_page_event_standings(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x70);
    const Rows texts{rdram, frame};
    globals::results_texts_used(rdram) = cars; // too few, but the rows are coloured here
    texts.number_rows(cars, rom_text::text_1_4.address);
    for (int32_t place = 0; place < cars; ++place) {
        const auto of_car = [&](recomp_func_t* field) {
            return frame.call(field, frame.call(career_standings_car, globals::career, place));
        };
        const int32_t points = frame.call(career_standings_points_at, globals::career, place);
        texts.set_time(place, texts.format(frame.local(0x3C), rom_text::number_format_13.address, points)); // "%02d"
        texts.set_small(car_names + place, place, of_car(career_car_name));
        texts.set(names + place, place, texts.team_name(of_car(career_car_team_id)));
        const gpr model = of_car(career_car_model);
        const bool own = frame.call(career_car_model, frame.call(career_own_car, globals::career)) == model;
        if (own) texts.set(names + place, place, texts.driver_name());
        texts.color_row(place, own ? gold : silver);
    }
    texts.set_title(rom_text::event_standings.address); // "Event Standings"
    texts.set_unit(rom_text::pts_2.address);  // "pts"
}

// results_page_career_points(): the career points of a championship race: for the
// place, for the pole and, after the event's last race, for its cup, which
// this also files. src/game_race_results.cpp then counts them into the total,
// so the total here is still the one before.
extern "C" void results_page_career_points(uint8_t* rdram, recomp_context* ctx) {
    constexpr int cups = 3, cup_label = 12, cup_points = 13;
    constexpr uint32_t cup_names[cups] = {rom_text::gold_bonus.address, rom_text::silver_bonus.address, rom_text::bronze_bonus.address}; // "gold bonus", "silver bonus", "bronze bonus"
    const Frame frame(rdram, ctx, 0x78);
    const Rows texts{rdram, frame};
    const gpr line = frame.local(0x44), race = globals::next_race;
    const auto last_round = [&] { return frame.call(career_event_is_last_round, texts.event()) != 0; };
    const auto due = [&](int part) { return ADD32(globals::results_points_left, part * 4); };
    const auto number = [&](int text, uint32_t pattern, int32_t value) {
        texts.set(text, text, texts.format(line, pattern, value));
    };
    const int32_t standing = frame.call(career_standings_place, globals::career, int32_t(MEM_W(RaceSetup::models, race)));
    const bool wins_cup = standing >= 0 && standing < cups;
    if (last_round() && wins_cup) frame.call(career_event_keep_better_cup, texts.event(), standing);
    const gpr finished = texts.event();
    AT_W(due(0)) = frame.call(career_event_career_points, finished, texts.own_place());
    AT_W(due(1)) = 0;
    if (MEM_W(RaceSetup::slots, race) == 0) AT_W(due(1)) = frame.call(career_event_pole_points, texts.event());
    AT_W(due(2)) = 0;
    const int percent = wdc::saves::hooks::points_percent;
    int32_t room = percent == 100 ? 0 : 99'999'999 - int32_t(frame.call(career_driver_points, texts.driver()));
    // The player's choice, in the tens that the count moves, and never past the ROM's limit.
    const auto scale = [&](int part) {
        if (percent == 100) return;
        const int32_t points = std::clamp<int32_t>(int32_t(int64_t(AT_W(due(part))) * percent / 100), 0, std::max<int32_t>(room, 0)) / 10 * 10;
        AT_W(due(part)) = points;
        room -= points;
    };
    scale(0);
    scale(1);

    texts.set(0, 0, rom_text::career_points.address); // "Career points"
    const gpr event = frame.call(career_event_name, texts.event());
    const int32_t round = frame.call(career_event_current_round, texts.event());
    texts.set(1, 1, texts.format(line, rom_text::text_race_number.address, event, round + 1)); // "%s - race %d"
    texts.set(2, 2, gpr(AT_W(ADD32(globals::place_names, texts.own_place() * 4))));
    number(3, rom_text::number_format_14.address, AT_W(due(0))); // "%d", as below
    texts.set(4, 4, rom_text::pole_bonus.address); // "Pole bonus "
    number(5, rom_text::number_format_15.address, AT_W(due(1)));
    texts.set(6, 6, rom_text::your_total.address); // "your total: "
    number(7, rom_text::number_format_16.address, frame.call(career_driver_points, texts.driver()));
    texts.set(8, 8, rom_text::ranking.address); // "ranking:"
    number(9, rom_text::number_format_17.address, frame.call(career_driver_rank_from_points, texts.driver()));
    texts.set(10, 10, rom_text::next_up.address); // "Next up:"
    number(11, rom_text::number_format_18.address, frame.call(career_driver_next_rank_points, texts.driver()));
    texts.color(Texts::text(0), gold);
    for (int i = 1; i < cup_label; ++i) texts.color(Texts::text(i), silver);
    globals::results_counting(rdram) = 1;
    texts.set(cup_label, cup_label, rom_text::space_5.address);   // " "
    texts.set(cup_points, cup_points, rom_text::space_6.address); // " "
    if (last_round()) {
        if (wins_cup) texts.set(cup_label, cup_label, cup_names[standing]);
        if (standing < cups) {
            AT_W(due(2)) = frame.call(career_event_cup_points, texts.event(), standing);
            scale(2);
            number(cup_points, rom_text::number_format_19.address, AT_W(due(2)));
        }
    }
    globals::results_part_counted(rdram) = 0;
    globals::results_rank_before(rdram) = frame.call(career_driver_rank_from_points, texts.driver());
}

// results_page_new_rank(): the driver's new rank, with its own song. Any change
// shows these words.
extern "C" void results_page_new_rank(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    const Rows texts{rdram, frame};
    frame.call(results_fade_to_song, int32_t(RankSong));
    texts.set(0, 0, rom_text::congratulations.address); // "Congratulations!"
    texts.set(1, 1, rom_text::your_rank_has_increased.address); // "Your rank has increased."
    texts.set(2, 2, rom_text::you_are_now_ranked.address); // "you are now ranked:"
    const int32_t rank = frame.call(career_driver_rank_from_points, texts.driver());
    texts.set_time(0, texts.format(frame.local(0x2C), rom_text::number_format_20.address, rank)); // "%d"
    texts.color(Texts::text(0), gold);
    texts.color(Texts::text(1), silver);
    texts.color(Texts::text(2), silver);
    texts.color(Texts::time(0), gold);
}
