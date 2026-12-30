#include "game_race_results.h"
#include <initializer_list>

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
constexpr uint32_t views = 0x800ABE40;
constexpr int player_view_bytes = 0x2830; // with the mirror's
constexpr int panels = 0x2E8, panels_overridden = 0x2EC, override_panels = 0x2F0; // s32
constexpr gpr view_count = address(0x8007E574);           // s32, two for each player
constexpr gpr resolution_setting = address(0x80099981);   // u8, 'L' for the letterboxed high resolution
constexpr int letterboxed = 1;                            // view layout

struct Rows : Texts {
    int32_t car_at(int32_t place) const {
        const int32_t car = MEM_W(place * 4, finishing_cars);
        wdc_require_guest_index(car, cars);
        return car;
    }
    static gpr own_result() { return result(0); }
    int32_t own_place() const { return MEM_W(Result::place, own_result()); }
    gpr car_record(int32_t car) const {
        return frame.call(career_car_by_model, career_object, int32_t(MEM_W(RaceSetup::models + car * 4, wdc::career::next_race)));
    }
    gpr car_name(int32_t car) const { return frame.call(career_car_name, car_record(car)); }
    gpr driver() const { return frame.call(career_driver, career_object); }
    gpr driver_name() const { return frame.call(career_driver_name, driver()); }
    gpr event() const { return frame.call(career_current_event, career_object); }
    gpr team_name(int32_t id) const { return frame.call(career_team_name, frame.call(career_team_by_id, career_object, id)); }

