#include "game_cheats.h"
#include "recomp.h"
#include "guest_call.h"
#include "guest_entries.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>

namespace {
using layout::ChaseCamera, layout::Scene;

constexpr uint32_t race_state = entry::race_run_frame;
constexpr std::array<uint32_t, 2> scenes{globals::scenes.address, globals::second_scene.address};

bool word_range(uint64_t value, uint32_t bytes) {
    const auto address = uint32_t(value);
    // Generated pointers may be zero-extended or MIPS sign-extended.
    if (value != address && value != uint64_t(int64_t(int32_t(address)))) return false;
    return address >= wdc::guest::ram && bytes <= wdc::guest::ram_bytes &&
        address - wdc::guest::ram <= wdc::guest::ram_bytes - bytes && !(address & 3);
}
bool local_scene(uint32_t address) {
    return address == scenes[0] || address == scenes[1];
}
}

// At chase_camera_update entry the game thread samples the session toggle.
// Read the active u32 callback at frame_callback and float32 distance scale at
// camera+8C through word-swapped N64 RDRAM. Only aligned local scene cameras
// in 8 MiB KSEG0 RAM (scenes/second_scene +11C) are eligible in callback race_run_frame.
// On success, supply float32 world-unit distance/height bits to the update's
// host locals. On failure the output slots are unused and the ROM loads its
// authored parameters. The policy keeps no guest pointer or state.
extern "C" int wdc_camera_top_down(uint8_t* rdram, uint64_t address,
                                    uint32_t* distance_bits, uint32_t* height_bits) {
    if (!wdc::cheats::enabled(wdc::cheats::Cheat::TopDown) ||
        !rdram || !word_range(address, ChaseCamera::layout_offset)) return 0;
    const auto camera = uint32_t(address);
    if (!local_scene(camera - Scene::chase_camera) ||
        uint32_t(globals::frame_callback(rdram)) != race_state) return 0;

    const auto scale = std::bit_cast<float>(uint32_t(MEM_W(ChaseCamera::distance_scale, int32_t(camera))));
    const float distance = 13.0f * scale, height = 11.0f * scale;
    if (!(scale > 0.0f) || !std::isfinite(scale) ||
        !std::isfinite(distance) || !std::isfinite(height)) return 0;
    *distance_bits = std::bit_cast<uint32_t>(distance);
    *height_bits = std::bit_cast<uint32_t>(height);
    return 1;
}

// scene_update_cameras (src/game_scene_camera.cpp), each read of its scene's
// s32 +1400 camera mode. Mode 2 is the original trackside keyframes. Only a
// local scene in the race callback is overridden, on the game thread, so the
// guest word and save state keep the native mode. Anything else, and a
// disabled option, preserves the original.
int32_t wdc::cheats::camera_mode(uint8_t* rdram, uint64_t scene, int32_t original) {
    return enabled(Cheat::Cinematic) && rdram && word_range(scene, 4) && local_scene(uint32_t(scene)) &&
        uint32_t(globals::frame_callback(rdram)) == race_state ? layout::trackside : original;
}
