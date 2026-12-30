#include "game_camera.h"
#include "log.h"
#include "game_hud.h"
#include "game_polygons.h"
#include "recomp.h"
#include "guest_memory.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include <algorithm>
#include <atomic>
#include <cmath>

namespace {
constexpr float original_aspect = 4.0f / 3.0f;
constexpr int32_t max_display_dimension = 4096;
constexpr int first_x = wdc::polygon::packet_vertices + wdc::polygon::screen_x, vertex_bytes = wdc::polygon::vertex_bytes;
}

namespace wdc::camera {
namespace { std::atomic<float> scale{1.0f}; }
void set_output_size(int width, int height) {
    if (width > 0 && height > 0)
        scale = std::max(1.0f, float(width) / float(height) / original_aspect);
    else
        scale = 1.0f;
}
float width_scale() { return scale.load(); }
}

// hud_draw_needle (src/game_hud_needle.cpp): packet is a newly built 0x40-byte
// BOSS HUD triangle. Its three x coordinates are signed 16-bit quarter-pixel
// values at +0x10/+0x20/+0x30. Both callers are the gauge needle layouts in
// hud_draw_race. Unlike the dial's RDP rectangles, raw triangles receive RT64's
// horizontal stretch, so undo it about the framebuffer centre before submit,
// adding the same viewport-edge travel as the pinned dial first.
// Game-thread only, before linking the packet; runtime-owned word-swapped
// RDRAM, no retained pointers. The u32 descriptor pointer at display and its
// u32 framebuffer width (+8, pixels) are ROM-owned, updated on display changes.
// Invalid pointers/widths abort before any write. Source vertices, y and UVs
// stay untouched: in H-RES wdc::hud::native_layout() keeps the builder on the
// normal layout, so y is never doubled here. Remove when the guest HUD or
// renderer carries aspect policy.
void wdc::camera::align_hud_triangle(uint8_t* rdram, uint64_t packet) {
    const float scale = width_scale();
    if (scale == 1.0f) return;
    const gpr descriptor = globals::display(rdram);
    wdc_require_guest_range(descriptor, layout::Display::full_width + 4, 4);
    wdc_require_guest_range(packet, wdc::polygon::packet_bytes(3), 4);
    const uint32_t width = uint32_t(MEM_W(layout::Display::full_width, descriptor));
    if (width == 0 || width > max_display_dimension) {
        wdc::log(wdc::LogLevel::Warn, "[wdc] invalid HUD framebuffer width: %u\n", width);
        std::abort();
    }
    const float center = float(width) * 2.0f;
    for (int offset : {first_x, first_x + vertex_bytes, first_x + 2 * vertex_bytes}) {
        const float x = float(MEM_H(offset, packet));
        const float shift = 4.0f * wdc::hud::needle_shift(x / 4.0f, float(width), scale);
        MEM_H(offset, packet) = int16_t(std::lround(center + (x - center + shift) / scale));
    }
}
