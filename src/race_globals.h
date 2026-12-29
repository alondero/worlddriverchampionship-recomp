#pragma once
#include "race_timebase.h"
#include <cstdint>
#include <cstring>

namespace wdc::render::race {
// USA game-owned aligned u32 globals, all within KSEG0's first 8 MiB, read on the game
// thread at a frame's boundary. N64 big-endian words are native u32 in word-swapped
// RDRAM. Callers check guest pointers before they follow them.
inline constexpr uint32_t scene = 0x800923E4;       // Race setup mode ID.
inline constexpr uint32_t callback = 0x8007D848;    // Dispatcher function VA.
inline constexpr uint32_t fade = 0x8007DF44;        // Transition request flag.
inline constexpr uint32_t cars = 0x80080D90;        // Race roster length in cars.
inline constexpr uint32_t divider = timebase::poll_divider;
inline constexpr uint32_t step_hi = timebase::sample_step; // High word of its u64.
inline constexpr uint32_t step_lo = timebase::sample_step + 4;
inline constexpr uint32_t sample = timebase::race_steps;
inline constexpr uint32_t race_callback = 0x8000C560;

inline uint32_t word(const uint8_t* image, uint32_t address) {
    uint32_t value;
    std::memcpy(&value, image + (address - 0x80000000u), sizeof(value));
    return value;
}
inline bool active(const uint8_t* image) {
    return word(image, callback) == race_callback && !word(image, fade);
}
}
