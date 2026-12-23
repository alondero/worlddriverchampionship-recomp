#pragma once
#include "guest_call.h"

// The BOSS command list every scene draw appends to. Game thread; the u32
// cursor at 8007ED40 points into the frame arena.
namespace wdc::scene {
inline constexpr gpr commands = wdc::guest::address(0x8007ED40);

// Reserves one 8-byte command. The ROM takes the slot before it runs a helper
// that computes the command's address operand.
inline gpr reserve_command(uint8_t* rdram) {
    const gpr at = MEM_W(0, commands);
    MEM_W(0, commands) = int32_t(ADD32(at, 8));
    return at;
}
inline void command(uint8_t* rdram, uint32_t first, uint32_t second) {
    const gpr at = reserve_command(rdram);
    MEM_W(4, at) = second;
    MEM_W(0, at) = first;
}
}
