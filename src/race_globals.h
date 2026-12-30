#pragma once
#include "race_timebase.h"
#include "guest_entries.h"
#include "guest_globals.h"
#include <cstdint>
#include <cstring>

namespace wdc::render::race {
// Aligned u32 variables of the game, read on the game thread at a frame's boundary.
// N64 big-endian words are native u32 in word-swapped RDRAM. Callers check guest
// pointers before they follow them.
inline constexpr uint32_t step_lo = globals::sample_step.address + 4;
inline constexpr uint32_t race_callback = entry::race_run_frame;

inline uint32_t word(const uint8_t* image, uint32_t address) {
    uint32_t value;
    std::memcpy(&value, image + (address - guest::ram), sizeof(value));
    return value;
}
inline bool active(const uint8_t* image) {
    return word(image, globals::frame_callback.address) == race_callback && !word(image, globals::race_leaving.address);
}
}
