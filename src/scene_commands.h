#pragma once
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"

// The BOSS command list every scene draw appends to. Game thread; the u32
// cursor scene_commands points into the frame arena.
namespace wdc::scene {

// Reserves one 8-byte command. The ROM takes the slot before it runs a helper
// that computes the command's address operand.
inline gpr reserve_command(uint8_t* rdram) {
    const gpr at = globals::scene_commands(rdram);
    globals::scene_commands(rdram) = int32_t(ADD32(at, layout::Command::bytes));
    return at;
}
inline void command(uint8_t* rdram, uint32_t first, uint32_t second) {
    const gpr at = reserve_command(rdram);
    MEM_W(layout::Command::second, at) = second;
    MEM_W(layout::Command::first, at) = first;
}
}
