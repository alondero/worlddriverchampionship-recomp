#pragma once
#include "guest_call.h"

// Positional sound. Drawing the race queues requests, src/game_sound_list.cpp
// maps the queue onto the voices, and src/game_voices.cpp plays them. Fixed USA
// addresses; game thread. Volumes: 0x4000 is full. Pitches: 16.16, and 0x20000
// is the sample's own rate, since the mixer gets half of it.
namespace wdc::sound {
using guest::address;

// A frame's requests: up to 32 of 20 bytes, in one of two banks.
inline constexpr gpr request_count = address(0x8007E834);     // u8
inline constexpr gpr requests = address(0x8007E85C);          // u32, the bank being filled
inline constexpr gpr active_requests = address(0x8007E860);   // u32, this frame's by distance
inline constexpr gpr previous_requests = address(0x8007E864); // u32, the last frame's
inline constexpr int request_bytes = 0x14, max_requests = 32;
inline constexpr int request_source = 0x0, request_scene = 0x4, request_kind = 0x8, request_distance = 0xC, request_next = 0x10;
enum RequestKind {
    CourseSound = 0,                 // the source is a course sound: s16 position at +8 instead
    CarSound = 1, OwnCarSound = 2,   // loops
    CarEvent = 3, OwnCarEvent = 4,   // play once
    OneShot = 5,                     // the same in both ears, wherever the camera is
    ExtraSound = 6,                  // the scene's own car: rolling and echo
    TooFar = 7,                      // dropped
};

// Sources of car sounds, 12 bytes each.
inline constexpr uint32_t car_sources = 0x800B20D0; // 16
inline constexpr uint32_t extra_sources = 0x800B2190; // 4, of ExtraSound requests
inline constexpr gpr extra_count = address(0x8007E838); // u8
inline constexpr int source_bytes = 12, max_car_sources = 16, max_extra_sources = 4;
inline constexpr int source_car = 0x0, source_sound = 0x4, source_volume = 0x6, source_pitch = 0x8;

// Voices: 8, or the upper 4 while the music has channels 0 to 3.
inline constexpr uint32_t voices = 0x800B2280;
inline constexpr gpr voice_count = address(0x8007E850); // u8
inline constexpr int voice_bytes = 0x38, max_voices = 8, voices_beside_music = 4;
inline constexpr int voice_priority = 0x0;              // u8, 1 is the most important
inline constexpr int voice_flags = 0x2, voice_sound = 0x4, voice_volume = 0xA, voice_pitch = 0xC;
inline constexpr int voice_scene = 0x30, voice_source = 0x34;
inline constexpr int free_voice = 6;
inline constexpr uint32_t plays_once = 0x2, claimed = 0x4000;
constexpr gpr voice(int32_t index) { return address(voices + uint32_t(index) * voice_bytes); }

inline constexpr gpr active_scene = address(0x8007E570);
inline constexpr int scene_view = 0x74, scene_camera = 0x2DC, scene_car = 0x2E0; // s32, u32 matrix, u32
inline constexpr int car_position = 0x44, car_old_position = 0x84, camera_position = 0x30, camera_old_position = 0x40;

// Views 0 and 1 are from the car itself.
inline bool drivers_view(const uint8_t* rdram, gpr scene) { return uint32_t(MEM_W(scene_view, scene)) <= 1; }
}
