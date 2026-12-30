#include "game_career_object.h"
#include "guest_globals.h"

extern "C" {
void career_team_id(uint8_t*, recomp_context*); // team: its id
void career_driver_start(uint8_t*, recomp_context*); // driver, name: starts a career under a name
void career_track_course_name(uint8_t*, recomp_context*); // track: its course's name
void career_track_course(uint8_t*, recomp_context*); // track: its course
void career_gt1_events_offered(uint8_t*, recomp_context*); // career: any GT1 event available
void career_own_team(uint8_t*, recomp_context*); // career: own team
void career_track_by_id(uint8_t*, recomp_context*); // career, id: track
}

// What the menus and the race read from the career object and choose in it.
// Layout: src/game_career_object.h.
namespace {
using namespace wdc::career;
using wdc::guest::Frame;

gpr news(uint8_t* rdram, gpr career, int index_field) {
    const gpr entry = ADD32(object(career), Object::news + uint32_t(MEM_W(index_field, career)) * NewsItem::bytes);
    wdc_require_guest_range(entry, NewsItem::bytes, 4);
    return entry;
}
gpr entrant(gpr career, int32_t index) {
    wdc_require_guest_index(index, grid_size);
    return ADD32(object(career), Object::entrants + index * Entrant::bytes);
}
// The entrant at a place, from 0, of the standings or the grid.
gpr entrant_at(uint8_t* rdram, gpr career, int list, int32_t place) {
    wdc_require_guest_index(place, grid_size);
    return entrant(career, MEM_W(list + place * 4, object(career)));
}
bool gt1_open(uint8_t* rdram) { return globals::career_series(rdram) == Gt1; }
gpr event_in_series(uint8_t* rdram, gpr career, int32_t index) {
    return event(career, (gt1_open(rdram) ? uint32_t(series_events) : 0) + uint32_t(index));
}
void forget_finished_race(uint8_t* rdram, gpr career) { MEM_B(Object::race_finished, object(career)) = 0; }
}

// career_leave_arcade_race(career): leaves an arcade race, which then has no replay to save.
extern "C" void career_leave_arcade_race(uint8_t* rdram, recomp_context* ctx) {
    forget_finished_race(rdram, ctx->r4);
}

// career_leave_versus_race(career): leaves a versus race, which then has no replay to save.
extern "C" void career_leave_versus_race(uint8_t* rdram, recomp_context* ctx) {
    forget_finished_race(rdram, ctx->r4);
}

// career_leave_team_3(career): the driver leaves team 3, which lends no more cars.
extern "C" void career_leave_team_3(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(Object::team3_stage, object(ctx->r4)) = Left;
}

// career_team_10_stopped_lending(career): whether team 10 lends no more cars, because the
// driver has joined team 4.
extern "C" void career_team_10_stopped_lending(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(Object::team10_closed, object(ctx->r4));
}

// career_history_with_team_3(career): the driver's history with team 3: 0 never joined,
// 1 joined, 2 left.
extern "C" void career_history_with_team_3(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(Object::team3_stage, object(ctx->r4));
}

// career_gt1_just_opened(career): whether GT1 has just opened.
extern "C" void career_gt1_just_opened(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(Object::gt1_news, object(ctx->r4));
}

// career_set_gt1_just_opened(career, news): sets whether GT1 has just opened.
extern "C" void career_set_gt1_just_opened(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(Object::gt1_news, object(ctx->r4)) = ctx->r5;
}

// career_interceptor_race_was_set_up(career): whether a race against the Interceptor alone has
// been set up. Only two of its eight results are real.
extern "C" void career_interceptor_race_was_set_up(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(Object::challenge, object(ctx->r4));
}

// career_start_under_name(career, name): starts a career under a name.
extern "C" void career_start_under_name(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(career_driver_start, ctx->r4, ctx->r5);
}

// career_driver(career): its driver, the first thing in the object.
extern "C" void career_driver(uint8_t*, recomp_context* ctx) {
    ctx->r2 = int32_t(ctx->r4);
}

