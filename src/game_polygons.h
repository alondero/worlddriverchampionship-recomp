#pragma once
#include "game_frame_list.h"
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_memory.h"
#include <initializer_list>

// The polygons of a scene between the RSP's two passes. The first leaves a
// projected point for each point of a model (src/game_scene_points.cpp). The
// CPU then turns each visible polygon into a packet and links it into the
// bucket of its depth, and the second pass draws the buckets from the farthest
// to the nearest. Game thread; addresses are u32.
namespace wdc::polygon {
using guest::address;

// A model.
inline constexpr int model_polygons = 0x08, model_polygon_count = 0x0C;
inline constexpr int model_textures = 0x10, model_colors = 0x18; // s16 s, t; RGBA
inline constexpr int model_normal_count = 0x24;

// A polygon: a triangle, or two that share the side between corners 0 and 2.
inline constexpr int polygon_bytes = 0x20;
inline constexpr int bias = 0x00;                // s16, buckets it is drawn nearer than it is
inline constexpr int hide = 0x02;                // u16, see hidden_faces
inline constexpr int material = 0x04;            // u8
inline constexpr int corner_point = 0x08;        // s16[4]; the last is negative in a triangle
inline constexpr int fourth_point = corner_point + 3 * 2;
inline constexpr int corner_texture = 0x10;      // s16[4]
inline constexpr int corner_color = 0x18;        // s16[4]; the normal instead in a reflecting model

// A projected point.
inline constexpr int point_bytes = 0x10;
inline constexpr int screen_x = 0x0, screen_y = 0x2; // s16, quarter pixels
inline constexpr int reciprocal = 0x4;               // s32, 2^31 / (depth * perspective scale)
inline constexpr int view_x = 0x8, view_y = 0xA;     // s16, before the division by depth
inline constexpr int outside = 0xC;                  // u8, a bit for each edge of the view it is beyond
inline constexpr int fog_alpha = 0xD;                // u8
inline constexpr int depth = 0xE;                    // s16, 1/32 metre

// The tables of display lists, one entry for each material: u32[3], what each packet_lists takes.
inline constexpr int material_set_ups = 0x0, material_textures = 0x4, material_colors = 0x8;
inline constexpr int material_count = 0xC;           // s32, of each table

// A packet: a link to the next, three display lists that set the material up,
// and the vertices of one triangle or a strip of two. The link's low bits tell
// how much to draw; 0 only runs the lists.
inline constexpr uint32_t packet_link = 0x10000000;
inline constexpr int lists_only = 0, one_triangle = 2, two_triangles = 4;
inline constexpr int packet_next = 0x0;           // u32 link; the head of a bucket is such a link alone
inline constexpr int packet_lists = 0x4, packet_vertices = 0x10;
inline constexpr int vertex_bytes = 0x10, vertex_color = 0x4, vertex_alpha = 0x7, vertex_texture = 0x8, vertex_reciprocal = 0xC;
inline constexpr int vertex_s = 0x8, vertex_t = 0xA; // s16, the halves of vertex_texture
inline constexpr int packet_bytes(int corners) { return packet_vertices + corners * vertex_bytes; }

inline uint32_t link(gpr packet, int kind) { return (uint32_t(packet) ^ (guest::ram | packet_link)) + uint32_t(kind); }

// What is drawn after the scenes, such as the race panel and the pause menu, has
// to fit too. The most seen was 34032 bytes, for the picture behind a pause.
inline constexpr uint32_t after_scenes = 0xC000;
// Bytes of the frame's memory that a scene's packets leave free: that, and the
// bucket heads of the scenes still to come, taken to be as many as this one's.
inline uint32_t kept_free(const uint8_t* rdram) {
    const uint32_t active = globals::active_scene(rdram), heads = uint32_t(globals::bucket_count(rdram)) * 4 + 8;
    uint32_t bytes = after_scenes;
    for (uint32_t scene = globals::scenes.address; scene < globals::scenes.address + 4 * layout::Scene::bytes; scene += layout::Scene::bytes)
        if (scene > active && MEM_W(layout::Scene::shown, address(scene)) != 0) bytes += heads;
    return bytes;
}

// Whether a scene's packet of `bytes` below `packet` leaves enough room above the
// frame's command list, which grows up toward the packets in the same memory.
// The ROM writes first and only complains after a whole model. The port leaves
// out what does not fit, so the list and what lies below it stay intact;
// everything that fits is as in the ROM. Both cursors are u32 addresses, game thread.
inline bool packet_fits(const uint8_t* rdram, gpr packet, int bytes) {
    const uint32_t lowest = uint32_t(ADD32(packet, -bytes)) & ~0xFu, end = globals::frame_commands(rdram);
#ifndef WDC_ORACLE
    return end < lowest && lowest - end > kept_free(rdram);
#else
    const bool fits = end < lowest;
    if (!fits) { // the ROM goes on, so there is nothing to compare
        wdc_oracle_range(0);
        std::abort();
    }
    return fits;
#endif
}

// Puts a packet at the end of a bucket.
inline void append(uint8_t* rdram, gpr tail, gpr packet, int kind) {
    MEM_W(packet_next, AT_W(tail)) = link(packet, kind);
    AT_W(tail) = int32_t(packet);
    MEM_W(packet_next, packet) = packet_link;
}

inline gpr model_of(const uint8_t* rdram, gpr draw) { return AT_W(MEM_W(layout::ModelDraw::model, draw)); }
inline gpr corner_of(const uint8_t* rdram, gpr points, gpr polygon, int corner) {
    return ADD32(points, MEM_H(corner_point + corner * 2, polygon) * point_bytes);
}

// Twice the area of a triangle on screen, in square quarter pixels and
// negative when it faces the viewer. Mirrored views turn that around.
inline int32_t signed_area(const uint8_t* rdram, gpr a, gpr b, gpr c, int32_t mirrored) {
    const auto side = [&](gpr to, int axis) { return uint32_t(MEM_H(axis, to) - MEM_H(axis, a)); };
    return int32_t(side(b, screen_x) * side(c, screen_y) - side(b, screen_y) * side(c, screen_x)) ^ mirrored;
}

// Whether a triangle faces the viewer by its points before the division by
// depth, which are far finer than quarter pixels for a thing in the distance.
// The determinant of the three points has the same sign in a mirrored view. A
// depth of 0 or less, or one that the RSP clamped, tells nothing.
inline bool faces_viewer(const uint8_t* rdram, gpr a, gpr b, gpr c) {
    const auto axis = [&](gpr point, int offset) { return int64_t(MEM_H(offset, point)); };
    for (gpr point : {a, b, c})
        if (axis(point, depth) <= 0 || axis(point, depth) == 0x7FFF) return false;
    const auto minor = [&](int first, int second) {
        return axis(b, first) * axis(c, second) - axis(b, second) * axis(c, first);
    };
    return axis(a, view_x) * minor(view_y, depth) - axis(a, view_y) * minor(view_x, depth) + axis(a, depth) * minor(view_x, view_y) > 0;
}

// What to do with a triangle that the ROM leaves out for being tiny on screen.
// Part of a closed surface counts as its corners lie after rounding: whatever
// the real triangle faces, leaving it out would open a slit between its
// neighbours.
enum class Tiny { LeaveOut, DrawFacing, DrawSurface };
inline Tiny tiny_faces(bool drawn) { return drawn ? Tiny::DrawFacing : Tiny::LeaveOut; }

// Whether to draw a triangle. The ROM draws those whose signed area is below
// `limit`, which leaves out what is turned away and what is tiny on screen. The
// port can draw a tiny one too, unless rounding to quarter pixels left it no
// area to draw (0, or -1 when mirrored).
inline bool shows(const uint8_t* rdram, gpr a, gpr b, gpr c, int32_t mirrored, int32_t limit, Tiny tiny) {
    const int32_t area = signed_area(rdram, a, b, c, mirrored);
    if (area < limit) return true;
    return tiny != Tiny::LeaveOut && area < mirrored && (tiny == Tiny::DrawSurface || faces_viewer(rdram, a, b, c));
}
}
