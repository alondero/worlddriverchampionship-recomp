#include "game_career_records.h"
#include "game_menu.h"
#include "game_pak_notes.h"

extern "C" {
void func_80056390(uint8_t*, recomp_context*); // car, model, open: prepares a car of a new career
void func_800563E4(uint8_t*, recomp_context*); // car, paint: sets its paint
void func_800563FC(uint8_t*, recomp_context*); // car: the id of its team
void func_800565BC(uint8_t*, recomp_context*); // car, available: sets whether the team lends it
void func_8005664C(uint8_t*, recomp_context*); // car: counts an event finished on the podium
void func_8005666C(uint8_t*, recomp_context*); // car: counts an event finished off the podium
void func_80056680(uint8_t*, recomp_context*); // team, id, car records, available: prepares a team
void func_800568B4(uint8_t*, recomp_context*); // team: closes it and its cars, and forgets their results
void func_80056B9C(uint8_t*, recomp_context*); // team, cars: sets how many cars Boss Racing lends
void func_80056BC0(uint8_t*, recomp_context*); // team, index: selects a car and returns its record
void func_80056CA4(uint8_t*, recomp_context*); // team: events finished for it since joining
void func_80056CB0(uint8_t*, recomp_context*); // team, events: sets the events finished for it
void func_80056CBC(uint8_t*, recomp_context*); // driver, name: starts a career under a name
void func_80056D24(uint8_t*, recomp_context*); // driver: its name
void func_80056D30(uint8_t*, recomp_context*); // driver: events finished
void func_80056D3C(uint8_t*, recomp_context*); // driver, events: sets the events finished
void func_80056D54(uint8_t*, recomp_context*); // driver, float32 seconds: adds to the time raced
void func_80056D88(uint8_t*, recomp_context*); // driver, points: sets the career points
void func_80056F20(uint8_t*, recomp_context*); // track, id: prepares a track of a new career
void func_8005700C(uint8_t*, recomp_context*); // track, available: sets whether the menus offer it
void func_80057294(uint8_t*, recomp_context*); // event, id, track records, available: prepares an event
void func_80057364(uint8_t*, recomp_context*); // event: closes it, forgets its cup and round
void func_80057414(uint8_t*, recomp_context*); // event: its id
void func_8005742C(uint8_t*, recomp_context*); // event: offers it
void func_80057624(uint8_t*, recomp_context*); // event: the best cup won: 0 is gold, 3 none
void func_80065928(uint8_t*, recomp_context*); // career, new career: starts it over, applies the name codes
void func_800660CC(uint8_t*, recomp_context*); // career: stores the results of the last race
void func_800665BC(uint8_t*, recomp_context*); // career, name: starts its driver
void func_800665DC(uint8_t*, recomp_context*); // career: its driver
void func_80066980(uint8_t*, recomp_context*); // career, car: sets the own car
void func_80066A04(uint8_t*, recomp_context*); // career: own car
void func_80066A1C(uint8_t*, recomp_context*); // career, signed: sets whether a team employs the driver
void func_80066A34(uint8_t*, recomp_context*); // career: lends the cars the driver's rank has earned
void func_80066C30(uint8_t*, recomp_context*); // career: own team
void func_80066C70(uint8_t*, recomp_context*); // career, id: sets the own team
void func_80066C7C(uint8_t*, recomp_context*); // career, id: team
void func_80066CB8(uint8_t*, recomp_context*); // career: clears the entrants
void func_80066D54(uint8_t*, recomp_context*); // career: current event
void func_80066DEC(uint8_t*, recomp_context*); // career, GT1 cups, GT2 cups: restores the events' cups
void func_80067008(uint8_t*, recomp_context*); // career: offers the events that the cups have earned
void func_800673D0(uint8_t*, recomp_context*); // career, model id: car
void func_800673FC(uint8_t*, recomp_context*); // career, index: track
void func_800682F8(uint8_t*, recomp_context*); // career: forgets the versus score
void func_8006F63C(uint8_t*, recomp_context*); // format, ...: debug print
void wdc_compare_string(uint8_t*, recomp_context*); // text, text: 0 when equal
}

