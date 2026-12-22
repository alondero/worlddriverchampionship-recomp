#include "game_career.h"
#include "game_cheats.h"
#include "guest_memory.h"

// Recovered accessors for the career records. Session cheats are a view over
// the stored value for named menu callers only: `caller` is the MIPS return
// address, which the generator publishes at every direct call. Nothing here
// writes an unlock, so the Controller Pak packers see the stored bytes.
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
uint32_t caller(const recomp_context* ctx) { return uint32_t(ctx->r31); }
}

gpr wdc::career::stored_team_class(uint8_t* rdram, gpr team) {
    return word_field(rdram, team, Team::car_class);
}

extern "C" {
void func_800565E0(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = wdc::cheats::car_available(rdram, ctx->r4, byte_field(rdram, ctx->r4, Car::available), caller(ctx));
}
void func_800565EC(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = wdc::cheats::car_companion(rdram, ctx->r4, byte_field(rdram, ctx->r4, Car::companion), caller(ctx));
}
void func_80056974(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = wdc::cheats::team_available(rdram, ctx->r4, byte_field(rdram, ctx->r4, Team::available), caller(ctx));
}
void func_80056B90(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = wdc::cheats::team_class(rdram, ctx->r4, stored_team_class(rdram, ctx->r4), caller(ctx));
}
void func_80057000(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = wdc::cheats::track_available(rdram, ctx->r4, byte_field(rdram, ctx->r4, Track::available), caller(ctx));
}
void func_80057420(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = wdc::cheats::event_available(rdram, ctx->r4, byte_field(rdram, ctx->r4, Event::available), caller(ctx));
}
void func_8006663C(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = wdc::cheats::restart_count(word_field(rdram, ctx->r4, Career::restarts), caller(ctx));
}
// Restart-credit setter. Values of ten or more are ignored. The original
// infinite-restart code pins every accepted value back to nine.
void func_80066648(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4;
    const gpr stored = word_field(rdram, career, Career::restarts);
    const gpr credits = wdc::cheats::charged_restarts(ctx->r5, stored, caller(ctx));
    if (SIGNED(credits) >= 10) return;
    MEM_W(Career::restarts, career) = byte_field(rdram, career, Career::infinite_restarts) ? 9 : int32_t(credits);
}
void func_8006969C(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = wdc::cheats::race_select(byte_field(rdram, ctx->r4, Career::race_select));
}
void func_800696A8(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = wdc::cheats::ending(byte_field(rdram, ctx->r4, Career::ending), caller(ctx));
}
}
