#include "game_career_object.h"
#include "game_menu.h"
#include "game_pak_notes.h"
#include "guest_globals.h"
#include "guest_texts.h"

extern "C" {
void career_car_prepare(uint8_t*, recomp_context*); // car, model, open: prepares a car of a new career
void career_car_set_paint(uint8_t*, recomp_context*); // car, paint: sets its paint
void career_car_team_id(uint8_t*, recomp_context*); // car: the id of its team
void career_car_set_available(uint8_t*, recomp_context*); // car, available: sets whether the team lends it
void career_car_count_podium(uint8_t*, recomp_context*); // car: counts an event finished on the podium
void career_car_count_other_finish(uint8_t*, recomp_context*); // car: counts an event finished off the podium
void career_team_prepare(uint8_t*, recomp_context*); // team, id, car records, available: prepares a team
void career_team_close(uint8_t*, recomp_context*); // team: closes it and its cars, and forgets their results
void career_team_set_boss_car_count(uint8_t*, recomp_context*); // team, cars: sets how many cars Boss Racing lends
void career_team_select_car(uint8_t*, recomp_context*); // team, index: selects a car and returns its record
void career_team_events_finished(uint8_t*, recomp_context*); // team: events finished for it since joining
void career_team_set_events_finished(uint8_t*, recomp_context*); // team, events: sets the events finished for it
void career_driver_start(uint8_t*, recomp_context*); // driver, name: starts a career under a name
void career_driver_name(uint8_t*, recomp_context*); // driver: its name
void career_driver_events_finished(uint8_t*, recomp_context*); // driver: events finished
void career_driver_set_events_finished(uint8_t*, recomp_context*); // driver, events: sets the events finished
void career_driver_add_time_raced(uint8_t*, recomp_context*); // driver, float32 seconds: adds to the time raced
void career_driver_set_points(uint8_t*, recomp_context*); // driver, points: sets the career points
void career_track_prepare(uint8_t*, recomp_context*); // track, id: prepares a track of a new career
void career_track_set_available(uint8_t*, recomp_context*); // track, available: sets whether the menus offer it
void career_event_prepare(uint8_t*, recomp_context*); // event, id, track records, available: prepares an event
void career_event_close(uint8_t*, recomp_context*); // event: closes it, forgets its cup and round
void career_event_id(uint8_t*, recomp_context*); // event: its id
void career_event_offer(uint8_t*, recomp_context*); // event: offers it
void career_event_best_cup(uint8_t*, recomp_context*); // event: the best cup won: 0 is gold, 3 none
void career_start_and_apply_name_codes(uint8_t*, recomp_context*); // career, new career: starts it over, applies the name codes
void career_file_championship_race(uint8_t*, recomp_context*); // career: stores the results of the last race
void career_start_under_name(uint8_t*, recomp_context*); // career, name: starts its driver
void career_driver(uint8_t*, recomp_context*); // career: its driver
void career_take_car_and_join_team(uint8_t*, recomp_context*); // career, car: sets the own car
void career_own_car(uint8_t*, recomp_context*); // career: own car
void career_set_driver_employed(uint8_t*, recomp_context*); // career, signed: sets whether a team employs the driver
void career_lend_earned_cars(uint8_t*, recomp_context*); // career: lends the cars the driver's rank has earned
void career_own_team(uint8_t*, recomp_context*); // career: own team
void career_set_own_team(uint8_t*, recomp_context*); // career, id: sets the own team
void career_team_by_id(uint8_t*, recomp_context*); // career, id: team
void career_clear_entrants(uint8_t*, recomp_context*); // career: clears the entrants
void career_current_event(uint8_t*, recomp_context*); // career: current event
void career_restore_cups(uint8_t*, recomp_context*); // career, GT1 cups, GT2 cups: restores the events' cups
void career_count_cups_and_offer_events(uint8_t*, recomp_context*); // career: offers the events that the cups have earned
void career_car_by_model(uint8_t*, recomp_context*); // career, model id: car
void career_track_by_id(uint8_t*, recomp_context*); // career, index: track
void career_forget_versus_score(uint8_t*, recomp_context*); // career: forgets the versus score
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
void wdc_compare_string(uint8_t*, recomp_context*); // text, text: 0 when equal
}

