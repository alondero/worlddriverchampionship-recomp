#include "game_career_object.h"

extern "C" {
void func_80056968(uint8_t*, recomp_context*); // team: its id
void func_80056CBC(uint8_t*, recomp_context*); // driver, name: starts a career under a name
void func_80056F4C(uint8_t*, recomp_context*); // track: its course's name
void func_80056F88(uint8_t*, recomp_context*); // track: its course
void func_800664F4(uint8_t*, recomp_context*); // career: any GT1 event available
void func_80066C30(uint8_t*, recomp_context*); // career: own team
void func_800673FC(uint8_t*, recomp_context*); // career, id: track
}

// What the menus and the race read from the career object and choose in it.
// Layout: src/game_career_object.h.
namespace {
using namespace wdc::career;
using wdc::guest::Frame;

gpr news(uint8_t* rdram, gpr career, int index_field) {
    const gpr entry = ADD32(object(career), Object::news + uint32_t(MEM_W(index_field, career)) * Object::news_bytes);
    wdc_require_guest_range(entry, Object::news_bytes, 4);
    return entry;
}
gpr entrant(gpr career, int32_t index) {
    wdc_require_guest_index(index, grid_size);
    return ADD32(object(career), Object::entrants + index * Object::entrant_bytes);
}
// The entrant at a place, from 0, of the standings or the grid.
gpr entrant_at(uint8_t* rdram, gpr career, int list, int32_t place) {
    wdc_require_guest_index(place, grid_size);
    return entrant(career, MEM_W(list + place * 4, object(career)));
}
bool gt1_open(uint8_t* rdram) { return MEM_W(0, open_series) == Gt1; }
gpr event_in_series(uint8_t* rdram, gpr career, int32_t index) {
    return event(career, (gt1_open(rdram) ? uint32_t(series_events) : 0) + uint32_t(index));
}
void forget_finished_race(uint8_t* rdram, gpr career) { MEM_B(Object::race_finished, object(career)) = 0; }
}

// USA func_80066484(career): leaves an arcade race, which then has no replay to save.
extern "C" void func_80066484(uint8_t* rdram, recomp_context* ctx) {
    forget_finished_race(rdram, ctx->r4);
}

// USA func_80066490(career): leaves a versus race, which then has no replay to save.
extern "C" void func_80066490(uint8_t* rdram, recomp_context* ctx) {
    forget_finished_race(rdram, ctx->r4);
}

// USA func_8006649C(career): the driver leaves team 3, which lends no more cars.
extern "C" void func_8006649C(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(Object::team3_stage, object(ctx->r4)) = Left;
}

// USA func_800664AC(career): whether team 10 lends no more cars, because the
// driver has joined team 4.
extern "C" void func_800664AC(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(Object::team10_closed, object(ctx->r4));
}

// USA func_800664B8(career): the driver's history with team 3: 0 never joined,
// 1 joined, 2 left.
extern "C" void func_800664B8(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(Object::team3_stage, object(ctx->r4));
}

// USA func_800664C4(career): whether GT1 has just opened.
extern "C" void func_800664C4(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(Object::gt1_news, object(ctx->r4));
}

// USA func_800664D0(career, news): sets whether GT1 has just opened.
extern "C" void func_800664D0(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(Object::gt1_news, object(ctx->r4)) = ctx->r5;
}

// USA func_800664E8(career): whether a race against the Interceptor alone has
// been set up. Only two of its eight results are real.
extern "C" void func_800664E8(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(Object::challenge, object(ctx->r4));
}

// USA func_800665BC(career, name): starts a career under a name.
extern "C" void func_800665BC(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80056CBC, ctx->r4, ctx->r5);
}

// USA func_800665DC(career): its driver, the first thing in the object.
extern "C" void func_800665DC(uint8_t*, recomp_context* ctx) {
    ctx->r2 = int32_t(ctx->r4);
}

// USA func_800665E8(career, name): sets who gets the next records, cut to 12 characters.
extern "C" void func_800665E8(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4), name = ctx->r5;
    wdc_require_guest_range(name, 1);
    int length = 0;
    for (uint8_t letter = MEM_BU(0, name); letter != 0 && length < longest_name; letter = MEM_BU(length, name))
        MEM_B(Object::record_holder + length++, career) = letter;
    MEM_B(Object::record_holder + length, career) = 0;
}

// USA func_80066630(career): the name for the next records.
extern "C" void func_80066630(uint8_t*, recomp_context* ctx) {
    ctx->r2 = ADD32(ctx->r4, Object::record_holder);
}

// USA func_800668CC(career, team id): adds the news that the driver has signed for a team.
extern "C" void func_800668CC(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4, entry = news(rdram, career, Object::news_count);
    MEM_W(0, entry) = ctx->r5;
    MEM_W(4, entry) = Signed;
    MEM_W(Object::news_count, career) = MEM_W(Object::news_count, career) + 1;
}

// USA func_80066908(career): how many news items the teams have.
extern "C" void func_80066908(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(Object::news_count, object(ctx->r4));
}

