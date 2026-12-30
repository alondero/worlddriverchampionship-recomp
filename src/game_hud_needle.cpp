#include "game_camera.h"
#include "game_polygons.h"
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_memory.h"

extern "C" void draw_memory_triangles(uint8_t*, recomp_context*); // vertex-colour mode -> 64-byte BOSS packet

namespace {
using layout::Command;
namespace polygon = wdc::polygon;

constexpr int sheet_lists = 0x14; // of a sprite sheet, u32[3]: its display lists, see src/game_hud_sprites.cpp
constexpr int given_x = 0x0, given_y = 0x4, given_s = 0x8, given_t = 0xC, given_bytes = 0x10; // s32, a vertex as the caller has it
constexpr uint32_t triangle_command = 0x10000000u;
constexpr uint32_t physical = 0x00FFFFFFu;
}

// hud_draw_needle(texture, v0, v1, v2): builds one screen-space gauge-needle
// triangle and links it into the ascending BOSS command stream. A vertex is
// s32 x, y (quarter pixels), s, t. The texture is a sprite sheet, whose three lists the packet takes.
// Game thread; the packet allocator owns the frame arena bounds.
extern "C" void hud_draw_needle(uint8_t* rdram, recomp_context* ctx) {
    const gpr texture = ctx->r4;
    const gpr vertices[] = {ctx->r5, ctx->r6, ctx->r7};
    wdc_require_guest_range(texture, 0x20, 4);
    for (gpr vertex : vertices) wdc_require_guest_range(vertex, given_bytes, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0x18);
    const gpr packet = frame.call(draw_memory_triangles, 1);
    wdc_require_guest_range(packet, 0x40, 4);

    MEM_W(polygon::packet_next, packet) = triangle_command;
    for (int i = 0; i < 3; ++i) MEM_W(polygon::packet_lists + i * 4, packet) = MEM_W(sheet_lists + i * 4, texture);
    const uint32_t shift_x = globals::overlay_x_shift(rdram) & 31, shift_y = globals::overlay_y_shift(rdram) & 31;
    for (int i = 0; i < 3; ++i) {
        const gpr out = ADD32(packet, polygon::packet_vertices + i * polygon::vertex_bytes);
        MEM_H(polygon::screen_x, out) = uint32_t(MEM_W(given_x, vertices[i])) << shift_x;
        MEM_H(polygon::screen_y, out) = uint32_t(MEM_W(given_y, vertices[i])) << shift_y;
        MEM_H(polygon::vertex_s, out) = MEM_W(given_s, vertices[i]);
        MEM_H(polygon::vertex_t, out) = MEM_W(given_t, vertices[i]);
        MEM_W(polygon::vertex_reciprocal, out) = 0x8000;
    }
    wdc::camera::align_hud_triangle(rdram, packet);

    const gpr command = globals::frame_commands(rdram);
    wdc_require_guest_range(command, Command::bytes, 4);
    globals::frame_commands(rdram) = int32_t(ADD32(command, Command::bytes));
    // Bit 1 of the packet link selects a triangle.
    MEM_W(Command::first, command) = (((uint32_t(packet) & physical) + 2) & physical) | triangle_command;
    MEM_W(Command::second, command) = triangle_command;
}