// How a career begins, continues from a saved driver, and moves on after an
// event. The records and their accessors are in src/game_career_records.h.
// Game thread; the caller passes the career object, normally career.
namespace {
using namespace wdc::career;
using wdc::guest::Frame;
using wdc::pak_notes::SavedDriver;

constexpr int boss_racing = 12, boss_racing_cars = 2;  // a third can be won
constexpr int novice_cup = 0, gt2_final = 9, gt1_final = 19; // event ids; the finals are the Invitational Cups
constexpr int gt2_models = 17, gt1_models = 18;
constexpr int most_restarts = 9;
}

// career_prepare(career): prepares the whole career object when the menu
// starts. Quick Race offers six cars of GT2; the first two teams and events
// are available.
extern "C" void career_prepare(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4;
    wdc_require_guest_range(career, Object::bytes, 4);
    const Frame frame(rdram, ctx, 0x30);
    const gpr car_records = ADD32(career, Object::cars), track_records = ADD32(career, Object::tracks);
    frame.call(sdk_rmonPrintf_empty, rom_text::raceinit_size_is_number_2, RaceSetup::bytes);
    MEM_W(Object::own_team, career) = 0;
    MEM_B(Object::new_career, career) = 1;
    MEM_W(Object::quick_track, career) = 0;
    MEM_W(Object::quick_car, career) = 6;
    MEM_W(Object::last_series, career) = Gt2;
    MEM_W(Career::restarts, career) = 0;
    for (int flag : {Object::employed, Object::ghost_ready, Object::ghost_saved, Object::gt1_news,
             Object::team10_closed, Object::mirror_once, Object::ghost_watched, Career::ending, Career::race_select,
             Career::infinite_restarts, Career::mirror_races, Object::unknown_1101, Object::race_finished, Object::replay_loaded})
        MEM_B(flag, career) = 0;
    frame.call(career_forget_versus_score, career);
    for (int i = 0; i < grid_size; ++i) {
        MEM_W(Object::entrants + i * Entrant::bytes + Entrant::model, career) = 0;
        MEM_W(Object::entrants + i * Entrant::bytes + Entrant::points, career) = 0;
        MEM_W(Object::standings + i * 4, career) = i;
    }
    frame.call(career_driver_start, career, globals::career_setup_no_name);
    for (int model = 0; model < CarModel::count; ++model) {
        const bool open = model == 0 || model == 2 || model == 3 || model == 6 || model == 9 || model == 14;
        frame.call(career_car_prepare, ADD32(car_records, model * CarRecord::bytes), model, int32_t(open));
    }
    for (int id = 0; id < TeamRecord::count; ++id)
        frame.call(career_team_prepare, team(career, id), id, car_records, int32_t(id < 2));
    for (int id = 0; id < TrackInfo::count; ++id)
        frame.call(career_track_prepare, ADD32(track_records, id * TrackRecord::bytes), id);
    for (int id = 0; id < EventRecord::count; ++id)
        frame.call(career_event_prepare, event(career, id), id, track_records, int32_t(id < 2));
    frame.call(career_lend_earned_cars, career);
    frame.call(career_clear_entrants, career);
    const gpr first_team = frame.call(career_team_by_id, career, MEM_W(Object::own_team, career));
    MEM_W(Object::own_car, career) = frame.call(career_team_select_car, first_team, 0);
}

