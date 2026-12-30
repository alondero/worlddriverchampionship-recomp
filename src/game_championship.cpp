#include "game_career.h"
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
using wdc::career::Career;

// Live race configuration at next_race and the setup copy a retry restores.
constexpr int race_bytes = 0xA0;
constexpr int entrants = 8;

// Career offsets used only by championship setup.
constexpr int entrant_cars = 0x107C;   // 8 records of 8 bytes; +0 is a car index
constexpr int entrant_order = 0x10DC;  // s32[8], entrant per grid position
constexpr int car_records = 0xB4C;
constexpr int interceptor_team = 0x20C;
constexpr int challenge_offered = 0x1058; // u8
enum Mode : int32_t { Practice = 0, TimeTrial = 1, Race = 2, NoTrackNotice = 10 };
}

// career_setup_championship_race(career, mode): builds the race configuration for the
// current championship event. Game thread; config fields are listed in
// docs/reference/runtime.md. Unnamed fields keep their offsets.
extern "C" void career_setup_championship_race(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4;
    const int32_t mode = int32_t(ctx->r5);
    wdc_require_guest_range(career, 0x1104, 4);
    const Frame frame(rdram, ctx, 0x38);
    const auto event = [&] { return frame.call(career_current_event, career); };

    MEM_W(0x00, globals::next_race) = 1;
    const gpr track = frame.call(career_event_current_track, event());
    for (int position = 0; position < entrants; ++position) {
        const int slot = entrant_order + position * 4;
        MEM_W(0x48, ADD32(globals::next_race, MEM_W(slot, career) * 4)) = position;
        const int32_t car = MEM_W(entrant_cars, ADD32(career, MEM_W(slot, career) * 8));
        const gpr name = frame.call(career_car_name, ADD32(career, car * 20 + car_records));
        frame.call(sdk_rmonPrintf_empty, rom_text::number_text_3, position + 1, name);
    }

    MEM_W(0x70, globals::next_race) = frame.call(career_track_course, track);
    MEM_W(0x74, globals::next_race) = frame.call(career_track_layout, track);
    MEM_W(0x78, globals::next_race) = wdc::cheats::mirror_championship(MEM_BU(Career::mirror_races, career) != 0);
    MEM_W(0x7C, globals::next_race) = frame.call(career_track_direction, track);
    MEM_W(0x80, globals::next_race) = frame.call(career_track_laps, track);
    MEM_W(0x84, globals::next_race) = mode;
    MEM_W(0x88, globals::next_race) = 0;
    MEM_W(0x8C, globals::next_race) = 0;
    wdc::guest::store_float(rdram, globals::next_race, 0x90, frame.call_float(career_track_best_race, track));
    MEM_W(0x94, globals::next_race) = frame.call(career_event_id, event());
    MEM_W(0x98, globals::next_race) = frame.call(career_event_current_round, event());
    if (mode != NoTrackNotice)
        frame.call(career_select_track, career, frame.call(career_track_id, track));

    switch (mode) {
    case Practice:
        MEM_W(0x80, globals::next_race) = 0;
        MEM_W(0x04, globals::next_race) = 1;
        MEM_W(0x48, globals::next_race) = 0;
        return;
    case TimeTrial:
        wdc::guest::store_float(rdram, globals::next_race, 0x8C, frame.call_float(career_event_qualifying_time, event()));
        frame.call(career_track_set_qualified, track, 1);
        MEM_W(0x04, globals::next_race) = 1;
        MEM_W(0x80, globals::next_race) = 1;
        MEM_W(0x48, globals::next_race) = 0;
        break;
    case Race:
        MEM_W(0x04, globals::next_race) = entrants;
        for (int i = 0; i < entrants; ++i) MEM_W(entrant_order + i * 4, career) = entrants - 1 - i;
        // The final one-on-one against the Interceptor replaces the grid. It
        // reads the stored team class: a session cheat must not start it.
        if (frame.call(career_event_id, event()) == 0 && MEM_W(0x08, globals::next_race) == 33 &&
            wdc::career::stored_team_class(rdram, ADD32(career, interceptor_team)) == 2) {
            MEM_B(challenge_offered, career) = 1;
            MEM_W(0x0C, globals::next_race) = 34;
            MEM_W(0x94, globals::next_race) = 0;
            MEM_W(0x98, globals::next_race) = 2;
            MEM_W(0x48, globals::next_race) = 1;
            MEM_W(0x4C, globals::next_race) = 0;
            MEM_W(0x04, globals::next_race) = 2;
            MEM_W(0x78, globals::next_race) = 1;
        }
        break;
    default:
        return;
    }
    frame.call(memory_copy, globals::saved_race, globals::next_race, race_bytes);
}
