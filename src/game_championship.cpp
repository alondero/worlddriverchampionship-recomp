#include "game_career.h"
#include "game_cheats.h"
#include "guest_call.h"
#include "guest_memory.h"

extern "C" {
void func_80019EC4(uint8_t*, recomp_context*); // memcpy(destination, source, bytes)
void func_800563BC(uint8_t*, recomp_context*); // car record -> name
void func_80056F88(uint8_t*, recomp_context*);
void func_80056FAC(uint8_t*, recomp_context*);
void func_80056FB8(uint8_t*, recomp_context*);
void func_80056FDC(uint8_t*, recomp_context*);
void func_80057024(uint8_t*, recomp_context*);
void func_80057100(uint8_t*, recomp_context*); // returns float
void func_80057270(uint8_t*, recomp_context*);
void func_80057414(uint8_t*, recomp_context*);
void func_800574CC(uint8_t*, recomp_context*); // event -> current track record
void func_80057514(uint8_t*, recomp_context*);
void func_80057544(uint8_t*, recomp_context*); // returns float
void func_80066D54(uint8_t*, recomp_context*); // career -> current event
void func_800691DC(uint8_t*, recomp_context*);
void func_8006F63C(uint8_t*, recomp_context*); // diagnostic printf
}

namespace {
using wdc::guest::address;
using wdc::guest::Frame;
using wdc::career::Career;

// Live race configuration at 80092360 and the setup copy a retry restores.
constexpr gpr race = address(0x80092360);
constexpr gpr race_setup = address(0x80099B54);
constexpr int race_bytes = 0xA0;
constexpr int entrants = 8;
constexpr gpr entrant_format = address(0x800A10B4); // "%d - %s\n"

// Career offsets used only by championship setup.
constexpr int entrant_cars = 0x107C;   // 8 records of 8 bytes; +0 is a car index
constexpr int entrant_order = 0x10DC;  // s32[8], entrant per grid position
constexpr int car_records = 0xB4C;
constexpr int interceptor_team = 0x20C;
constexpr int challenge_offered = 0x1058; // u8
enum Mode : int32_t { Practice = 0, TimeTrial = 1, Race = 2, NoTrackNotice = 10 };
}

// USA func_80067F94(career, mode): builds the race configuration for the
// current championship event. Game thread; config fields are listed in
// docs/reference/runtime.md. Unnamed fields keep their offsets.
extern "C" void func_80067F94(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4;
    const int32_t mode = int32_t(ctx->r5);
    wdc_require_guest_range(career, 0x1104, 4);
    const Frame frame(rdram, ctx, 0x38);
    const auto event = [&] { return frame.call(func_80066D54, career); };

    MEM_W(0x00, race) = 1;
    const gpr track = frame.call(func_800574CC, event());
    for (int position = 0; position < entrants; ++position) {
        const int slot = entrant_order + position * 4;
        MEM_W(0x48, ADD32(race, MEM_W(slot, career) * 4)) = position;
        const int32_t car = MEM_W(entrant_cars, ADD32(career, MEM_W(slot, career) * 8));
        const gpr name = frame.call(func_800563BC, ADD32(career, car * 20 + car_records));
        frame.call(func_8006F63C, entrant_format, position + 1, name);
    }

    MEM_W(0x70, race) = frame.call(func_80056F88, track);
    MEM_W(0x74, race) = frame.call(func_80056FB8, track);
    MEM_W(0x78, race) = wdc::cheats::mirror_championship(MEM_BU(Career::mirror_races, career) != 0);
    MEM_W(0x7C, race) = frame.call(func_80056FDC, track);
    MEM_W(0x80, race) = frame.call(func_80057024, track);
    MEM_W(0x84, race) = mode;
    MEM_W(0x88, race) = 0;
    MEM_W(0x8C, race) = 0;
    wdc::guest::store_float(rdram, race, 0x90, frame.call_float(func_80057100, track));
    MEM_W(0x94, race) = frame.call(func_80057414, event());
    MEM_W(0x98, race) = frame.call(func_80057514, event());
    if (mode != NoTrackNotice)
        frame.call(func_800691DC, career, frame.call(func_80056FAC, track));

    switch (mode) {
    case Practice:
        MEM_W(0x80, race) = 0;
        MEM_W(0x04, race) = 1;
        MEM_W(0x48, race) = 0;
        return;
    case TimeTrial:
        wdc::guest::store_float(rdram, race, 0x8C, frame.call_float(func_80057544, event()));
        frame.call(func_80057270, track, 1);
        MEM_W(0x04, race) = 1;
        MEM_W(0x80, race) = 1;
        MEM_W(0x48, race) = 0;
        break;
    case Race:
        MEM_W(0x04, race) = entrants;
        for (int i = 0; i < entrants; ++i) MEM_W(entrant_order + i * 4, career) = entrants - 1 - i;
        // The final one-on-one against the Interceptor replaces the grid. It
        // reads the stored team class: a session cheat must not start it.
        if (frame.call(func_80057414, event()) == 0 && MEM_W(0x08, race) == 33 &&
            wdc::career::stored_team_class(rdram, ADD32(career, interceptor_team)) == 2) {
            MEM_B(challenge_offered, career) = 1;
            MEM_W(0x0C, race) = 34;
            MEM_W(0x94, race) = 0;
            MEM_W(0x98, race) = 2;
            MEM_W(0x48, race) = 1;
            MEM_W(0x4C, race) = 0;
            MEM_W(0x04, race) = 2;
            MEM_W(0x78, race) = 1;
        }
        break;
    default:
        return;
    }
    frame.call(func_80019EC4, race_setup, race, race_bytes);
}