// career_start_and_apply_name_codes(career, new career): `new career` closes all teams and
// events but those a new driver starts with. In either case a driver with one
// of ten names has the tracks of a venue opened in Quick Race.
extern "C" void career_start_and_apply_name_codes(uint8_t* rdram, recomp_context* ctx) {
    struct NameCode { uint32_t name; int first, end; };
    static constexpr NameCode codes[] = {
        {rom_text::fritz.address, 6, 12},  // fritz, Les Gets
        {rom_text::webstein.address, 0, 6},   // webstein, Hawaii
        {rom_text::vortex.address, 18, 24}, // vortex, New Zealand
        {rom_text::uncanny.address, 12, 18}, // uncanny, Las Vegas
        {rom_text::stuffy.address, 48, 54}, // stuffy, Kyoto
        {rom_text::jacqueline.address, 42, 48}, // jacqueline, Zurich
        {rom_text::skateordie.address, 30, 36}, // skateordie, Rome
        {rom_text::jigglypuff.address, 24, 30}, // jigglypuff, Lisbon
        {rom_text::jackedup.address, 54, 58}, // jackedup, Black Forest
        {rom_text::frozensky.address, 36, 42}, // frozensky, Sydney
    };
    const gpr career = ctx->r4;
    const uint8_t starts_over = uint8_t(ctx->r5);
    wdc_require_guest_range(career, Object::bytes, 4);
    const Frame frame(rdram, ctx, 0x58);
    MEM_B(Object::new_career, career) = starts_over;
    if (starts_over != 0) {
        MEM_B(Object::team10_closed, career) = 0;
        MEM_B(Object::team3_stage, career) = 0;
        MEM_W(Object::last_series, career) = Gt2;
        MEM_W(Career::restarts, career) = 0;
        frame.call(career_team_set_boss_car_count, team(career, boss_racing), boss_racing_cars);
        MEM_B(Object::employed, career) = 0;
        for (int i = 0; i < series_events; ++i) frame.call(career_event_close, event(career, series_events + i));
        for (int i = 0; i < series_events; ++i) frame.call(career_event_close, event(career, i));
        for (int id = gt2_teams; id < TeamRecord::count; ++id) frame.call(career_team_close, team(career, id));
        for (int id = 0; id < gt2_teams; ++id) frame.call(career_team_close, team(career, id));
        frame.call(career_lend_earned_cars, career);
        frame.call(career_event_offer, event(career, 0));
        frame.call(career_event_offer, event(career, 1));
    }
    const auto name = [&] { return frame.call(career_driver_name, career); };
    frame.call(sdk_rmonPrintf_empty, name());
    for (const NameCode& code : codes) {
        if (frame.call(wdc_compare_string, name(), address(code.name)) != 0) continue;
        for (int i = code.first; i < code.end; ++i) frame.call(career_track_set_available, frame.call(career_track_by_id, career, i), 1);
    }
}

