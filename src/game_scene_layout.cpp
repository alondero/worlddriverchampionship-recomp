#include "guest_call.h"
#include "guest_memory.h"

extern "C" {
void display_descriptor_address(uint8_t*, recomp_context*); // display mode: its descriptor
void display_request_mode(uint8_t*, recomp_context*); // display mode: request
void scene_make_mirror(uint8_t*, recomp_context*); // scene, secondary: build
void scene_place(uint8_t*, recomp_context*); // scene, left, top, width, height
void scene_set_plain_background(uint8_t*, recomp_context*); // scene, plain: a plain background instead of the sky
void scene_set_visible(uint8_t*, recomp_context*); // scene, shown
void scene_set_draw_range(uint8_t*, recomp_context*); // scene, draw range bits
void camera_set_lens_factor(uint8_t*, recomp_context*); // camera, lens bits
void chase_camera_set_layout_offset(uint8_t*, recomp_context*); // camera, float32 bits x, y, z: view offset
void chase_camera_set_layout_distance_scale(uint8_t*, recomp_context*); // camera, distance scale bits
void memory_copy(uint8_t*, recomp_context*); // out, source, bytes: copy
void glow_set_display_size(uint8_t*, recomp_context*); // whether the views are wide
}

// scene_apply_layout(): applies a requested view layout, player count or
// resolution once the display allows it: partitions the framebuffer between
// the main scenes and their mirrors, and sets their cameras. Game thread.
//
// The ROM insets every rectangle by 8 pixels, or 16 on a high-resolution axis,
// for TV overscan. The port draws to the edges, so those margins are gone; the
// gaps between split views are the ROM's.
namespace {
using wdc::guest::address;

constexpr gpr next_display = address(0x8007D758); // descriptor: s32 width, height, logical width, height
constexpr gpr view_count = address(0x8007E574);
constexpr gpr layout = address(0x8007E578), next_layout = address(0x8007E57C);
constexpr gpr players = address(0x8007E580), next_players = address(0x8007E584);
constexpr gpr high_resolution = address(0x8007E5B4), next_high_resolution = address(0x8007E5B8);
constexpr gpr display_settled = address(0x8007EDC0);

// Each player has a scene and a mirror view.
constexpr uint32_t scene_bytes = 0x1418;
constexpr gpr first = address(0x800ABE40), first_mirror = address(0x800ABE40 + scene_bytes),
    second = address(0x800ABE40 + 2 * scene_bytes), second_mirror = address(0x800ABE40 + 3 * scene_bytes);
constexpr int horizon_camera = 0x9C, chase_camera = 0x11C, hud = 0x2C4, hud_bytes = 0x18;

// HUD layouts, 0x18 bytes: [high resolution].
constexpr uint32_t full_hud[] = {0x8007E5BC, 0x8007E5EC}, rows_hud[] = {0x8007E5D4, 0x8007E604},
    letterbox_hud[] = {0x8007E61C, 0x8007E64C}, columns_hud[] = {0x8007E634, 0x8007E664};
}