// How a career begins, continues from a saved driver, and moves on after an
// event. The records and their accessors are in src/game_career_records.h.
// Game thread; the caller passes the career object, normally 80097D00.
namespace {
using namespace wdc::career;
using wdc::guest::Frame;
using wdc::menu::series;
using wdc::pak_notes::SavedDriver;
using wdc::pak_notes::driver_record;

// The career object's own fields, after the driver at its start.
constexpr int teams = 0x2C, own_team = 0x284, gt2_events = 0x288, gt1_events = 0x6E8, cars = 0xB4C, tracks = 0xE08;
constexpr int own_car = 0xFD8;                         // the car's record
constexpr int new_career = 0xFDC;                      // u8, how it last began; nothing recovered reads it
constexpr int employed = 0xFDD;                        // u8
constexpr int gt1_news = 0x1039;                       // u8, GT1 has just opened
constexpr int team10_closed = 0x103A;                  // u8, the driver has joined team 4
constexpr int team3_stage = 0x103B;                    // u8: 1 after joining team 3, 2 after leaving it
constexpr int last_series = 0x105C;                    // s32, as `series`
constexpr int replay_loaded = 0x1064, race_counted = 0x1065; // u8
constexpr int selected_track = 0x1068, selected_car = 0x106C; // s32, in the quick race
constexpr int new_ghost = 0x1074, ghost_ready = 0x1075, ghost_race = 0x1076; // u8
constexpr int entrant_cars = 0x107C, entrant_points = 0x1080, entrant_bytes = 8; // s32
constexpr int standings = 0x10BC;                      // s32[8], entrants in order; the player is entrant 0
constexpr int mirror_once = 0x10FC;                    // u8
constexpr int unread_flag = 0x1101;                    // u8, only ever cleared
constexpr int career_bytes = 0x1104;

constexpr int entrants = 8, series_events = 10, gt2_teams = 7;
constexpr int boss_racing = 12, boss_racing_cars = 2;  // a third can be won
constexpr int novice_cup = 0, gt2_final = 9, gt1_final = 19; // event ids; the finals are the Invitational Cups
constexpr int interceptor = 34, mystic = 33;
constexpr int gt2_models = 17, gt1_models = 18;
constexpr int most_restarts = 9;
enum Series : int32_t { Gt1 = 0, Gt2 = 1 };

constexpr gpr player_model = address(0x80092368);      // s32, race configuration

gpr team(gpr career, int id) { return ADD32(career, teams + id * TeamRecord::bytes); }
gpr event(gpr career, int id) { return ADD32(career, gt2_events + id * EventRecord::bytes); }
}

// USA func_80065040(career): prepares the whole career object when the menu
// starts. Quick Race offers six cars of GT2; the first two teams and events
// are available.
extern "C" void func_80065040(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr setup_size = address(0x800A0ED0); // "raceInit size is %d"
    constexpr gpr no_name = address(0x800A0EE8);
    const gpr career = ctx->r4;
    wdc_require_guest_range(career, career_bytes, 4);
    const Frame frame(rdram, ctx, 0x30);
    const gpr car_records = ADD32(career, cars), track_records = ADD32(career, tracks);
    frame.call(func_8006F63C, setup_size, 0xA0);
    MEM_W(own_team, career) = 0;
    MEM_B(new_career, career) = 1;
    MEM_W(selected_track, career) = 0;
    MEM_W(selected_car, career) = 6;
    MEM_W(last_series, career) = Gt2;
    MEM_W(Career::restarts, career) = 0;
    for (int flag : {employed, ghost_ready, new_ghost, gt1_news, team10_closed, mirror_once, ghost_race,
             Career::ending, Career::race_select, Career::infinite_restarts, Career::mirror_races, unread_flag,
             race_counted, replay_loaded})
        MEM_B(flag, career) = 0;
    frame.call(func_800682F8, career);
    for (int i = 0; i < entrants; ++i) {
        MEM_W(entrant_cars + i * entrant_bytes, career) = 0;
        MEM_W(entrant_points + i * entrant_bytes, career) = 0;
        MEM_W(standings + i * 4, career) = i;
    }
    frame.call(func_80056CBC, career, no_name);
    for (int model = 0; model < CarModel::count; ++model) {
        const bool open = model == 0 || model == 2 || model == 3 || model == 6 || model == 9 || model == 14;
        frame.call(func_80056390, ADD32(car_records, model * CarRecord::bytes), model, int32_t(open));
    }
    for (int id = 0; id < TeamRecord::count; ++id)
        frame.call(func_80056680, team(career, id), id, car_records, int32_t(id < 2));
    for (int id = 0; id < TrackInfo::count; ++id)
        frame.call(func_80056F20, ADD32(track_records, id * TrackRecord::bytes), id);
    for (int id = 0; id < EventRecord::count; ++id)
        frame.call(func_80057294, event(career, id), id, track_records, int32_t(id < 2));
    frame.call(func_80066A34, career);
    frame.call(func_80066CB8, career);
    const gpr first_team = frame.call(func_80066C7C, career, MEM_W(own_team, career));
    MEM_W(own_car, career) = frame.call(func_80056BC0, first_team, 0);
}