// career_set_record_holder_name(career, name): sets who gets the next records, cut to 12 characters.
extern "C" void career_set_record_holder_name(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4), name = ctx->r5;
    wdc_require_guest_range(name, 1);
    int length = 0;
    for (uint8_t letter = AT_BU(name); letter != 0 && length < longest_name; letter = MEM_BU(length, name))
        MEM_B(Object::record_holder + length++, career) = letter;
    MEM_B(Object::record_holder + length, career) = 0;
}

// career_record_holder_name(career): the name for the next records.
extern "C" void career_record_holder_name(uint8_t*, recomp_context* ctx) {
    ctx->r2 = ADD32(ctx->r4, Object::record_holder);
}

// career_add_joining_news(career, team id): adds the news that the driver has signed for a team.
extern "C" void career_add_joining_news(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4, entry = news(rdram, career, Object::news_count);
    MEM_W(NewsItem::team, entry) = ctx->r5;
    MEM_W(NewsItem::message, entry) = Signed;
    MEM_W(Object::news_count, career) = MEM_W(Object::news_count, career) + 1;
}

// career_news_count(career): how many news items the teams have.
extern "C" void career_news_count(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(Object::news_count, object(ctx->r4));
}

// career_news_left(career): how many of the news items are still to be shown.
extern "C" void career_news_left(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    ctx->r2 = int32_t(uint32_t(MEM_W(Object::news_count, career)) - uint32_t(MEM_W(Object::news_read, career)));
}

// career_next_news_team(career): the team that the next news item is from.
extern "C" void career_next_news_team(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(NewsItem::team, news(rdram, ctx->r4, Object::news_read));
}

// career_next_news_text(career): what the next news item says, a Message.
extern "C" void career_next_news_text(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(NewsItem::message, news(rdram, ctx->r4, Object::news_read));
}

// career_skip_news_item(career): moves past a news item. After the last there are none.
extern "C" void career_skip_news_item(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    const int32_t next = MEM_W(Object::news_read, career) + 1;
    MEM_W(Object::news_read, career) = next;
    if (next < int32_t(MEM_W(Object::news_count, career))) return;
    MEM_W(Object::news_read, career) = 0;
    MEM_W(Object::news_count, career) = 0;
}

// career_own_car(career): the own car's record.
extern "C" void career_own_car(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(Object::own_car, object(ctx->r4));
}

// career_driver_is_employed(career): whether a team employs the driver.
extern "C" void career_driver_is_employed(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(Object::employed, object(ctx->r4));
}

// career_set_driver_employed(career, employed): sets whether a team employs the driver.
extern "C" void career_set_driver_employed(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(Object::employed, object(ctx->r4)) = ctx->r5;
}

// career_series_team_count(): how many teams the open series has: 8 in GT1, 7 in GT2.
extern "C" void career_series_team_count(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = gt1_open(rdram) ? TeamRecord::count - gt2_teams : gt2_teams;
}

// career_own_team_id(career): the own team's id.
extern "C" void career_own_team_id(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = frame.call(career_team_id, frame.call(career_own_team, ctx->r4));
}

// career_own_team(career): the own team's record.
extern "C" void career_own_team(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    ctx->r2 = team(career, MEM_W(Object::own_team, career));
}

// career_set_own_team(career, id): sets the own team.
extern "C" void career_set_own_team(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(Object::own_team, object(ctx->r4)) = ctx->r5;
}

// career_team_by_id(career, id): a team's record. 0 to 6 are GT2, 7 to 14 GT1.
extern "C" void career_team_by_id(uint8_t*, recomp_context* ctx) {
    ctx->r2 = team(ctx->r4, ctx->r5);
}

// career_clear_entrants(career): clears the cars and points of the eight entrants.
extern "C" void career_clear_entrants(uint8_t* rdram, recomp_context* ctx) {
    for (int i = 0; i < grid_size; ++i) {
        MEM_W(Entrant::model, entrant(ctx->r4, i)) = 0;
        MEM_W(Entrant::points, entrant(ctx->r4, i)) = 0;
    }
}