extern "C" void scene_apply_layout(uint8_t* rdram, recomp_context* ctx) {
    const auto get = [&](gpr global) { return int32_t(MEM_W(0, global)); };
    if (get(next_display) != 0 && get(layout) == get(next_layout) && get(players) == get(next_players) &&
        get(high_resolution) == get(next_high_resolution)) return;
    const wdc::guest::Frame frame(rdram, ctx, 0x80);

    // A smaller display can start at once; a larger one waits for its framebuffers.
    const bool high = get(next_high_resolution) != 0;
    const int mode = get(next_layout) == 1 ? (high ? 8 : 6) : (high ? 3 : 1);
    const gpr wanted = frame.call(display_descriptor_address, mode);
    wdc_require_guest_range(wanted, 0x10, 4);
    const auto pixels = [&](gpr display) { return int32_t(uint32_t(MEM_W(4, display)) * uint32_t(MEM_W(0, display))); };
    const int32_t now = pixels(wanted);
    const gpr display = get(next_display);
    const int32_t before = display != 0 ? pixels(display) : now;
    if (now == before || (now < before && get(display_settled) == 0) || (before < now && get(display_settled) == 1)) {
        MEM_W(0, layout) = get(next_layout);
        MEM_W(0, players) = get(next_players);
        MEM_W(0, high_resolution) = get(next_high_resolution);
        frame.call(display_request_mode, mode);
    }

    const gpr size = get(next_display);
    wdc_require_guest_range(size, 0x10, 4);
    const int32_t width = MEM_W(0, size), height = MEM_W(4, size);
    const int column_gap = int32_t(MEM_W(8, size)) > 320 ? 1 : 0, row_gap = int32_t(MEM_W(0xC, size)) > 240 ? 1 : 0;

    const auto place = [&](gpr scene, int32_t left, int32_t top, int32_t wide, int32_t tall) {
        frame.call(scene_place, scene, left, top, wide, tall);
    };
    const auto cameras = [&](gpr scene, float distance, float lens, float drop) {
        frame.call(chase_camera_set_layout_distance_scale, ADD32(scene, chase_camera), distance);
        frame.call(camera_set_lens_factor, ADD32(scene, horizon_camera), lens);
        frame.call(camera_set_lens_factor, ADD32(scene, chase_camera), lens);
        frame.call(chase_camera_set_layout_offset, ADD32(scene, chase_camera), 0.0f, 0.0f, drop);
    };
    const auto mirror_lens = [&](float lens) { frame.call(camera_set_lens_factor, ADD32(first_mirror, horizon_camera), lens); };
    const auto use_hud = [&](gpr scene, const uint32_t (&table)[2]) {
        frame.call(memory_copy, ADD32(scene, hud), address(table[get(high_resolution) != 0]), hud_bytes);
    };

    bool wide = false;
    const int32_t arrangement = get(layout);
    const bool split = get(players) == 2;
    if (arrangement == 3) {
        // A letterboxed main view with a small mirror inside it.
        MEM_W(0, view_count) = 2;
        place(first, 0, height >> 2, width, height >> 1);
        cameras(first, 1.1f, 0.65f, -0.4f);
        place(first_mirror, width * 3 >> 3, (height >> 2) + 16, width >> 2, width >> 3);
        mirror_lens(0.585f);
        use_hud(first, letterbox_hud);
    } else if (arrangement == 1 && split) {
        // Side by side.
        MEM_W(0, view_count) = 4;
        const int32_t half = width >> 1;
        place(first, 0, 0, half - 1, height);
        cameras(first, 0.9f, 1.0f, 0.0f);
        place(second, half + column_gap, 0, half - column_gap, height);
        cameras(second, 0.9f, 1.0f, 0.0f);
        use_hud(first, columns_hud);
        use_hud(second, columns_hud);
    } else if (arrangement == 1) {
        wide = true;
        MEM_W(0, view_count) = 2;
        place(first, 0, 0, width, height);
        cameras(first, 1.05f, 0.65f, -0.4f);
        place(first_mirror, width * 3 >> 3, 16, width >> 2, width >> ((get(high_resolution) + 3) & 31));
        mirror_lens(0.585f);
        use_hud(first, letterbox_hud);
    } else if (split) {
        // One above the other.
        MEM_W(0, view_count) = 4;
        wide = true;
        const int32_t half = height / 2;
        place(first, 0, 0, width, half - 1);
        cameras(first, 1.1f, 0.65f, -0.4f);
        place(second, 0, half + row_gap, width, half - row_gap);
        cameras(second, 1.1f, 0.65f, -0.4f);
        use_hud(first, rows_hud);
        use_hud(second, rows_hud);
    } else {
        MEM_W(0, view_count) = 2;
        place(first, 0, 0, width, height);
        cameras(first, 1.0f, 1.0f, 0.0f);
        const int32_t mirror = (width * 13 / 40) & ~7, shift = get(high_resolution) & 31;
        place(first_mirror, (width - mirror) >> 1, 16 << shift, mirror, width * 7 / 60 << shift);
        mirror_lens(0.9f);
        use_hud(first, full_hud);
    }

    if (get(players) == 2) {
        MEM_W(0x70, first) = 0x108;
        MEM_W(0x70, second) = MEM_W(0x70, first);
        frame.call(scene_set_plain_background, first, 0);
        frame.call(scene_set_plain_background, second, 0);
    } else {
        MEM_W(0x70, first) = 0;
        MEM_W(0x70, first_mirror) = 0x158;
        frame.call(scene_set_plain_background, first, 0);
        frame.call(scene_set_plain_background, first_mirror, 1);
        frame.call(scene_set_draw_range, first_mirror, 128.0f);
    }
    // One player's own scene also shows its mirror.
    const auto pair = [&](gpr scene, gpr mirror) {
        frame.call(scene_set_visible, scene, 1);
        MEM_W(0x88, scene) = int32_t(mirror);
        frame.call(scene_set_visible, mirror, int(MEM_W(0x74, scene) == 0 && get(players) == 1));
    };
    pair(first, first_mirror);
    pair(second, second_mirror);
    frame.call(scene_make_mirror, first, 0);
    frame.call(scene_make_mirror, first_mirror, 1);
    frame.call(scene_make_mirror, second, 0);
    frame.call(scene_make_mirror, second_mirror, 1);
    frame.call(glow_set_display_size, int(wide));
}
