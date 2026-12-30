#include "game_camera.h"
#include "guest_call.h"
#include "guest_memory.h"

extern "C" void draw_memory_triangles(uint8_t*, recomp_context*); // vertex-colour mode -> 64-byte BOSS packet

namespace {
using wdc::guest::address;
constexpr gpr command_cursor = address(0x8007ED84);
constexpr gpr x_shift = address(0x8007FE80), y_shift = address(0x8007FE84); // s32 left shifts
constexpr uint32_t triangle_command = 0x10000000u;
constexpr uint32_t physical = 0x00FFFFFFu;
}

// hud_draw_needle(texture, v0, v1, v2): builds one screen-space gauge-needle
// triangle and links it into the ascending BOSS command stream. A vertex is
// s32 x, y (quarter pixels), u, v. texture+0x14..+0x1C are copied state words.
// Game thread; the packet allocator owns the frame arena bounds.
extern "C" void hud_draw_needle(uint8_t* rdram, recomp_context* ctx) {
    const gpr texture = ctx->r4;
    const gpr vertices[] = {ctx->r5, ctx->r6, ctx->r7};
    wdc_require_guest_range(texture, 0x20, 4);
    for (gpr vertex : vertices) wdc_require_guest_range(vertex, 0x10, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0x18);
    const gpr packet = frame.call(draw_memory_triangles, 1);
    wdc_require_guest_range(packet, 0x40, 4);

    MEM_W(0x0, packet) = triangle_command;
    for (int i = 0; i < 3; ++i) MEM_W(0x4 + i * 4, packet) = MEM_W(0x14 + i * 4, texture);
    const uint32_t shift_x = MEM_W(0, x_shift) & 31, shift_y = MEM_W(0, y_shift) & 31;
    for (int i = 0; i < 3; ++i) {
        const gpr out = ADD32(packet, 0x10 + i * 0x10);
        MEM_H(0x0, out) = uint32_t(MEM_W(0x0, vertices[i])) << shift_x;
        MEM_H(0x2, out) = uint32_t(MEM_W(0x4, vertices[i])) << shift_y;
        MEM_H(0x8, out) = MEM_W(0x8, vertices[i]);
        MEM_H(0xA, out) = MEM_W(0xC, vertices[i]);
        MEM_W(0xC, out) = 0x8000;
    }
    wdc::camera::align_hud_triangle(rdram, packet);

    const gpr command = MEM_W(0, command_cursor);
    wdc_require_guest_range(command, 8, 4);
    MEM_W(0, command_cursor) = int32_t(ADD32(command, 8));
    // Bit 1 of the packet link selects a triangle.
    MEM_W(0x0, command) = (((uint32_t(packet) & physical) + 2) & physical) | triangle_command;
    MEM_W(0x4, command) = triangle_command;
}