// USA func_80066914(career): how many of the news items are still to be shown.
extern "C" void func_80066914(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    ctx->r2 = int32_t(uint32_t(MEM_W(Object::news_count, career)) - uint32_t(MEM_W(Object::news_read, career)));
}

// USA func_80066928(career): the team that the next news item is from.
extern "C" void func_80066928(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(0, news(rdram, ctx->r4, Object::news_read));
}

// USA func_80066940(career): what the next news item says, a Message.
extern "C" void func_80066940(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(4, news(rdram, ctx->r4, Object::news_read));
}

// USA func_80066958(career): moves past a news item. After the last there are none.
extern "C" void func_80066958(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    const int32_t next = MEM_W(Object::news_read, career) + 1;
    MEM_W(Object::news_read, career) = next;
    if (next < int32_t(MEM_W(Object::news_count, career))) return;
    MEM_W(Object::news_read, career) = 0;
    MEM_W(Object::news_count, career) = 0;
}

// USA func_80066A04(career): the own car's record.
extern "C" void func_80066A04(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(Object::own_car, object(ctx->r4));
}

// USA func_80066A10(career): whether a team employs the driver.
extern "C" void func_80066A10(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(Object::employed, object(ctx->r4));
}

// USA func_80066A1C(career, employed): sets whether a team employs the driver.
extern "C" void func_80066A1C(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(Object::employed, object(ctx->r4)) = ctx->r5;
}

// USA func_80066BE0(): how many teams the open series has: 8 in GT1, 7 in GT2.
extern "C" void func_80066BE0(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = gt1_open(rdram) ? TeamRecord::count - gt2_teams : gt2_teams;
}

// USA func_80066C08(career): the own team's id.
extern "C" void func_80066C08(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = frame.call(func_80056968, frame.call(func_80066C30, ctx->r4));
}

// USA func_80066C30(career): the own team's record.
extern "C" void func_80066C30(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    ctx->r2 = team(career, MEM_W(Object::own_team, career));
}

// USA func_80066C70(career, id): sets the own team.
extern "C" void func_80066C70(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(Object::own_team, object(ctx->r4)) = ctx->r5;
}

// USA func_80066C7C(career, id): a team's record. 0 to 6 are GT2, 7 to 14 GT1.
extern "C" void func_80066C7C(uint8_t*, recomp_context* ctx) {
    ctx->r2 = team(ctx->r4, ctx->r5);
}

// USA func_80066CB8(career): clears the cars and points of the eight entrants.
extern "C" void func_80066CB8(uint8_t* rdram, recomp_context* ctx) {
    for (int i = 0; i < grid_size; ++i) {
        MEM_W(0, entrant(ctx->r4, i)) = 0;
        MEM_W(4, entrant(ctx->r4, i)) = 0;
    }
}

// USA func_80066D54(career): the current event of the open series.
extern "C" void func_80066D54(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    ctx->r2 = event_in_series(rdram, career, MEM_W(Object::current_event, career));
}

// USA func_80066DA0(career, index): sets the current event, 0 to 9.
extern "C" void func_80066DA0(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(Object::current_event, object(ctx->r4)) = ctx->r5;
}

// USA func_80066DAC(career, index): an event of the open series, 0 to 9.
extern "C" void func_80066DAC(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = event_in_series(rdram, ctx->r4, ctx->r5);
}

// USA func_80067220(career, place): the car at a place, from 0, of the event's standings.
extern "C" void func_80067220(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = car(ctx->r4, MEM_W(0, entrant_at(rdram, ctx->r4, Object::standings, ctx->r5)));
}

// USA func_80067254(career, model): the place of a car in the event's standings, or 0
// when it does not take part.
extern "C" void func_80067254(uint8_t* rdram, recomp_context* ctx) {
    for (int place = 0; place < grid_size; ++place) {
        if (int32_t(ctx->r5) != int32_t(MEM_W(0, entrant_at(rdram, ctx->r4, Object::standings, place)))) continue;
        ctx->r2 = place;
        return;
    }
    ctx->r2 = 0;
}

// USA func_800672F8(career, place): the points at a place, from 0, of the event's standings.
extern "C" void func_800672F8(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(4, entrant_at(rdram, ctx->r4, Object::standings, ctx->r5));
}

// USA func_80067318(career, model): a car's points in the event, or 0 when it does not
// take part.
extern "C" void func_80067318(uint8_t* rdram, recomp_context* ctx) {
    for (int i = 0; i < grid_size; ++i) {
        const gpr rival = entrant(ctx->r4, i);
        if (int32_t(ctx->r5) != int32_t(MEM_W(0, rival))) continue;
        ctx->r2 = MEM_W(4, rival);
        return;
    }
    ctx->r2 = 0;
}

// USA func_8006738C(career, place): the car at a place, from 0, of the grid.
extern "C" void func_8006738C(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = car(ctx->r4, MEM_W(0, entrant_at(rdram, ctx->r4, Object::grid, ctx->r5)));
}

// USA func_800673C0(): how many events a series has, 10.
extern "C" void func_800673C0(uint8_t*, recomp_context* ctx) {
    ctx->r2 = series_events;
}