// career_continue_saved(career): starts the career over and gives it the driver
// that was unpacked from the Controller Pak. Two rewards follow from the cups:
// gold in the GT2 Invitational Cup offers the first GT1 event, and gold in the
// GT1 one the Falcon Interceptor.
extern "C" void career_continue_saved(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4;
    wdc_require_guest_range(career, Object::bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    const auto word = [&](int field) { return int32_t(MEM_W(field, globals::driver_record)); };
    const auto byte = [&](int field) { return int32_t(MEM_BU(field, globals::driver_record)); };
    const auto driver = [&] { return frame.call(career_driver, career); };
    const auto car = [&](int model) { return frame.call(career_car_by_model, career, model); };
    const auto lend = [&](uint32_t mask, int first, int count) {
        for (int i = count - 1; i >= 0; --i, mask >>= 1) frame.call(career_car_set_available, car(first + i), int32_t(mask & 1));
    };
    const auto won = [&](int id) { return frame.call(career_event_best_cup, event(career, id)) == 0; };

    frame.call(career_start_under_name, career, globals::driver_record);
    frame.call(career_start_and_apply_name_codes, career, 1);
    frame.call(sdk_rmonPrintf_empty, rom_text::loading_game);
    const gpr scored = driver();
    frame.call(career_driver_set_points, scored, word(SavedDriver::points));
    frame.call(career_restore_cups, career, word(SavedDriver::gt1_cups), word(SavedDriver::gt2_cups));
    frame.call(career_take_car_and_join_team, career, car(byte(SavedDriver::car)));
    const gpr repainted = frame.call(career_own_car, career);
    frame.call(career_car_set_paint, repainted, byte(SavedDriver::paint));
    frame.call(career_set_own_team, career, frame.call(career_car_team_id, frame.call(career_own_car, career)));
    frame.call(career_set_driver_employed, career, 1);
    const gpr experienced = driver();
    frame.call(career_driver_set_events_finished, experienced, int32_t(MEM_H(SavedDriver::events, globals::driver_record)));
    const gpr timed = driver();
    frame.call(career_driver_add_time_raced, timed, float(word(SavedDriver::race_seconds)));
    const gpr employer = frame.call(career_own_team, career);
    frame.call(career_team_set_events_finished, employer, byte(SavedDriver::team_events));
    globals::career_series(rdram) = byte(SavedDriver::series);
    const int32_t stages = byte(SavedDriver::team_stages);
    MEM_B(Object::team3_stage, career) = stages & 0xF;
    MEM_B(SavedDriver::team_stages, globals::driver_record) = stages >> 4;
    MEM_B(Object::team10_closed, career) = stages >> 4;
    MEM_W(Career::restarts, career) = word(SavedDriver::restarts);
    lend(word(SavedDriver::gt2_cars), 0, gt2_models);
    lend(word(SavedDriver::gt1_cars), gt2_models, gt1_models);
    if (won(gt2_final)) {
        frame.call(sdk_rmonPrintf_empty, rom_text::gold_in_gt_2_invitational);
        frame.call(career_event_offer, event(career, series_events));
    }
    if (won(gt1_final)) {
        frame.call(sdk_rmonPrintf_empty, rom_text::gold_in_gt1_invitational_interceptor_available);
        frame.call(career_car_set_available, car(interceptor), 1);
    }
    frame.call(career_count_cups_and_offer_events, career);
    frame.call(career_lend_earned_cars, career);
}

// career_count_finished_event(career): counts a finished event for the driver, the car
// and the team, and gives its rewards. A win earns a restart, up to nine. A
// win in the GT2 Invitational Cup opens GT1. Winning the Novice Cup in an EXR
// Mystic lets Boss Racing lend its third car, the Falcon Interceptor.
extern "C" void career_count_finished_event(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4;
    wdc_require_guest_range(career, Object::bytes, 4);
    const Frame frame(rdram, ctx, 0x38);
    const auto won = [&] { return MEM_W(Object::standings, career) == 0; };
    const auto event_id = [&] { return int32_t(frame.call(career_event_id, frame.call(career_current_event, career))); };
    frame.call(career_driver_set_events_finished, career, int32_t(frame.call(career_driver_events_finished, career)) + 1);
    if (won() && int32_t(MEM_W(Career::restarts, career)) < most_restarts)
        MEM_W(Career::restarts, career) = MEM_W(Career::restarts, career) + 1;
    bool podium = false;
    for (int place = 0; place < 3; ++place) podium |= MEM_W(Object::standings + place * 4, career) == 0;
    frame.call(podium ? career_car_count_podium : career_car_count_other_finish, frame.call(career_own_car, career));
    const gpr employer = frame.call(career_own_team, career);
    frame.call(career_team_set_events_finished, employer, int32_t(frame.call(career_team_events_finished, frame.call(career_own_team, career))) + 1);
    if (event_id() == gt2_final && won()) {
        frame.call(career_event_offer, event(career, series_events));
        MEM_B(Object::gt1_news, career) = 1;
        globals::career_series(rdram) = Gt1;
    }
    if (event_id() == novice_cup && AT_W(globals::next_race_player_model) == mystic && won())
        frame.call(career_team_set_boss_car_count, team(career, boss_racing), boss_racing_cars + 1);
    frame.call(career_count_cups_and_offer_events, career);
    frame.call(career_lend_earned_cars, career);
    frame.call(career_file_championship_race, career);
}
