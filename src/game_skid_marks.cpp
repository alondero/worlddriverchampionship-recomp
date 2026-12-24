#include "game_cheats.h"
#include "guest_call.h"
#include "guest_memory.h"

// The smoke of src/game_tire_marks.cpp, whose fields it shares. This part reads
// the port's cheats, so it stays out of the ROM oracle.
namespace {
using wdc::guest::load_float;
constexpr gpr red_skids = wdc::guest::address(0x8007DC20); // u32 flag

// A packed 7-bit colour channel at 1.5 gain over a base of 64.
uint8_t channel(uint32_t packed, int shift) {
    const uint32_t value = (packed >> shift) & 0x7F;
    return value + (value >> 1) + 0x40;
}
}

// USA func_80008ED8(smoke, position, strength, velocity, dirt, colour): adds a
// puff. A stronger one starts younger. The red cheat colours these.
extern "C" void func_80008ED8(uint8_t* rdram, recomp_context* ctx) {
    const gpr smoke = ctx->r4, position = ctx->r5, velocity = ctx->r7;
    wdc_require_guest_range(smoke, 0x1C, 4);
    wdc_require_guest_range(position, 12, 4);
    wdc_require_guest_range(velocity, 12, 4);
    const int32_t strength = int32_t(ctx->r6);
    const uint32_t dirt = MEM_W(0x10, ctx->r29), colour = MEM_W(0x14, ctx->r29);

    const gpr buffer = MEM_W(0x0, smoke);
    wdc_require_guest_range(buffer, 0x14, 4);
    const int32_t index = MEM_W(0x14, smoke);
    const gpr point = ADD32(MEM_W(0x0, buffer), index * 6);
    const gpr attributes = ADD32(MEM_W(0x10, buffer), index * 8);
    const gpr motion = ADD32(MEM_W(0x10, smoke), index * 6);
    wdc_require_guest_range(point, 6, 2);
    wdc_require_guest_range(attributes, 8, 2);
    wdc_require_guest_range(motion, 6, 2);

    for (int axis = 0; axis < 3; ++axis) {
        const uint32_t fixed = TRUNC_W_S(load_float(rdram, position, axis * 4) * 65536.0f);
        MEM_H(axis * 2, point) = int32_t(fixed - uint32_t(MEM_W(4 + axis * 4, smoke))) >> 9;
    }
    MEM_H(0, attributes) = 0x14;
    MEM_B(2, attributes) = 0;
    MEM_B(3, attributes) = (dirt << 5) - uint32_t(strength >> 3) + 0x1F;
    const bool red = wdc::cheats::red_skids(MEM_W(0, red_skids) != 0);
    MEM_B(4, attributes) = channel(colour, 25);
    MEM_B(5, attributes) = red ? 0 : channel(colour, 17);
    MEM_B(6, attributes) = red ? 0 : channel(colour, 9);
    for (int axis = 0; axis < 3; ++axis)
        MEM_H(axis * 2, motion) = TRUNC_W_S(load_float(rdram, velocity, axis * 4) * 16.0f);

    const int32_t capacity = MEM_W(0x4, buffer), used = MEM_W(0x18, smoke);
    MEM_W(0x14, smoke) = index + 1 < capacity ? index + 1 : 0;
    if (used < capacity) MEM_W(0x18, smoke) = used + 1;
}
