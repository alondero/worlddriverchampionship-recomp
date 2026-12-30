#include "game_career_object.h"
#include "game_cheats.h"
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_texts.h"
#include "guest_memory.h"

extern "C" {
void memory_copy(uint8_t*, recomp_context*); // memcpy(destination, source, bytes)
void career_car_name(uint8_t*, recomp_context*); // car record -> name
void career_track_course(uint8_t*, recomp_context*);
void career_track_id(uint8_t*, recomp_context*);
void career_track_layout(uint8_t*, recomp_context*);
void career_track_direction(uint8_t*, recomp_context*);
void career_track_laps(uint8_t*, recomp_context*);
void career_track_best_race(uint8_t*, recomp_context*); // returns float
void career_track_set_qualified(uint8_t*, recomp_context*);
void career_event_id(uint8_t*, recomp_context*);
void career_event_current_track(uint8_t*, recomp_context*); // event -> current track record
void career_event_current_round(uint8_t*, recomp_context*);
void career_event_qualifying_time(uint8_t*, recomp_context*); // returns float
void career_current_event(uint8_t*, recomp_context*); // career -> current event
void career_select_track(uint8_t*, recomp_context*);
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // diagnostic printf
}

namespace {
using wdc::guest::address;
using wdc::guest::Frame;
using wdc::career::Object;
using wdc::career::RaceSetup;

constexpr int entrants = 8;
constexpr int interceptor_team = Object::teams + 12 * wdc::career::TeamRecord::bytes;
constexpr int rival = 1 * 4; // the second entry of the setup's arrays of s32
enum Mode : int32_t { Practice = 0, TimeTrial = 1, Race = 2, NoTrackNotice = 10 };
}

// career_setup_championship_race(career, mode): builds the race configuration for the
// current championship event. Game thread. A retry restores saved_race.
extern "C" void career_setup_championship_race(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4;
    const int32_t mode = int32_t(ctx->r5);
    wdc_require_guest_range(career, Object::bytes, 4);
    const Frame frame(rdram, ctx, 0x38);
    const auto event = [&] { return frame.call(career_current_event, career); };

    MEM_W(RaceSetup::humans, globals::next_race) = 1;
    const gpr track = frame.call(career_event_current_track, event());
    for (int position = 0; position < entrants; ++position) {
        const int slot = Object::grid + position * 4;
        MEM_W(RaceSetup::slots, ADD32(globals::next_race, MEM_W(slot, career) * 4)) = position;
        const int32_t car = MEM_W(Object::entrants + wdc::career::Entrant::model, ADD32(career, MEM_W(slot, career) * wdc::career::Entrant::bytes));
        const gpr name = frame.call(career_car_name, ADD32(career, car * wdc::career::CarRecord::bytes + Object::cars));
        frame.call(sdk_rmonPrintf_empty, rom_text::number_text_3, position + 1, name);
    }

    MEM_W(RaceSetup::course, globals::next_race) = frame.call(career_track_course, track);
    MEM_W(RaceSetup::layout, globals::next_race) = frame.call(career_track_layout, track);
    MEM_W(RaceSetup::mirrored, globals::next_race) = wdc::cheats::mirror_championship(MEM_BU(Object::mirror_races, career) != 0);
    MEM_W(RaceSetup::reversed, globals::next_race) = frame.call(career_track_direction, track);
    MEM_W(RaceSetup::laps, globals::next_race) = frame.call(career_track_laps, track);
    MEM_W(RaceSetup::mode, globals::next_race) = mode;
    MEM_W(RaceSetup::replay, globals::next_race) = 0;
    MEM_W(RaceSetup::qualifying, globals::next_race) = 0;
    wdc::guest::store_float(rdram, globals::next_race, RaceSetup::total, frame.call_float(career_track_best_race, track));
    MEM_W(RaceSetup::event, globals::next_race) = frame.call(career_event_id, event());
    MEM_W(RaceSetup::round, globals::next_race) = frame.call(career_event_current_round, event());
    if (mode != NoTrackNotice)
        frame.call(career_select_track, career, frame.call(career_track_id, track));

    switch (mode) {
    case Practice:
        MEM_W(RaceSetup::laps, globals::next_race) = 0;
        MEM_W(RaceSetup::cars, globals::next_race) = 1;
        MEM_W(RaceSetup::slots, globals::next_race) = 0;
        return;
    case TimeTrial:
        wdc::guest::store_float(rdram, globals::next_race, RaceSetup::qualifying, frame.call_float(career_event_qualifying_time, event()));
        frame.call(career_track_set_qualified, track, 1);
        MEM_W(RaceSetup::cars, globals::next_race) = 1;
        MEM_W(RaceSetup::laps, globals::next_race) = 1;
        MEM_W(RaceSetup::slots, globals::next_race) = 0;
        break;
    case Race:
        MEM_W(RaceSetup::cars, globals::next_race) = entrants;
        for (int i = 0; i < entrants; ++i) MEM_W(Object::grid + i * 4, career) = entrants - 1 - i;
        // The final one-on-one against the Interceptor replaces the grid. It
        // reads the stored team class: a session cheat must not start it.
        if (frame.call(career_event_id, event()) == 0 && MEM_W(RaceSetup::models, globals::next_race) == wdc::career::mystic &&
            wdc::career::stored_team_class(rdram, ADD32(career, interceptor_team)) == 2) {
            MEM_B(Object::challenge, career) = 1;
            MEM_W(RaceSetup::models + rival, globals::next_race) = wdc::career::interceptor;
            MEM_W(RaceSetup::event, globals::next_race) = 0;
            MEM_W(RaceSetup::round, globals::next_race) = 2;
            MEM_W(RaceSetup::slots, globals::next_race) = 1;
            MEM_W(RaceSetup::slots + rival, globals::next_race) = 0;
            MEM_W(RaceSetup::cars, globals::next_race) = 2;
            MEM_W(RaceSetup::mirrored, globals::next_race) = 1;
        }
        break;
    default:
        return;
    }
    frame.call(memory_copy, globals::saved_race, globals::next_race, RaceSetup::bytes);
}
