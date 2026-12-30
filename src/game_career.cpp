#include "game_career.h"
#include "game_cheats.h"
#include "game_menu.h"
#include "guest_memory.h"

// Recovered accessors for the career records. They return the stored value;
// src/game_menu.h adds the session cheats' view for the menus alone.
namespace {
using namespace wdc::career;

gpr byte_field(uint8_t* rdram, gpr record, int offset) {
    wdc_require_guest_range(ADD32(record, offset), 1);
    return MEM_BU(offset, record);
}
gpr word_field(uint8_t* rdram, gpr record, int offset) {
    wdc_require_guest_range(ADD32(record, offset), 4, 4);
    return MEM_W(offset, record);
}
}

gpr wdc::career::stored_team_class(uint8_t* rdram, gpr team) {
    return word_field(rdram, team, Team::car_class);
}

extern "C" {
void career_car_is_available(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = byte_field(rdram, ctx->r4, Car::available);
}
void career_car_companion_flag(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = byte_field(rdram, ctx->r4, Car::companion);
}
void career_team_is_available(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = byte_field(rdram, ctx->r4, Team::available);
}
void career_team_class(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = stored_team_class(rdram, ctx->r4);
}
void career_track_is_available(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = byte_field(rdram, ctx->r4, Track::available);
}
void career_event_is_available(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = byte_field(rdram, ctx->r4, Event::available);
}
void career_restarts_left(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = word_field(rdram, ctx->r4, Career::restarts);
}
// Restart-credit setter. Values of ten or more are ignored. The original
// infinite-restart code pins every accepted value back to nine.
void career_set_restarts(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4;
    const int32_t credits = int32_t(ctx->r5);
    if (credits >= 10) return;
    wdc_require_guest_range(ADD32(career, Career::restarts), 4, 4);
    MEM_W(Career::restarts, career) = byte_field(rdram, career, Career::infinite_restarts) ? 9 : credits;
}
void career_race_select_flag(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = wdc::cheats::race_select(byte_field(rdram, ctx->r4, Career::race_select));
}
void career_ending_flag(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = byte_field(rdram, ctx->r4, Career::ending);
}

// Whether a menu offers any of the first eight GT1 events, or any GT1 team.
void career_gt1_events_offered(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4;
    const wdc::guest::Frame frame(rdram, ctx, 0x30);
    gpr any = 0;
    for (int i = 0; i < 8 && any == 0; ++i)
        any = wdc::menu::offers_event(rdram, frame, ADD32(career, Career::later_events + i * Event::bytes));
    ctx->r2 = any;
}
void career_gt1_teams_offered(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4;
    const wdc::guest::Frame frame(rdram, ctx, 0x30);
    gpr any = 0;
    for (int i = 0; i < 8 && any == 0; ++i)
        any = wdc::menu::offers_team(rdram, frame, ADD32(career, Career::later_teams + i * Team::bytes));
    ctx->r2 = any;
}
}
