#pragma once
#include "game_polygons.h"

// What the parts of a car's drawing share: src/game_car_parts.cpp makes a
// car's polygons, src/game_car_faces.cpp their packets and
// src/game_car_order.cpp sorts the cars. Game thread.
namespace wdc::parts {
using guest::address, guest::load_float, guest::store_float;
namespace polygon = wdc::polygon;
using polygon::packet_link, polygon::point_bytes;

// Car record fields. The body's box is in metres along the car's axes.
inline constexpr int model = 0x0;                    // u32
inline constexpr int pose = 0x14, forward = 0x14, left = 0x24, position = 0x44; // float32 matrix and its rows
inline constexpr int box_back = 0x2BC, box_right = 0x2C0, box_front = 0x2C8, box_left = 0x2CC, box_top = 0x2D0; // float32
inline constexpr int brake_light_timer = 0x2E4, braking = 0x2E8; // s32
inline constexpr int wheel_speed = 0x3A0;            // float32; its size picks a blurred picture of the rims
inline constexpr int palettes = 0x400, palette_bytes = 0x20; // six, RGBA16
inline constexpr int light_places = 0x9C8;           // float32[4][3], world: two head lights, two tail lights
inline constexpr int lights_placed = 0x9FC;          // s32, for this frame
inline constexpr int bucket = 0xA00;                 // s32, counted from the farthest
inline constexpr int opacity = 0xB70;                // s32, 0 to 0xFF; a ghost's is 0x88
inline constexpr int surroundings = 0xB7C;           // u32: the reflected picture, then its palette
// The line on screen from the car's leftmost corner to its rightmost: s32 x and
// depth of each, quarter pixels and 1/32 metre.
inline constexpr int left_x = 0xB80, left_depth = 0xB84, right_x = 0xB88, right_depth = 0xB8C;
// Two packet chains, each with its first link and the packet at its end: the
// car, and its brake lights. A chain that ends in its own first link is empty.
inline constexpr int body_chain = 0xB90, body_end = 0xB94, light_chain = 0xB98, light_end = 0xB9C;

// What turns faces into packets. One record, at 800B49D0.
inline constexpr gpr face_job = address(0x800B49D0);
inline constexpr int job_end = 0x08;                 // u32: the last packet so far
inline constexpr int job_lists = 0x0C;               // u32[3]: the display lists a packet runs first; 0 for none
inline constexpr int job_faces = 0x18, job_faces_end = 0x1C; // u32
inline constexpr int job_memory = 0x20;              // u32: packets are taken below it
inline constexpr int job_coordinates = 0x24;         // u32: texture coordinates; only reflections use them
inline constexpr int job_points = 0x28;              // u32: projected points
inline constexpr int job_fog = 0x3C;                 // s32: the fog's alpha, one for the whole car

// What a car takes from the frame's memory beside its faces, at most: a list for
// its reflections and one that no face uses yet, the lists that start its two
// chains, their packets, and four glows. The port keeps this much free before it
// begins a car and after each face, so a car that runs out of memory loses faces
// and still ends its chains.
inline constexpr int car_closing_bytes = 0x20 + 0x40 + 20 * 8 + 12 * 8 + 5 * 0x10 + 4 * 0x20;
}