// USA func_800673D0(career, model): the record of a car. A model past the last gives the first.
extern "C" void func_800673D0(uint8_t*, recomp_context* ctx) {
    const int32_t model = ctx->r5;
    ctx->r2 = car(ctx->r4, model < CarModel::count ? model : 0);
}

// USA func_800673FC(career, id): the record of a track, 0 to 57.
extern "C" void func_800673FC(uint8_t*, recomp_context* ctx) {
    ctx->r2 = track(ctx->r4, ctx->r5);
}

// USA func_80067410(career, course): the name of a course, or an empty text for none.
extern "C" void func_80067410(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr no_name = address(0x800A1068);
    const gpr career = ctx->r4;
    const int32_t course = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    for (int id = 0; id < TrackInfo::count; ++id) {
        if (int32_t(frame.call(func_80056F88, track(career, id))) != course) continue;
        ctx->r2 = frame.call(func_80056F4C, track(career, id));
        return;
    }
    ctx->r2 = no_name;
}

// USA func_80067484(career): remembers the series when the player leaves the career.
extern "C" void func_80067484(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(Object::last_series, object(ctx->r4)) = MEM_W(0, open_series);
}

// USA func_80067498(career): goes back to the series the player left the career in. It
// is GT2 while no event of GT1 is available.
extern "C" void func_80067498(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    const bool gt1 = MEM_W(Object::last_series, career) == Gt1 && frame.call(func_800664F4, career) != 0;
    MEM_W(0, open_series) = gt1 ? Gt1 : Gt2;
}

// USA func_800682B0(career, model, paint): sets the first player's versus car.
extern "C" void func_800682B0(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    MEM_W(Object::versus_cars, career) = ctx->r5;
    MEM_W(Object::versus_cars + 4, career) = ctx->r6;
}

// USA func_800682C0(career, s32* paint): the model of the first player's versus car, and
// its paint through the pointer.
extern "C" void func_800682C0(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4), paint = ctx->r5;
    wdc_require_guest_range(paint, 4, 4);
    MEM_W(0, paint) = MEM_W(Object::versus_cars + 4, career);
    ctx->r2 = MEM_W(Object::versus_cars, career);
}

// USA func_800682D4(career, model, paint): sets the second player's versus car. An uncalled
// copy of func_800682C0 for that car follows at 800682E4.
extern "C" void func_800682D4(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    MEM_W(Object::versus_cars + 8, career) = ctx->r5;
    MEM_W(Object::versus_cars + 12, career) = ctx->r6;
}

// USA func_800682F8(career): forgets the versus score.
extern "C" void func_800682F8(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    MEM_W(Object::versus_wins, career) = 0;
    MEM_W(Object::versus_wins + 4, career) = 0;
}

// USA func_80068308(career): versus races the first player has won.
extern "C" void func_80068308(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(Object::versus_wins, object(ctx->r4));
}

// USA func_80068314(career): versus races the second player has won.
extern "C" void func_80068314(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(Object::versus_wins + 4, object(ctx->r4));
}

// USA func_80068A90(career): whether the last time attack left a ghost to save.
extern "C" void func_80068A90(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(Object::ghost_saved, object(ctx->r4));
}

// USA func_80068A9C(career): whether an arcade or versus race left a replay to save.
extern "C" void func_80068A9C(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(Object::race_finished, object(ctx->r4));
}

// USA func_80069120(career): whether the race set up is a loaded replay.
extern "C" void func_80069120(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(Object::replay_loaded, object(ctx->r4));
}

// USA func_8006912C(career): the loaded replay is over.
extern "C" void func_8006912C(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(Object::replay_loaded, object(ctx->r4)) = 0;
}

// USA func_80069138(career, id): sets the team whose cars the quick race lists show.
extern "C" void func_80069138(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(Object::quick_team, object(ctx->r4)) = ctx->r5;
}

// USA func_80069144(career): the team whose cars the quick race lists show.
extern "C" void func_80069144(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    ctx->r2 = team(career, MEM_W(Object::quick_team, career));
}

// USA func_80069184(career): the selected track's record.
extern "C" void func_80069184(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = frame.call(func_800673FC, career, MEM_W(Object::quick_track, career));
}

// USA func_800691A4(career): the selected track's id.
extern "C" void func_800691A4(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(Object::quick_track, object(ctx->r4));
}

// USA func_800691B0(career): the record of the car selected for quick races.
extern "C" void func_800691B0(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    ctx->r2 = car(career, MEM_W(Object::quick_car, career));
}

// USA func_800691D0(career, model): selects a car for quick races.
extern "C" void func_800691D0(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(Object::quick_car, object(ctx->r4)) = ctx->r5;
}

// USA func_800691DC(career, id): selects a track. A championship race does so too, and
// the records of the race go to it.
extern "C" void func_800691DC(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(Object::quick_track, object(ctx->r4)) = ctx->r5;
}

// USA func_800692A0(career): mirrors the next quick race.
extern "C" void func_800692A0(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(Object::mirror_once, object(ctx->r4)) = 1;
}
