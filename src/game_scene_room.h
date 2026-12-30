#pragma once
#include "game_scene_rsp.h"
#include "guest_memory.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_texts.h"
#include <algorithm>

extern "C" void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print

// Room in the first pass's memory, asked before a thing is queued. The pass has
// one block: commands grow up at scene_commands, and matrices, nodes and projected
// points are taken down from scene_data, see src/game_frame_memory.cpp. The ROM
// writes over the commands when the two meet and only prints a complaint. The
// port leaves the whole thing out of the frame instead and prints the same text;
// whatever has room is drawn as in the ROM.
//
// The sizes are upper bounds, in bytes, from the models' counts of points: u32
// and s32 game-owned words, read on the game thread and never kept.
namespace wdc::scene {
inline constexpr int command_bytes = 8, node_bytes = 0x30, reference_bytes = 0x10, model_draw_bytes = 8;
inline constexpr uint32_t job_bytes = command_bytes; // the signal at its end

// Commands that bring `count` items through the RSP, `at_once` at a time: load,
// work, store.
inline uint32_t batch_bytes(uint32_t count, uint32_t at_once) {
    return (count + at_once - 1) / at_once * 3 * command_bytes;
}
inline uint32_t count_at(const uint8_t* rdram, gpr model, int field) {
    if (model == 0) return 0; // a model that a car does without
    const int32_t count = MEM_W(field, model);
    return count > 0 ? std::min(uint32_t(count), 0x100000u) : 0; // more than RAM holds
}
// What model_transform_rigid_points takes for a model. `field` holds the model's address.
inline uint32_t model_bytes(const uint8_t* rdram, gpr field) {
    const uint32_t points = count_at(rdram, AT_W(field), layout::Model::point_count);
    return points * transformed_bytes + batch_bytes(points, points_at_once);
}

// What the rest of the frame needs whatever is drawn: for each of the four
// scenes its set-up and closing node, and in the second pass its table of the
// depth buckets' ends (scene_setup_depth_buckets), which also comes out of this block.
inline uint32_t reserved_bytes(const uint8_t* rdram) {
    using layout::Scene;
    constexpr uint32_t fixed_bytes = 0x200;
    uint32_t bytes = fixed_bytes;
    for (uint32_t i = 0; i < 4; ++i) {
        const gpr scene = guest::address(globals::scenes.address + i * Scene::bytes);
        if (MEM_W(Scene::shown, scene) == 0) continue;
        const float range = guest::load_float(rdram, scene, Scene::draw_range);
        bytes += fixed_bytes + (range > 0.0f ? uint32_t(std::min(range, 8192.0f)) * 3 * 4 + 0x10 : 0);
    }
    return bytes;
}

// Whether a thing of `size()` bytes fits below the memory taken so far.
template <typename Size>
bool fits(uint8_t* rdram, const guest::Frame& frame, Size size) {
#ifdef WDC_ORACLE
    return true; // the ROM never asks, so the oracle compares what follows
#endif
    const uint32_t taken = globals::scene_data(rdram), end = globals::scene_commands(rdram);
    if (taken > end && uint64_t(taken - end) > uint64_t(size()) + reserved_bytes(rdram)) return true;
    frame.call(sdk_rmonPrintf_empty, rom_text::allocating_a_gttodraw_too_far_back);
    return false;
}
}
