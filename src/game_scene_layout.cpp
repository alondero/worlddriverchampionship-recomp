#include "game_visibility.h"
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"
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
using layout::Display, layout::Scene;

// Each player has a scene and a mirror view.
constexpr uint32_t scene_bytes = Scene::bytes;
constexpr gpr first_mirror = address(globals::scenes.address + scene_bytes), second = address(globals::scenes.address + 2 * scene_bytes), second_mirror = address(globals::scenes.address + 3 * scene_bytes);
constexpr int hud_bytes = 0x18;

// HUD layouts, 0x18 bytes: [high resolution].
constexpr uint32_t full_hud[] = {globals::hud_full_low.address, globals::hud_full_high.address}, rows_hud[] = {globals::hud_rows_low.address, globals::hud_rows_high.address},
    letterbox_hud[] = {globals::hud_letterbox_low.address, globals::hud_letterbox_high.address}, columns_hud[] = {globals::hud_columns_low.address, globals::hud_columns_high.address};
}

extern "C" void scene_apply_layout(uint8_t* rdram, recomp_context* ctx) {
    const auto get = [&](gpr global) { return int32_t(AT_W(global)); };
    if (get(globals::requested_display) != 0 && get(globals::scene_layout) == get(globals::next_scene_layout) && get(globals::scene_players) == get(globals::next_scene_players) &&
        get(globals::high_resolution_scenes) == get(globals::next_high_resolution_scenes)) return;
    const wdc::guest::Frame frame(rdram, ctx, 0x80);

    // A smaller display can start at once; a larger one waits for its framebuffers.
    const bool high = get(globals::next_high_resolution_scenes) != 0;
    const int mode = get(globals::next_scene_layout) == 1 ? (high ? 8 : 6) : (high ? 3 : 1);
    const gpr wanted = frame.call(display_descriptor_address, mode);
    wdc_require_guest_range(wanted, Display::full_height + 4, 4);
    const auto pixels = [&](gpr display) { return int32_t(uint32_t(MEM_W(Display::height, display)) * uint32_t(MEM_W(Display::width, display))); };
    const int32_t now = pixels(wanted);
    const gpr display = get(globals::requested_display);
    const int32_t before = display != 0 ? pixels(display) : now;
    if (now == before || (now < before && get(globals::next_frame_buffer_index) == 0) || (before < now && get(globals::next_frame_buffer_index) == 1)) {
        globals::scene_layout(rdram) = get(globals::next_scene_layout);
        globals::scene_players(rdram) = get(globals::next_scene_players);
        globals::high_resolution_scenes(rdram) = get(globals::next_high_resolution_scenes);
        frame.call(display_request_mode, mode);
    }

    const gpr size = get(globals::requested_display);
    wdc_require_guest_range(size, Display::full_height + 4, 4);
    const int32_t width = MEM_W(Display::width, size), height = MEM_W(Display::height, size);
    const int column_gap = int32_t(MEM_W(Display::full_width, size)) > 320 ? 1 : 0, row_gap = int32_t(MEM_W(Display::full_height, size)) > 240 ? 1 : 0;

    const auto place = [&](gpr scene, int32_t left, int32_t top, int32_t wide, int32_t tall) {
        frame.call(scene_place, scene, left, top, wide, tall);
    };
    const auto cameras = [&](gpr scene, float distance, float lens, float drop) {
        frame.call(chase_camera_set_layout_distance_scale, ADD32(scene, Scene::chase_camera), distance);
        frame.call(camera_set_lens_factor, ADD32(scene, Scene::car_camera), lens);
        frame.call(camera_set_lens_factor, ADD32(scene, Scene::chase_camera), lens);
        frame.call(chase_camera_set_layout_offset, ADD32(scene, Scene::chase_camera), 0.0f, 0.0f, drop);
    };
    const auto mirror_lens = [&](float lens) { frame.call(camera_set_lens_factor, ADD32(first_mirror, Scene::car_camera), lens); };
    const auto use_hud = [&](gpr scene, const uint32_t (&table)[2]) {
        frame.call(memory_copy, ADD32(scene, Scene::hud), address(table[get(globals::high_resolution_scenes) != 0]), hud_bytes);
    };

    bool wide = false;
    const int32_t arrangement = get(globals::scene_layout);
    const bool split = get(globals::scene_players) == 2;
    if (arrangement == 3) {
        // A letterboxed main view with a small mirror inside it.
        globals::scene_count(rdram) = 2;
        place(globals::scenes, 0, height >> 2, width, height >> 1);
        cameras(globals::scenes, 1.1f, 0.65f, -0.4f);
        place(first_mirror, width * 3 >> 3, (height >> 2) + 16, width >> 2, width >> 3);
        mirror_lens(0.585f);
        use_hud(globals::scenes, letterbox_hud);
    } else if (arrangement == 1 && split) {
        // Side by side.
        globals::scene_count(rdram) = 4;
        const int32_t half = width >> 1;
        place(globals::scenes, 0, 0, half - 1, height);
        cameras(globals::scenes, 0.9f, 1.0f, 0.0f);
        place(second, half + column_gap, 0, half - column_gap, height);
        cameras(second, 0.9f, 1.0f, 0.0f);
        use_hud(globals::scenes, columns_hud);
        use_hud(second, columns_hud);
    } else if (arrangement == 1) {
        wide = true;
        globals::scene_count(rdram) = 2;
        place(globals::scenes, 0, 0, width, height);
        cameras(globals::scenes, 1.05f, 0.65f, -0.4f);
        place(first_mirror, width * 3 >> 3, 16, width >> 2, width >> ((get(globals::high_resolution_scenes) + 3) & 31));
        mirror_lens(0.585f);
        use_hud(globals::scenes, letterbox_hud);
    } else if (split) {
        // One above the other.
        globals::scene_count(rdram) = 4;
        wide = true;
        const int32_t half = height / 2;
        place(globals::scenes, 0, 0, width, half - 1);
        cameras(globals::scenes, 1.1f, 0.65f, -0.4f);
        place(second, 0, half + row_gap, width, half - row_gap);
        cameras(second, 1.1f, 0.65f, -0.4f);
        use_hud(globals::scenes, rows_hud);
        use_hud(second, rows_hud);
    } else {
        globals::scene_count(rdram) = 2;
        place(globals::scenes, 0, 0, width, height);
        cameras(globals::scenes, 1.0f, 1.0f, 0.0f);
        const int32_t mirror = (width * 13 / 40) & ~7, shift = get(globals::high_resolution_scenes) & 31;
        place(first_mirror, (width - mirror) >> 1, 16 << shift, mirror, width * 7 / 60 << shift);
        mirror_lens(0.9f);
        use_hud(globals::scenes, full_hud);
    }

    if (get(globals::scene_players) == 2) {
        MEM_W(Scene::car_draw_flags, globals::scenes) = wdc::visibility::split_in_full() ? 0 : 0x108;
        MEM_W(Scene::car_draw_flags, second) = MEM_W(Scene::car_draw_flags, globals::scenes);
        frame.call(scene_set_plain_background, globals::scenes, 0);
        frame.call(scene_set_plain_background, second, 0);
    } else {
        MEM_W(Scene::car_draw_flags, globals::scenes) = 0;
        MEM_W(Scene::car_draw_flags, first_mirror) = 0x158;
        frame.call(scene_set_plain_background, globals::scenes, 0);
        frame.call(scene_set_plain_background, first_mirror, 1);
        frame.call(scene_set_draw_range, first_mirror, 128.0f);
    }
    // One player's own scene also shows its mirror.
    const auto pair = [&](gpr scene, gpr mirror) {
        frame.call(scene_set_visible, scene, 1);
        MEM_W(Scene::mirror, scene) = int32_t(mirror);
        frame.call(scene_set_visible, mirror, int(MEM_W(Scene::view_kind, scene) == 0 && get(globals::scene_players) == 1));
    };
    pair(globals::scenes, first_mirror);
    pair(second, second_mirror);
    frame.call(scene_make_mirror, globals::scenes, 0);
    frame.call(scene_make_mirror, first_mirror, 1);
    frame.call(scene_make_mirror, second, 0);
    frame.call(scene_make_mirror, second_mirror, 1);
    frame.call(glow_set_display_size, int(wide));
}
