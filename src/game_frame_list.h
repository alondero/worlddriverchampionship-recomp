#pragma once
#include "guest_call.h"

extern "C" void draw_memory_display_list(uint8_t*, recomp_context*); // command count: arena display list

// Short display lists in the frame's packet arena, which the frame's command
// list runs in turn. Commands are two u32 in the order of F3DEX2; coordinates
// are pixels. Game thread, after frame_begin_list has started the picture.
namespace wdc::frame_list {
inline constexpr gpr commands = guest::address(0x8007ED84); // u32, where the next command goes

inline constexpr uint32_t run_list = 0x0E000000, end_list = 0xDF000000, pipe_sync = 0xE7000000,
    state_changes = 0xDDFFFFFF, // BOSS's own; stands before each set_other_modes, with a second word of ones
    set_other_modes = 0xEF000000, set_scissor = 0xED000000, fill_rectangle = 0xF6000000, fill_color = 0xF7000000,
    fog_color = 0xF8000000, primitive_color = 0xFA000000, set_combine = 0xFC000000, color_image = 0xFF000000;
inline constexpr uint32_t cycle_type = 0xE3000A01, color_dither = 0xE3001801, render_mode = 0xE200001C;
inline constexpr uint32_t one_cycle = 0x000000, fill_cycle = 0x300000; // cycle types

inline constexpr uint32_t physical(gpr at) { return guest::bits(at) & 0xFFFFFF; }

// Adds one command to the frame's command list.
inline void command(uint8_t* rdram, uint32_t first, uint32_t second) {
    const gpr at = MEM_W(0, commands);
    MEM_W(0, commands) = int32_t(ADD32(at, 8));
    MEM_W(0, at) = first;
    MEM_W(4, at) = second;
}

struct List {
    uint8_t* rdram;
    gpr at;
    void operator()(uint32_t first, uint32_t second = 0) {
        MEM_W(0, at) = first;
        MEM_W(4, at) = second;
        at = ADD32(at, 8);
    }
    // The rectangle ends before the column `right` and the row `bottom`.
    void rectangle(int32_t left, int32_t top, int32_t right, int32_t bottom) {
        const auto corner = [](int32_t x, int32_t y) { return (uint32_t(x) & 0x3FF) << 14 | (uint32_t(y) & 0x3FF) << 2; };
        (*this)(fill_rectangle | corner(right, bottom), corner(left, top));
    }
};

// A list of up to `count` commands, already part of the frame.
inline List begin(uint8_t* rdram, const guest::Frame& frame, int count) {
    const gpr list = frame.call(draw_memory_display_list, count);
    command(rdram, run_list, physical(list));
    return {rdram, list};
}
}