// USA func_80065928(career, new career): `new career` closes all teams and
// events but those a new driver starts with. In either case a driver with one
// of ten names has the tracks of a venue opened in Quick Race.
extern "C" void func_80065928(uint8_t* rdram, recomp_context* ctx) {
    struct NameCode { uint32_t name; int first, end; };
    static constexpr NameCode codes[] = {
        {0x800A0EEC, 6, 12},  // fritz, Les Gets
        {0x800A0EF4, 0, 6},   // webstein, Hawaii
        {0x800A0F00, 18, 24}, // vortex, New Zealand
        {0x800A0F08, 12, 18}, // uncanny, Las Vegas
        {0x800A0F10, 48, 54}, // stuffy, Kyoto
        {0x800A0F18, 42, 48}, // jacqueline, Zurich
        {0x800A0F24, 30, 36}, // skateordie, Rome
        {0x800A0F30, 24, 30}, // jigglypuff, Lisbon
        {0x800A0F3C, 54, 58}, // jackedup, Black Forest
        {0x800A0F48, 36, 42}, // frozensky, Sydney
    };
    const gpr career = ctx->r4;
    const uint8_t starts_over = uint8_t(ctx->r5);
    wdc_require_guest_range(career, career_bytes, 4);
    const Frame frame(rdram, ctx, 0x58);
    MEM_B(new_career, career) = starts_over;
    if (starts_over != 0) {
        MEM_B(team10_closed, career) = 0;
        MEM_B(team3_stage, career) = 0;
        MEM_W(last_series, career) = Gt2;
        MEM_W(Career::restarts, career) = 0;
        frame.call(func_80056B9C, team(career, boss_racing), boss_racing_cars);
        MEM_B(employed, career) = 0;
        for (int i = 0; i < series_events; ++i) frame.call(func_80057364, event(career, series_events + i));
        for (int i = 0; i < series_events; ++i) frame.call(func_80057364, event(career, i));
        for (int id = gt2_teams; id < TeamRecord::count; ++id) frame.call(func_800568B4, team(career, id));
        for (int id = 0; id < gt2_teams; ++id) frame.call(func_800568B4, team(career, id));
        frame.call(func_80066A34, career);
        frame.call(func_8005742C, event(career, 0));
        frame.call(func_8005742C, event(career, 1));
    }
    const auto name = [&] { return frame.call(func_80056D24, career); };
    frame.call(func_8006F63C, name());
    for (const NameCode& code : codes) {
        if (frame.call(wdc_compare_string, name(), address(code.name)) != 0) continue;
        for (int i = code.first; i < code.end; ++i) frame.call(func_8005700C, frame.call(func_800673FC, career, i), 1);
    }
}

