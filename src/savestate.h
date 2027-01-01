#pragma once
#include <cstdint>
#include <filesystem>
#include <vector>
#include "recomp.h"

namespace wdc::state {
struct CheckpointPaths {
    std::filesystem::path slot, automatic_save, automatic_load;
};
// Configure once on the main thread before starting the guest. Requests are
// thread-safe; file I/O and guest access belong to the dispatcher hook.
bool configure(const std::filesystem::path& default_slot);
const CheckpointPaths& startup_paths(); // Main thread, before starting the guest.
void request_save();
void request_load();
// Game dispatcher thread only. Advances after a successful restoration.
uint64_t restore_generation();

// The same in memory, for src/game_replay_director.cpp. Game dispatcher thread only,
// from `between_frames`, which is called before each frame of a scene.
struct Moment {
    uint32_t callback = 0, scene = 0, stack = 0, clock = 0, count = 0;
    uint32_t threads[32]{};
};
// Copies the whole RAM. False when the game's threads are at no place that could come back.
bool capture(uint8_t* rdram, recomp_context* ctx, Moment& moment, std::vector<uint8_t>& image);
// Brings a moment of this same scene back. False leaves the RAM alone; `image` is used up.
bool restore(uint8_t* rdram, recomp_context* ctx, const Moment& moment, std::vector<uint8_t>& image);
inline void (*between_frames)(uint8_t* rdram, recomp_context* ctx) = nullptr;
}
