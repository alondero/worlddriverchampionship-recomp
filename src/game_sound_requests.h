#pragma once
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"

// Positional sound. Drawing the race queues requests, src/game_sound_list.cpp
// maps the queue onto the voices, and src/game_voices.cpp plays them. Fixed USA
// addresses; game thread. Volumes: 0x4000 is full. Pitches: 16.16, and 0x20000
// is the sample's own rate, since the mixer gets half of it.
namespace wdc::sound {
using guest::address;

// A frame's requests, up to 32 in one of two banks.
inline constexpr int max_requests = 32;
struct Request {
    static constexpr int source = 0x0;      // u32, CarSource or CourseSource
    static constexpr int scene = 0x4;       // u32
    static constexpr int kind = 0x8;        // u16, RequestKind
    static constexpr int distance = 0xC;    // float32 metres, what the list is ordered by
    static constexpr int next = 0x10;       // u32, in the list, 0 at its end
    static constexpr int bytes = 0x14;
};
enum RequestKind {
    CourseSound = 0,                 // the source is a CourseSource
    CarSound = 1, OwnCarSound = 2,   // loops
    CarEvent = 3, OwnCarEvent = 4,   // play once
    OneShot = 5,                     // the same in both ears, wherever the camera is
    ExtraSound = 6,                  // the scene's own car: rolling and echo
    TooFar = 7,                      // dropped
};

// What a car, or the game itself, wants to be heard.
inline constexpr int max_car_sources = 16, max_extra_sources = 4;
struct CarSource {
    static constexpr int car = 0x0;         // u32, 0 when this frame has not requested it
    static constexpr int sound = 0x4;       // s16, -1 for a free source
    static constexpr int volume = 0x6;      // u16
    static constexpr int pitch = 0x8;       // u32
    static constexpr int bytes = 0xC;
};
// The indices of a car's own two, s16 fields of it; -1 none.
inline constexpr int engine_source = layout::Car::playing_sources, event_source = engine_source + 2;

// A sound that belongs to a place on the course, from the track data.
struct CourseSource {
    static constexpr int sound = 0x0, flags = 0x1; // u8
    static constexpr int volume = 0x2;      // u16
    static constexpr int interval = 0x6;    // u16, frames between two plays; 0 loops
    static constexpr int position = 0x8;    // float32[3]
    static constexpr int bytes = 0x14;
};

// How many frames a CourseSource with an interval has waited, 16 at sound_waits.
struct Wait {
    static constexpr int source = 0x0;      // u32, 0 for a free one
    static constexpr int frames = 0x4;      // u16
    static constexpr int bytes = 0x8;
};

// Voices: 8, or the upper 4 while the music has channels 0 to 3.
inline constexpr int max_voices = 8, voices_beside_music = 4;
struct Voice {
    static constexpr int priority = 0x00;   // u8, 1 is the most important
    static constexpr int channel = 0x01;    // u8, of the mixer
    static constexpr int flags = 0x02;      // u16
    static constexpr int sound = 0x04;      // s16
    static constexpr int left = 0x06, right = 0x08; // u16, volumes for the mixer
    static constexpr int volume = 0x0A;     // u16, at the source
    static constexpr int pitch = 0x0C, heard_pitch = 0x10; // u32, the second with Doppler
    static constexpr int distance = 0x14;   // float32, squared
    static constexpr int position = 0x18, old_position = 0x24; // float32[3], now and a frame ago
    static constexpr int scene = 0x30, source = 0x34; // u32, from the request
    static constexpr int bytes = 0x38;
};
inline constexpr int free_voice = 6; // as a priority
inline constexpr uint32_t plays_once = 0x2, claimed = 0x4000; // flags
constexpr gpr voice(int32_t index) { return address(globals::sound_voices.address + uint32_t(index) * Voice::bytes); }

// Views 0 and 1 are from the car itself.
inline bool drivers_view(const uint8_t* rdram, gpr scene) { return uint32_t(MEM_W(layout::Scene::view_kind, scene)) <= 1; }
}