// USA func_80065D30(career): starts the career over and gives it the driver
// that was unpacked from the Controller Pak. Two rewards follow from the cups:
// gold in the GT2 Invitational Cup offers the first GT1 event, and gold in the
// GT1 one the Falcon Interceptor.
extern "C" void func_80065D30(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr loading = address(0x800A0F54);    // "Loading Game!!!!"
    constexpr gpr gt2_gold = address(0x800A0F68);   // "gold in GT 2 invitational"
    constexpr gpr gt1_gold = address(0x800A0F84);   // "gold in GT1 invitational, interceptor available"
    const gpr career = ctx->r4;
    wdc_require_guest_range(career, career_bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    const auto word = [&](int field) { return int32_t(MEM_W(field, driver_record)); };
    const auto byte = [&](int field) { return int32_t(MEM_BU(field, driver_record)); };
    const auto driver = [&] { return frame.call(func_800665DC, career); };
    const auto car = [&](int model) { return frame.call(func_800673D0, career, model); };
    const auto lend = [&](uint32_t mask, int first, int count) {
        for (int i = count - 1; i >= 0; --i, mask >>= 1) frame.call(func_800565BC, car(first + i), int32_t(mask & 1));
    };
    const auto won = [&](int id) { return frame.call(func_80057624, event(career, id)) == 0; };

    frame.call(func_800665BC, career, driver_record);
    frame.call(func_80065928, career, 1);
    frame.call(func_8006F63C, loading);
    const gpr scored = driver();
    frame.call(func_80056D88, scored, word(SavedDriver::points));
    frame.call(func_80066DEC, career, word(SavedDriver::gt1_cups), word(SavedDriver::gt2_cups));
    frame.call(func_80066980, career, car(byte(SavedDriver::car)));
    const gpr repainted = frame.call(func_80066A04, career);
    frame.call(func_800563E4, repainted, byte(SavedDriver::paint));
    frame.call(func_80066C70, career, frame.call(func_800563FC, frame.call(func_80066A04, career)));
    frame.call(func_80066A1C, career, 1);
    const gpr experienced = driver();
    frame.call(func_80056D3C, experienced, int32_t(MEM_H(SavedDriver::events, driver_record)));
    const gpr timed = driver();
    frame.call(func_80056D54, timed, float(word(SavedDriver::race_seconds)));
    const gpr employer = frame.call(func_80066C30, career);
    frame.call(func_80056CB0, employer, byte(SavedDriver::team_events));
    MEM_W(0, series) = byte(SavedDriver::series);
    const int32_t stages = byte(SavedDriver::team_stages);
    MEM_B(team3_stage, career) = stages & 0xF;
    MEM_B(SavedDriver::team_stages, driver_record) = stages >> 4;
    MEM_B(team10_closed, career) = stages >> 4;
    MEM_W(Career::restarts, career) = word(SavedDriver::restarts);
    lend(word(SavedDriver::gt2_cars), 0, gt2_models);
    lend(word(SavedDriver::gt1_cars), gt2_models, gt1_models);
    if (won(gt2_final)) {
        frame.call(func_8006F63C, gt2_gold);
        frame.call(func_8005742C, event(career, series_events));
    }
    if (won(gt1_final)) {
        frame.call(func_8006F63C, gt1_gold);
        frame.call(func_800565BC, car(interceptor), 1);
    }
    frame.call(func_80067008, career);
    frame.call(func_80066A34, career);
}

// USA func_80065F5C(career): counts a finished event for the driver, the car
// and the team, and gives its rewards. A win earns a restart, up to nine. A
// win in the GT2 Invitational Cup opens GT1. Winning the Novice Cup in an EXR
// Mystic lets Boss Racing lend its third car, the Falcon Interceptor.
extern "C" void func_80065F5C(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4;
    wdc_require_guest_range(career, career_bytes, 4);
    const Frame frame(rdram, ctx, 0x38);
    const auto won = [&] { return MEM_W(standings, career) == 0; };
    const auto event_id = [&] { return int32_t(frame.call(func_80057414, frame.call(func_80066D54, career))); };
    frame.call(func_80056D3C, career, int32_t(frame.call(func_80056D30, career)) + 1);
    if (won() && int32_t(MEM_W(Career::restarts, career)) < most_restarts)
        MEM_W(Career::restarts, career) = MEM_W(Career::restarts, career) + 1;
    bool podium = false;
    for (int place = 0; place < 3; ++place) podium |= MEM_W(standings + place * 4, career) == 0;
    frame.call(podium ? func_8005664C : func_8005666C, frame.call(func_80066A04, career));
    const gpr employer = frame.call(func_80066C30, career);
    frame.call(func_80056CB0, employer, int32_t(frame.call(func_80056CA4, frame.call(func_80066C30, career))) + 1);
    if (event_id() == gt2_final && won()) {
        frame.call(func_8005742C, event(career, series_events));
        MEM_B(gt1_news, career) = 1;
        MEM_W(0, series) = Gt1;
    }
    if (event_id() == novice_cup && MEM_W(0, player_model) == mystic && won())
        frame.call(func_80056B9C, team(career, boss_racing), boss_racing_cars + 1);
    frame.call(func_80067008, career);
    frame.call(func_80066A34, career);
    frame.call(func_800660CC, career);
}