    void color_row(int32_t row, Color value) const {
        color(text(row), value);
        color(time(row), value);
        color(text(names + row), value);
        color(text(car_names + row), value);
    }
    void color_all(Color value) const {
        for (int32_t i = 0; i < get(texts_used); ++i) color(text(i), value);
    }
    void color_times(Color value) const {
        for (int32_t i = 0; i < get(times_used); ++i) color(time(i), value);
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
        if (MEM_BU(0, resolution_setting) != 'L') frame.call(scene_request_layout, letterboxed, get(view_count) / 2);
        for (int player = 0; player < 2; ++player) {
            const gpr view = address(views + player * player_view_bytes);
            MEM_W(panels, view) = 0;
            MEM_W(override_panels, view) = 0;
            MEM_W(panels_overridden, view) = 1;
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

// results_page_two_player_race(): the results of a race of two players: four rows, with
// the driver in texts 4 to 7 and the car in 8 to 11. When the two tie, the
// second player's time shows a hundredth of a second less.
extern "C" void results_page_two_player_race(uint8_t* rdram, recomp_context* ctx) {
    constexpr int rows = 4, second = 1;
    const Frame frame(rdram, ctx, 0x60);
    const Rows texts{rdram, frame};
    texts.clear_views();
    MEM_W(0, times_used) = 8;
    MEM_W(0, texts_used) = 3 * rows;
    texts.number_rows(rows, 0x8009D978);
    const float time = load_float(rdram, result(second), Result::seconds);
    if (time == load_float(rdram, result(0), Result::seconds))
        store_float(rdram, result(second), Result::seconds, time - 0.01f);
    for (int32_t row = 0; row < rows; ++row) {
        const int32_t car = texts.car_at(row);
        // "%s, car slot = %d, time = %f\n", "%03d:%05.2f"
        texts.set_result_time(row, car, frame.local(0x44), 0x8009D988, 0x8009D9A8);
        frame.call(career_car_team_id, texts.car_record(car));
        const auto finished = [&](int32_t player) { return int32_t(MEM_W(Result::place, result(player))) == row; };
        texts.set(rows + row, row, finished(0) ? 0x8009D9B4u : finished(second) ? 0x8009D9C0u : 0x8009D9CCu); // "player 1", "player 2", "computer"
        texts.set_small(2 * rows + row, row, texts.car_name(car));
    }
    texts.color_all(silver);
    texts.color_times(silver);
    texts.set_title(0x8009D9D8); // "Race Results"
}

// results_page_player_times(): the player's own times: the race, its top and average
// speed, and the laps, with the fastest one gold. New records are noted for the
// drawer. From six laps on only five show and none is gold; they are the ones
// before the last, but numbered from 1.
extern "C" void results_page_player_times(uint8_t* rdram, recomp_context* ctx) {
    constexpr int first_lap = 7, shown_laps = 5, new_record = 13;
    const Frame frame(rdram, ctx, 0x48);
    const Rows texts{rdram, frame};
    const gpr line = frame.local(0x34), own = Rows::own_result();
    MEM_W(0, best_lap_row) = -1;
    for (int i = 0; i < 3; ++i) MEM_B(i, record_flags) = 0;
    MEM_B(0, any_record) = frame.call(career_find_beaten_records, career_object, record_flags);
    texts.clear_views();
    MEM_W(0, texts_used) = 14;
    texts.set(0, 0, 0x8009D9E8u); // "Total Time"
    texts.set(1, 1, 0x8009D9F4u); // "Lap Times"
    texts.set(2, 2, 0x8009DA00u); // "Top Speed"
    texts.set(3, 3, 0x8009DA0Cu); // "average speed"
    texts.set(4, 4, texts.format_time(line, 0x8009DA1C, load_float(rdram, own, Result::seconds))); // "%03d:%05.2f"
    const auto speed = [&](int text, uint32_t miles, uint32_t kilometres, int field) { // "%5.2f mph", "%5.2f kph"
        texts.set(text, text, texts.format_speed(line, miles, kilometres, [&] { return load_float(rdram, own, field); }));
    };
    speed(5, 0x8009DA28, 0x8009DA40, Result::top_speed);
    speed(6, 0x8009DA34, 0x8009DA4C, average_speed);

    // The laps' seconds are at the start of the result.
    const auto set_lap = [&](int32_t row, uint32_t pattern, float seconds) { // "%d  %03d:%05.2f"
        texts.set(first_lap + row, first_lap + row, texts.format_time(line, pattern, seconds, row + 1));
    };
    const int32_t raced = texts.get(laps);
    if (raced <= shown_laps) {
        frame.call(sdk_rmonPrintf_empty, address(0x8009DA58), raced, shown_laps); // "%d is less than %d\n"
        for (int32_t lap = 0; lap < texts.get(laps); ++lap) {
            const gpr seconds = ADD32(own, lap * 4);
            wdc_require_guest_range(seconds, 4, 4);
            set_lap(lap, 0x8009DA6C, load_float(rdram, seconds));
            if (load_float(rdram, own, Result::best_lap) == load_float(rdram, seconds)) MEM_W(0, best_lap_row) = lap;
        }
    } else {
        frame.call(sdk_rmonPrintf_empty, address(0x8009DA7C), raced, shown_laps); // "%d is greater than %d\n"
        for (int32_t row = 0; row < shown_laps; ++row) {
            const gpr seconds = ADD32(own, (texts.get(laps) - shown_laps - 1 + row) * 4);
            wdc_require_guest_range(seconds, 4, 4);
            set_lap(row, 0x8009DA94, load_float(rdram, seconds));
        }
    }
    texts.set_small(new_record, 0, address(0x8009DAA4)); // "New Record!"
    texts.color_all(silver);
    if (texts.get(best_lap_row) >= 0) texts.color(Texts::text(first_lap + texts.get(best_lap_row)), gold);
}

// results_page_race_results(): the times of a race of eight. After a race against the
// Interceptor, which has no other cars, it first files places 3 to 8 for them,
// with times from 3:02 on.
extern "C" void results_page_race_results(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x60);
    const Rows texts{rdram, frame};
    if (frame.call(career_interceptor_race_was_set_up, career_object) != 0) {
        for (int32_t car = 2; car < cars; ++car) {
            store_float(rdram, result(car), Result::seconds, float(car) + 180.0f);
            MEM_W(Result::place, result(car)) = car;
            MEM_W(car * 4, finishing_cars) = car;
        }
    }
    MEM_W(0, times_used) = cars;
    MEM_W(0, texts_used) = list_texts;
    texts.number_rows(cars, 0x8009DAB0);
    for (int32_t place = 0; place < cars; ++place) {
        const int32_t car = texts.car_at(place);
        // "%s, car slot = %d, time = %f\n", "%03d:%05.2f"
        texts.set_result_time(place, car, frame.local(0x48), 0x8009DAD0, 0x8009DAF0);
        const int32_t team = frame.call(career_car_team_id, texts.car_record(car));
        const bool own = texts.own_place() == place && texts.mode_is(wdc::career::RaceMode::Championship);
        texts.set(names + place, place, own ? texts.driver_name() : texts.team_name(team));
        texts.set_small(car_names + place, place, texts.car_name(car));
    }
    texts.color_all(silver);
    texts.color_times(silver);
    for (int column : {0, names, car_names}) texts.color(Texts::text(column + texts.own_place()), gold);
    texts.color(Texts::time(texts.own_place()), gold);
    texts.set_title(0x8009DAFC); // "Race Results"
}

// results_page_race_points(): the points of a championship race: each driver's in the
// event so far, and what this place adds.
extern "C" void results_page_race_points(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x78);
    const Rows texts{rdram, frame};
    MEM_W(0, texts_used) = list_texts;
    texts.number_rows(cars, 0x8009DB0C);
    for (int32_t place = 0; place < cars; ++place) {
        const int32_t car = texts.car_at(place);
        const int32_t before = frame.call(career_car_points, career_object,
            int32_t(MEM_W(RaceSetup::models + car * 4, wdc::career::next_race)));
        const int32_t added = frame.call(career_event_standings_points, texts.event(), place);
        texts.set_time(place, texts.format(frame.local(0x44), 0x8009DB2C, before, added)); // "%02d + %02d"
        const int32_t team = frame.call(career_car_team_id, texts.car_record(car));
        texts.set(names + place, place, texts.own_place() == place ? texts.driver_name() : texts.team_name(team));
        texts.set_small(car_names + place, place, texts.car_name(car));
        texts.color_row(place, silver);
    }
    texts.color_row(texts.own_place(), gold);
    texts.set_title(0x8009DB38); // "Race Points"
    texts.set_unit(0x8009DB44);  // "pts"
}

// results_page_event_standings(): the event's standings, once they have this race's
// points.
extern "C" void results_page_event_standings(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x70);
    const Rows texts{rdram, frame};
    MEM_W(0, texts_used) = cars; // too few, but the rows are coloured here
    texts.number_rows(cars, 0x8009DB48);
    for (int32_t place = 0; place < cars; ++place) {
        const auto of_car = [&](recomp_func_t* field) {
            return frame.call(field, frame.call(career_standings_car, career_object, place));
        };
        const int32_t points = frame.call(career_standings_points_at, career_object, place);
        texts.set_time(place, texts.format(frame.local(0x3C), 0x8009DB68, points)); // "%02d"
        texts.set_small(car_names + place, place, of_car(career_car_name));
        texts.set(names + place, place, texts.team_name(of_car(career_car_team_id)));
        const gpr model = of_car(career_car_model);
        const bool own = frame.call(career_car_model, frame.call(career_own_car, career_object)) == model;
        if (own) texts.set(names + place, place, texts.driver_name());
        texts.color_row(place, own ? gold : silver);
    }
    texts.set_title(0x8009DB70); // "Event Standings"
    texts.set_unit(0x8009DB80);  // "pts"
}

