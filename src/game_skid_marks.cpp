#include "game_cheats.h"
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_memory.h"

// The smoke of src/game_tire_marks.cpp. This part reads
// the port's cheats, so it stays out of the ROM oracle.
namespace {
using wdc::guest::argument;
using wdc::guest::load_float;
using layout::Puffs, layout::PuffLook, layout::Smoke, layout::Vec3;

constexpr int point_bytes = 6; // s16[3]

// A packed 7-bit colour channel at 1.5 gain over a base of 64.
uint8_t channel(uint32_t packed, int shift) {
    const uint32_t value = (packed >> shift) & 0x7F;
    return value + (value >> 1) + 0x40;
}
}

// smoke_add_puff(smoke, position, strength, velocity, dirt, colour): adds a
// puff. A stronger one starts younger. The red cheat colours these.
extern "C" void smoke_add_puff(uint8_t* rdram, recomp_context* ctx) {
    const gpr smoke = ctx->r4, position = ctx->r5, velocity = ctx->r7;
    wdc_require_guest_range(smoke, Smoke::bytes, 4);
    wdc_require_guest_range(position, Vec3::bytes, 4);
    wdc_require_guest_range(velocity, Vec3::bytes, 4);
    const int32_t strength = int32_t(ctx->r6);
    const uint32_t dirt = argument(rdram, ctx, 5), colour = argument(rdram, ctx, 6);

    const gpr buffer = MEM_W(Smoke::puffs, smoke);
    wdc_require_guest_range(buffer, Puffs::bytes, 4);
    const int32_t index = MEM_W(Smoke::next_puff, smoke);
    const gpr point = ADD32(MEM_W(Puffs::points, buffer), index * point_bytes);
    const gpr look = ADD32(MEM_W(Puffs::looks, buffer), index * PuffLook::bytes);
    const gpr motion = ADD32(MEM_W(Smoke::velocities, smoke), index * point_bytes);
    wdc_require_guest_range(point, point_bytes, 2);
    wdc_require_guest_range(look, PuffLook::bytes, 2);
    wdc_require_guest_range(motion, point_bytes, 2);

    for (int axis = 0; axis < 3; ++axis) {
        const uint32_t fixed = TRUNC_W_S(load_float(rdram, position, axis * 4) * 65536.0f);
        MEM_H(axis * 2, point) = int32_t(fixed - uint32_t(MEM_W(Smoke::origin + axis * 4, smoke))) >> 9;
    }
    MEM_H(PuffLook::size, look) = 0x14;
    MEM_B(PuffLook::unknown_2, look) = 0;
    MEM_B(PuffLook::age, look) = (dirt << 5) - uint32_t(strength >> 3) + 0x1F;
    const bool red = wdc::cheats::red_skids(globals::red_skid_marks(rdram) != 0);
    MEM_B(PuffLook::red, look) = channel(colour, 25);
    MEM_B(PuffLook::green, look) = red ? 0 : channel(colour, 17);
    MEM_B(PuffLook::blue, look) = red ? 0 : channel(colour, 9);
    for (int axis = 0; axis < 3; ++axis)
        MEM_H(axis * 2, motion) = TRUNC_W_S(load_float(rdram, velocity, axis * 4) * 16.0f);

    const int32_t capacity = MEM_W(Puffs::capacity, buffer), used = MEM_W(Smoke::puff_count, smoke);
    MEM_W(Smoke::next_puff, smoke) = index + 1 < capacity ? index + 1 : 0;
    if (used < capacity) MEM_W(Smoke::puff_count, smoke) = used + 1;
}
