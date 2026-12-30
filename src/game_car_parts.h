#pragma once
#include "game_polygons.h"
#include "guest_layouts.h"

// What the parts of a car's drawing share: src/game_car_draw.cpp queues a car,
// src/game_car_parts.cpp makes its polygons, src/game_car_faces.cpp their
// packets and src/game_car_order.cpp sorts the cars. Game thread.
namespace wdc::parts {
using guest::address, guest::load_float, guest::store_float;
namespace polygon = wdc::polygon;
using polygon::packet_link, polygon::point_bytes;

// The content of a car's node: what the first pass leaves for the second.
struct CarDraw {
    static constexpr int car = 0x0;                  // u32
    static constexpr int body = 0x4;                 // u32, ModelDraw
    static constexpr int wheels = 0x8;               // u32, ModelDraw[8]: four rims, then four tires; 0 for none
    static constexpr int shadow = 0xC;               // u32, ModelDraw or 0
    static constexpr int flags = 0x14;               // of the detail level and the scene
    static constexpr int light = 0x18;               // u32 RGBA
    static constexpr int haze = 0x1C;                // u32 RGBA, how strongly the body reflects; 0 not at all
    static constexpr int apparent_size = 0x24;       // float32; no reader known
};

// What turns faces into packets. One record, at car_face_job.
inline constexpr int job_end = 0x08;                 // u32: the last packet so far
inline constexpr int job_lists = 0x0C;               // u32[3]: the display lists a packet runs first; 0 for none
inline constexpr int job_faces = 0x18, job_faces_end = 0x1C; // u32
inline constexpr int job_memory = 0x20;              // u32: packets are taken below it
inline constexpr int job_coordinates = 0x24;         // u32: texture coordinates; only reflections use them
inline constexpr int job_points = 0x28;              // u32: projected points
inline constexpr int job_fog = 0x3C;                 // s32: the fog's alpha, one for the whole car
inline constexpr int job_bytes = 0x40;

// Display lists that a car takes from the frame's memory.
inline constexpr int reflection_list_bytes = 4 * layout::Command::bytes, part_list_bytes = 8 * layout::Command::bytes;

// What a car takes from the frame's memory beside its faces, at most: a list for
// its reflections and one that no face uses yet, the lists that start its two
// chains, their packets, and four glows. The port keeps this much free before it
// begins a car and after each face, so a car that runs out of memory loses faces
// and still ends its chains.
inline constexpr int car_closing_bytes = reflection_list_bytes + part_list_bytes + 20 * 8 + 12 * 8 + 5 * 0x10 + 4 * 0x20;
}
