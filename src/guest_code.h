#pragma once
#include "guest_call.h"
#include <cstdint>

// Addresses inside the ROM's functions. Only the runtime's reports and
// translated callers see them; functions themselves are in guest_entries.h.
namespace code {

// The break instructions that stop a division by zero, for do_break.
inline constexpr uint32_t
    blend_without_stride = 0x800249E0, blend_without_strip = 0x80024A90, // frame_motion_blur's
    guard_band_right = 0x80026104, guard_band_left = 0x80026154,         // polygon_set_guard_band's
    guard_band_top = 0x800261A0, guard_band_bottom = 0x800261E4,
    cut_left_right = 0x8002695C, cut_top_bottom = 0x80026B7C,            // polygon_cut_edge_*'s
    music_pitch = 0x80040E34,                                            // music_channel_set_pitch_from_period's
    mix_first_step = 0x800431B0, mix_next_step = 0x80043230,             // audio_retire_buffer_and_mix's
    ull_rem = 0x80071990, ull_div = 0x800719CC, ll_div = 0x80071A74, ll_mod = 0x80071B64, // of the SDK
    ldiv = 0x8007C634;
// And those that stop the one quotient that does not fit, the least number / -1.
inline constexpr uint32_t ll_div_overflow = 0x80071A90, ll_mod_overflow = 0x80071B80, ldiv_overflow = 0x8007C64C;

// Where these functions return to from the square root they call; it stays in ra.
inline constexpr uint32_t length3_after_root = 0x80019FF0, distance3_after_root = 0x8001A268,
    distance2_after_root = 0x8001A5A8, length2_after_root = 0x8001A5E8;

// The upper half of a variable's address, which the ROM's function leaves in at.
inline constexpr gpr variables_upper_half = wdc::guest::address(0x80080000);

}