// career_current_event(career): the current event of the open series.
extern "C" void career_current_event(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    ctx->r2 = event_in_series(rdram, career, MEM_W(Object::current_event, career));
}

// career_set_current_event(career, index): sets the current event, 0 to 9.
extern "C" void career_set_current_event(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(Object::current_event, object(ctx->r4)) = ctx->r5;
}

// career_series_event(career, index): an event of the open series, 0 to 9.
extern "C" void career_series_event(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = event_in_series(rdram, ctx->r4, ctx->r5);
}

// career_standings_car(career, place): the car at a place, from 0, of the event's standings.
extern "C" void career_standings_car(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = car(ctx->r4, MEM_W(Entrant::model, entrant_at(rdram, ctx->r4, Object::standings, ctx->r5)));
}

// career_standings_place(career, model): the place of a car in the event's standings, or 0
// when it does not take part.
extern "C" void career_standings_place(uint8_t* rdram, recomp_context* ctx) {
    for (int place = 0; place < grid_size; ++place) {
        if (int32_t(ctx->r5) != int32_t(MEM_W(Entrant::model, entrant_at(rdram, ctx->r4, Object::standings, place)))) continue;
        ctx->r2 = place;
        return;
    }
    ctx->r2 = 0;
}

// career_standings_points_at(career, place): the points at a place, from 0, of the event's standings.
extern "C" void career_standings_points_at(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(Entrant::points, entrant_at(rdram, ctx->r4, Object::standings, ctx->r5));
}

// career_car_points(career, model): a car's points in the event, or 0 when it does not
// take part.
extern "C" void career_car_points(uint8_t* rdram, recomp_context* ctx) {
    for (int i = 0; i < grid_size; ++i) {
        const gpr rival = entrant(ctx->r4, i);
        if (int32_t(ctx->r5) != int32_t(MEM_W(Entrant::model, rival))) continue;
        ctx->r2 = MEM_W(Entrant::points, rival);
        return;
    }
    ctx->r2 = 0;
}

// career_grid_car(career, place): the car at a place, from 0, of the grid.
extern "C" void career_grid_car(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = car(ctx->r4, MEM_W(Entrant::model, entrant_at(rdram, ctx->r4, Object::grid, ctx->r5)));
}

// career_series_event_count(): how many events a series has, 10.
extern "C" void career_series_event_count(uint8_t*, recomp_context* ctx) {
    ctx->r2 = series_events;
}

// career_car_by_model(career, model): the record of a car. A model past the last gives the first.
extern "C" void career_car_by_model(uint8_t*, recomp_context* ctx) {
    const int32_t model = ctx->r5;
    ctx->r2 = car(ctx->r4, model < CarModel::count ? model : 0);
}

// career_track_by_id(career, id): the record of a track, 0 to 57.
extern "C" void career_track_by_id(uint8_t*, recomp_context* ctx) {
    ctx->r2 = track(ctx->r4, ctx->r5);
}

// career_course_name(career, course): the name of a course, or an empty text for none.
extern "C" void career_course_name(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4;
    const int32_t course = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    for (int id = 0; id < TrackInfo::count; ++id) {
        if (int32_t(frame.call(career_track_course, track(career, id))) != course) continue;
        ctx->r2 = frame.call(career_track_course_name, track(career, id));
        return;
    }
    ctx->r2 = globals::career_state_no_name;
}

// career_remember_series(career): remembers the series when the player leaves the career.
extern "C" void career_remember_series(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(Object::last_series, object(ctx->r4)) = globals::career_series(rdram);
}

// career_return_to_series(career): goes back to the series the player left the career in. It
// is GT2 while no event of GT1 is available.
extern "C" void career_return_to_series(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    const bool gt1 = MEM_W(Object::last_series, career) == Gt1 && frame.call(career_gt1_events_offered, career) != 0;
    globals::career_series(rdram) = gt1 ? Gt1 : Gt2;
}