// results_page_career_points(): the career points of a championship race: for the
// place, for the pole and, after the event's last race, for its cup, which
// this also files. src/game_race_results.cpp then counts them into the total,
// so the total here is still the one before.
extern "C" void results_page_career_points(uint8_t* rdram, recomp_context* ctx) {
    constexpr int cups = 3, cup_label = 12, cup_points = 13;
    constexpr uint32_t cup_names[cups] = {0x8009DBF4, 0x8009DC00, 0x8009DC10}; // "gold bonus", "silver bonus", "bronze bonus"
    const Frame frame(rdram, ctx, 0x78);
    const Rows texts{rdram, frame};
    const gpr line = frame.local(0x44), race = wdc::career::next_race;
    const auto last_round = [&] { return frame.call(career_event_is_last_round, texts.event()) != 0; };
    const auto due = [&](int part) { return ADD32(points_due, part * 4); };
    const auto number = [&](int text, uint32_t pattern, int32_t value) {
        texts.set(text, text, texts.format(line, pattern, value));
    };
    const int32_t standing = frame.call(career_standings_place, career_object, int32_t(MEM_W(RaceSetup::models, race)));
    const bool wins_cup = standing >= 0 && standing < cups;
    if (last_round() && wins_cup) frame.call(career_event_keep_better_cup, texts.event(), standing);
    const gpr finished = texts.event();
    MEM_W(0, due(0)) = frame.call(career_event_career_points, finished, texts.own_place());
    MEM_W(0, due(1)) = 0;
    if (MEM_W(RaceSetup::slots, race) == 0) MEM_W(0, due(1)) = frame.call(career_event_pole_points, texts.event());
    MEM_W(0, due(2)) = 0;

    texts.set(0, 0, 0x8009DB84u); // "Career points"
    const gpr event = frame.call(career_event_name, texts.event());
    const int32_t round = frame.call(career_event_current_round, texts.event());
    texts.set(1, 1, texts.format(line, 0x8009DB94, event, round + 1)); // "%s - race %d"
    texts.set(2, 2, gpr(MEM_W(0, ADD32(place_names, texts.own_place() * 4))));
    number(3, 0x8009DBA4, MEM_W(0, due(0))); // "%d", as below
    texts.set(4, 4, 0x8009DBA8u); // "Pole bonus "
    number(5, 0x8009DBB4, MEM_W(0, due(1)));
    texts.set(6, 6, 0x8009DBB8u); // "your total: "
    number(7, 0x8009DBC8, frame.call(career_driver_points, texts.driver()));
    texts.set(8, 8, 0x8009DBCCu); // "ranking:"
    number(9, 0x8009DBD8, frame.call(career_driver_rank_from_points, texts.driver()));
    texts.set(10, 10, 0x8009DBDCu); // "Next up:"
    number(11, 0x8009DBE8, frame.call(career_driver_next_rank_points, texts.driver()));
    texts.color(Texts::text(0), gold);
    for (int i = 1; i < cup_label; ++i) texts.color(Texts::text(i), silver);
    MEM_B(0, counting) = 1;
    texts.set(cup_label, cup_label, 0x8009DBECu);   // " "
    texts.set(cup_points, cup_points, 0x8009DBF0u); // " "
    if (last_round()) {
        if (wins_cup) texts.set(cup_label, cup_label, cup_names[standing]);
        if (standing < cups) {
            MEM_W(0, due(2)) = frame.call(career_event_cup_points, texts.event(), standing);
            number(cup_points, 0x8009DC20, MEM_W(0, due(2)));
        }
    }
    MEM_W(0, part_counted) = 0;
    MEM_W(0, rank_before) = frame.call(career_driver_rank_from_points, texts.driver());
}

// results_page_new_rank(): the driver's new rank, with its own song. Any change
// shows these words.
extern "C" void results_page_new_rank(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    const Rows texts{rdram, frame};
    frame.call(results_fade_to_song, int32_t(RankSong));
    texts.set(0, 0, 0x8009DC24u); // "Congratulations!"
    texts.set(1, 1, 0x8009DC38u); // "Your rank has increased."
    texts.set(2, 2, 0x8009DC54u); // "you are now ranked:"
    const int32_t rank = frame.call(career_driver_rank_from_points, texts.driver());
    texts.set_time(0, texts.format(frame.local(0x2C), 0x8009DC68, rank)); // "%d"
    texts.color(Texts::text(0), gold);
    texts.color(Texts::text(1), silver);
    texts.color(Texts::text(2), silver);
    texts.color(Texts::time(0), gold);
}