// career_set_first_versus_car(career, model, paint): sets the first player's versus car.
extern "C" void career_set_first_versus_car(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    MEM_W(Object::versus_cars + VersusCar::model, career) = ctx->r5;
    MEM_W(Object::versus_cars + VersusCar::paint, career) = ctx->r6;
}

// career_first_versus_car(career, s32* paint): the model of the first player's versus car, and
// its paint through the pointer.
extern "C" void career_first_versus_car(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4), paint = ctx->r5;
    wdc_require_guest_range(paint, 4, 4);
    AT_W(paint) = MEM_W(Object::versus_cars + VersusCar::paint, career);
    ctx->r2 = MEM_W(Object::versus_cars + VersusCar::model, career);
}

// career_set_second_versus_car(career, model, paint): sets the second player's versus car. An uncalled
// copy of career_first_versus_car for that car follows at 800682E4.
extern "C" void career_set_second_versus_car(uint8_t* rdram, recomp_context* ctx) {
    constexpr int second_versus_car = Object::versus_cars + second_player * VersusCar::bytes;
    const gpr career = object(ctx->r4);
    MEM_W(second_versus_car + VersusCar::model, career) = ctx->r5;
    MEM_W(second_versus_car + VersusCar::paint, career) = ctx->r6;
}

// career_forget_versus_score(career): forgets the versus score.
extern "C" void career_forget_versus_score(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    MEM_W(Object::versus_wins, career) = 0;
    MEM_W(Object::versus_wins + second_player * 4, career) = 0;
}

// career_first_versus_wins(career): versus races the first player has won.
extern "C" void career_first_versus_wins(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(Object::versus_wins, object(ctx->r4));
}

// career_second_versus_wins(career): versus races the second player has won.
extern "C" void career_second_versus_wins(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(Object::versus_wins + second_player * 4, object(ctx->r4));
}

// career_has_ghost_to_save(career): whether the last time attack left a ghost to save.
extern "C" void career_has_ghost_to_save(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(Object::ghost_saved, object(ctx->r4));
}

// career_has_replay_to_save(career): whether an arcade or versus race left a replay to save.
extern "C" void career_has_replay_to_save(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(Object::race_finished, object(ctx->r4));
}

// career_replay_is_loaded(career): whether the race set up is a loaded replay.
extern "C" void career_replay_is_loaded(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(Object::replay_loaded, object(ctx->r4));
}

// career_end_loaded_replay(career): the loaded replay is over.
extern "C" void career_end_loaded_replay(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(Object::replay_loaded, object(ctx->r4)) = 0;
}

// career_select_quick_race_team(career, id): sets the team whose cars the quick race lists show.
extern "C" void career_select_quick_race_team(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(Object::quick_team, object(ctx->r4)) = ctx->r5;
}

// career_quick_race_team(career): the team whose cars the quick race lists show.
extern "C" void career_quick_race_team(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    ctx->r2 = team(career, MEM_W(Object::quick_team, career));
}

// career_selected_track(career): the selected track's record.
extern "C" void career_selected_track(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = frame.call(career_track_by_id, career, MEM_W(Object::quick_track, career));
}

// career_selected_track_id(career): the selected track's id.
extern "C" void career_selected_track_id(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(Object::quick_track, object(ctx->r4));
}

// career_quick_race_car(career): the record of the car selected for quick races.
extern "C" void career_quick_race_car(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    ctx->r2 = car(career, MEM_W(Object::quick_car, career));
}

// career_select_quick_race_car(career, model): selects a car for quick races.
extern "C" void career_select_quick_race_car(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(Object::quick_car, object(ctx->r4)) = ctx->r5;
}

// career_select_track(career, id): selects a track. A championship race does so too, and
// the records of the race go to it.
extern "C" void career_select_track(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(Object::quick_track, object(ctx->r4)) = ctx->r5;
}

// career_mirror_next_quick_race(career): mirrors the next quick race.
extern "C" void career_mirror_next_quick_race(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(Object::mirror_once, object(ctx->r4)) = 1;
}
