#include "game_car.h"
#include "game_polygons.h"
#include "guest_memory.h"
#include "race_display.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include <algorithm>
#include <unordered_map>

extern "C" {
void cartridge_unpacked_size(uint8_t*, recomp_context*); // packed file: how many bytes it unpacks to
void cartridge_unpack_file(uint8_t*, recomp_context*); // out, packed file, 0: unpacks a file
void matrix_transform_point(uint8_t*, recomp_context*); // out, point, matrix: turns and moves a point
void vec3_subtract(uint8_t*, recomp_context*); // out, vector, vector: difference
void vec3_add_scaled(uint8_t*, recomp_context*); // out, a, b, factor: a + b * factor
void vec3_dot(uint8_t*, recomp_context*); // a, b: dot product, f0
void vec3_normalize_in_place(uint8_t*, recomp_context*); // vector: normalize
void packet_append_lists_at_tail(uint8_t*, recomp_context*); // chain's end, three display lists: a packet at the end
void glow_project_point(uint8_t*, recomp_context*); // out, position: screen place and depth; whether in view
void glow_place(uint8_t*, recomp_context*); // glow, chain's end, world position: places and measures it
void glow_reset(uint8_t*, recomp_context*); // glow, scene, sprites, textures: resets a glow
void glow_set_size_and_strength(uint8_t*, recomp_context*); // glow, sizes and strengths by depth
void draw_memory_display_list(uint8_t*, recomp_context*); // command count: arena display list
void draw_memory_quads(uint8_t*, recomp_context*); // count: arena packets of 0x50 bytes
void heap_allocate(uint8_t*, recomp_context*); // bytes: allocate
}

// The glows of the sun and of car lights. A glow must fade when something in
// front hides its light, and the game has no depth buffer to ask. So it marks the
// place of the light with a small square whose pixels have their lowest bit
// clear, drawn in depth order with the rest. Two frames later it counts how many
// of those pixels are still in the picture. At a display's rate a picture has
// been shown when the next is drawn, so it counts in the last one, and only 30
// times a second, and only with a mark in it, does the picture come back to RDRAM to
// be counted. Game thread.
namespace {
using namespace wdc::guest;
using layout::Camera, layout::Car, layout::Command, layout::Display, layout::Matrix, layout::Scene, layout::Vec3, layout::Viewport, layout::Weather;
namespace polygon = wdc::polygon; // a packet's fields

// A glow: 0x7C bytes.
constexpr int sprites = 0x00;                        // u32
constexpr int sprite_count = 0x04;                   // s32
constexpr int glow_textures = 0x08, scene = 0x0C;    // u32
// Where the light was two frames ago, one ago and is now: s32, quarter pixels.
constexpr int oldest_x = 0x10, oldest_y = 0x14, older_x = 0x18, older_y = 0x1C, screen_x = 0x20, screen_y = 0x24;
constexpr int next_newer = 0x8;                      // from a place to the one a frame later
constexpr int projected = 0x28, depth = projected + Vec3::z; // float32[3] x, y, depth; its last
constexpr int far_away = 0x34;                       // s32: the light is a direction, not a place
struct Range { int near, near_depth, far, far_depth; }; // float32 each; by depth in between
constexpr Range size_range{0x38, 0x3C, 0x40, 0x44}, strength_range{0x48, 0x4C, 0x50, 0x54};
constexpr int brightness = 0x58, strength = 0x5C, scale = 0x60, size = 0x64; // float32
constexpr int mark = 0x6C, waiting_mark = 0x70;      // u32: the square's display list
constexpr int glow_bytes = 0x7C, cars = 8, car_lights = 4;

// A sprite of a glow: 16 bytes. The table ends with size 0.
constexpr int sprite_size = 0x0;                     // s16, 1/256
constexpr int sprite_place = 0x2;                    // s16, 1/256 of the way from the view's middle to the light
constexpr int sprite_texture = 0x4;                  // s32
constexpr int sprite_color = 0x8, sprite_edge = 0xC; // u32 RGBA; the edge's alpha is 0
constexpr int sprite_bytes = 0x10;

constexpr int texture_count = 6, texture_file_bytes = 8; // ROM start and end
constexpr int size_down = 0x4;                       // of glow_screen_scale, after the size across

// The square: 4 by 4 pixels without its corners.
constexpr int square = 4, square_bits = 0x6FF6, ignored_pixels = 5;

float by_depth(uint8_t* rdram, gpr glow, const Range& range) {
    const float at = load_float(rdram, glow, depth), far_depth = load_float(rdram, glow, range.far_depth);
    if (far_depth < at) return load_float(rdram, glow, range.far);
    const float near_depth = load_float(rdram, glow, range.near_depth), near = load_float(rdram, glow, range.near);
    if (at < near_depth) return near;
    return (load_float(rdram, glow, range.far) - near) * ((at - near_depth) / (far_depth - near_depth)) + near;
}

// How many pixels still show of the square in the shown picture, 0 to 12. `x_field`
// and `y_field` are where it was then.
int pixels_shown(uint8_t* rdram, gpr glow, int x_field, int y_field) {
    const gpr view = MEM_W(scene, glow);
    const auto of_view = [&](int field) { return int32_t(MEM_W(field, view)); };
    const int32_t x = (int32_t(MEM_W(x_field, glow)) >> 2) - square / 2, y = (int32_t(MEM_W(y_field, glow)) >> 2) - square / 2;
    const int32_t first_x = std::max(x, of_view(Scene::left)), end_x = std::min(x + square, of_view(Scene::left) + of_view(Scene::width));
    const int32_t first_y = std::max(y, of_view(Scene::top)), end_y = std::min(y + square, of_view(Scene::top) + of_view(Scene::height));
    const int32_t pixels = MEM_W(Display::line_pixels, globals::display(rdram));
    int shown = 0, bits = square_bits; // the shape does not move along when the view cuts its start off
    for (int32_t line = first_y; line < end_y; ++line) {
        const gpr row = ADD32(globals::shown_frame_buffer(rdram), uint32_t(line) * uint32_t(pixels) * 2);
        for (int32_t column = first_x; column < end_x; ++column, bits >>= 1)
            if ((bits & 1) && !(AT_HU(ADD32(row, column * 2)) & 1)) ++shown;
    }
    return shown;
}

// The same, in a picture drawn at a display's rate: the count of the last one
// that was read back, or none if no light was marked when it was time to look.
// The counts are for the picture only, never for the race.
int pixels_last_seen(uint8_t* rdram, gpr glow) {
    static std::unordered_map<uint32_t, int> counts; // by glow; as many as the scenes have
    int& count = counts[uint32_t(glow)];
    using Last = wdc::render::PictureReadback::Last;
    const Last last = wdc::race_display::last_picture();
    if (last != Last::kept) count = last == Last::read ? pixels_shown(rdram, glow, older_x, older_y) : 0;
    return count;
}

void age_positions(uint8_t* rdram, gpr glow) {
    for (int field : {oldest_x, oldest_y, older_x, older_y}) MEM_W(field, glow) = MEM_W(field + next_newer, glow);
}

// The sprites, in a row through the view's middle and the light.
void draw_sprites(uint8_t* rdram, const Frame& frame, gpr glow, int32_t alpha) {
    // An empty link in the command stream; the packets go behind it.
    gpr link = globals::frame_commands(rdram);
    globals::frame_commands(rdram) = int32_t(ADD32(link, Command::bytes));
    MEM_W(Command::second, link) = 0x10000000;
    MEM_W(Command::first, link) = 0x10000000;

    const float whole = load_float(rdram, glow, size);
    const int32_t half_height = TRUNC_W_S(load_float(rdram, globals::glow_screen_scale, size_down) * whole);
    const int32_t half_width = TRUNC_W_S(globals::glow_screen_scale(rdram) * whole);
    // The view's left and top count twice too much here. Only the sun has
    // sprites away from the light, and its view starts at 0, 0.
    const gpr view = MEM_W(scene, glow);
    const int32_t middle_x = (MEM_W(Scene::left, view) * 4 + MEM_W(Scene::width, view)) * 2;
    const int32_t middle_y = (MEM_W(Scene::top, view) * 4 + MEM_W(Scene::height, view)) * 2;
    const int32_t to_light_x = MEM_W(screen_x, glow) - middle_x, to_light_y = MEM_W(screen_y, glow) - middle_y;

    gpr packet = frame.call(draw_memory_quads, int32_t(MEM_W(sprite_count, glow)));
    gpr list = frame.call(draw_memory_display_list, uint32_t(MEM_W(sprite_count, glow)) * 8);
    const auto add = [&](uint32_t first, uint32_t second) {
        MEM_W(Command::first, list) = first;
        MEM_W(Command::second, list) = second;
        list = ADD32(list, Command::bytes);
    };
    int32_t loaded = -1;
    const auto sprite = [&](int i) { return gpr(ADD32(MEM_W(sprites, glow), i * sprite_bytes)); };
    for (int i = 0; MEM_H(sprite_size, sprite(i)) != 0; ++i) {
        MEM_W(polygon::packet_next, packet) = MEM_W(polygon::packet_next, link);
        MEM_W(polygon::packet_next, link) = uint32_t(packet) + 0x90000004; // two triangles
        link = packet;

        const int32_t own_size = MEM_H(sprite_size, sprite(i)), place = MEM_H(sprite_place, sprite(i));
        const int32_t half_x = (half_width * own_size) >> 8, half_y = (half_height * own_size) >> 8;
        const int32_t x = ((place * to_light_x) >> 8) + middle_x - half_x, y = ((place * to_light_y) >> 8) + middle_y - half_y;
        constexpr uint32_t texels = 32 << 5;
        for (int corner = 0; corner < 4; ++corner) {
            const bool on_right = corner & 1, at_bottom = corner & 2;
            const gpr vertex = ADD32(packet, polygon::packet_vertices + corner * polygon::vertex_bytes);
            MEM_H(polygon::screen_x, vertex) = on_right ? x + half_x * 2 : x;
            MEM_H(polygon::screen_y, vertex) = at_bottom ? y + half_y * 2 : y;
            MEM_W(polygon::vertex_texture, vertex) = (on_right ? texels << 16 : 0) | (at_bottom ? 0 : texels);
            MEM_W(polygon::vertex_reciprocal, vertex) = 0xF000;
        }
        MEM_W(polygon::packet_lists, packet) = int32_t(globals::glow_sprite_setup);
        MEM_W(polygon::packet_lists + 1 * 4, packet) = int32_t(list);
        MEM_W(polygon::packet_lists + 2 * 4, packet) = 0;
        packet = ADD32(packet, polygon::packet_bytes(4));

        const uint32_t color = MEM_W(sprite_color, sprite(i));
        add(0xFA001700, (color & ~0xFFu) | (color & 0xFF) * uint32_t(alpha) >> 8);
        add(0xE7000000, 0);
        add(0xFB000000, MEM_W(sprite_edge, sprite(i)));
        if (const int32_t wanted = MEM_W(sprite_texture, sprite(i)); wanted != loaded) {
            loaded = wanted;
            add(0xFD100000, AT_W(ADD32(MEM_W(glow_textures, glow), wanted * 4)));
            add(0xE6000000, 0);
            add(0xF3000000, 0x077FF000);
        }
        add(0xDF000000, 0);
    }
}
}

// glow_project_point(out, position): where a place relative to the camera is on
// the screen. Out: float32 x and y in quarter pixels, within 8192, and depth.
// Returns whether it is in front of the camera and inside the view.
extern "C" void glow_project_point(uint8_t* rdram, recomp_context* ctx) {
    constexpr float smallest_depth = 1e-6f, farthest = 8192.0f;
    const gpr out = ctx->r4, place = ctx->r5;
    const float x = load_float(rdram, place, Vec3::x), y = load_float(rdram, place, Vec3::y), z = load_float(rdram, place, Vec3::z);
    const auto axis = [&](int column) {
        const auto entry = [&](int row) { return load_float(rdram, globals::view_projection_matrix, row * Matrix::row_bytes + column * 4); };
        return entry(3) + (x * entry(0) + y * entry(1) + z * entry(2));
    };
    float away = axis(3);
    if (-smallest_depth < away && away < smallest_depth) away = away < 0.0f ? -smallest_depth : smallest_depth;
    store_float(rdram, out, Vec3::z, away);
    const float inverse = 1.0f / away;
    const float across = axis(0) * inverse, up = axis(1) * inverse;
    const bool in_view = !(inverse < 0.0f || up < -1.0f || across < -1.0f || up > 1.0f || across > 1.0f);
    const auto on_screen = [&](float value, int center, int scale) {
        const gpr view = globals::viewport(rdram);
        const float at = float(MEM_H(center, view)) + value * float(MEM_H(scale, view));
        return at > farthest ? farthest : at < -farthest ? -farthest : at;
    };
    const float screen_across = on_screen(across, Viewport::center_x, Viewport::scale_x),
        screen_down = on_screen(up, Viewport::center_y, Viewport::scale_y);
    store_float(rdram, out, Vec3::x, screen_across);
    store_float(rdram, out, Vec3::y, screen_down);
    ctx->r2 = in_view;
}

// glow_place(glow, chain's end, position): places a glow and works out its
// size and strength by depth. When its light is in view and strong enough, puts
// the square that marks it on a chain of packets. `position` is a world place,
// or a direction for a glow that is far away.
extern "C" void glow_place(uint8_t* rdram, recomp_context* ctx) {
    constexpr float too_weak = 1.0f / 32;
    const gpr glow = ctx->r4, chain = ctx->r5, place = ctx->r6;
    wdc_require_guest_range(glow, glow_bytes, 4);
    const Frame frame(rdram, ctx, 0x60);
    if (globals::glow_enabled(rdram) == 0 || load_float(rdram, glow, brightness) == 0.0f) return;

    bool in_view;
    if (MEM_W(far_away, glow) != 0) {
        in_view = frame.call(glow_project_point, ADD32(glow, projected), place) != 0;
    } else {
        const gpr from_camera = frame.local(0x50);
        frame.call(vec3_subtract, from_camera, place, ADD32(globals::scene_camera(rdram), Camera::position));
        in_view = frame.call(glow_project_point, ADD32(glow, projected), from_camera) != 0;
    }
    MEM_W(screen_x, glow) = TRUNC_W_S(load_float(rdram, glow, projected + Vec3::x));
    MEM_W(screen_y, glow) = TRUNC_W_S(load_float(rdram, glow, projected + Vec3::y));
    store_float(rdram, glow, size, by_depth(rdram, glow, size_range) * load_float(rdram, glow, scale));
    store_float(rdram, glow, strength, by_depth(rdram, glow, strength_range) * load_float(rdram, glow, brightness));

    MEM_W(waiting_mark, glow) = 0;
    if (!in_view || !(load_float(rdram, glow, strength) > too_weak)) {
        MEM_W(mark, glow) = 0;
        return;
    }
    const gpr list = frame.call(draw_memory_display_list, 2);
    MEM_W(waiting_mark, glow) = int32_t(list);
    MEM_W(mark, glow) = int32_t(list);
    wdc::race_display::light_marked();
    frame.call(packet_append_lists_at_tail, chain, globals::glow_mark_setup, list, 0);
    const int32_t x = (int32_t(MEM_W(screen_x, glow)) >> 2) - square / 2, y = (int32_t(MEM_W(screen_y, glow)) >> 2) - square / 2;
    const auto corner = [](int32_t across, int32_t down) { return uint32_t(across & 0x3FF) << 14 | uint32_t(down & 0x3FF) << 2; };
    MEM_W(Command::second, list) = corner(x, y);
    MEM_W(Command::first, list) = 0xF6000000 | corner(x + square, y + square);
    MEM_W(Command::bytes + Command::first, list) = 0xDF000000;
    MEM_W(Command::bytes + Command::second, list) = 0;
}

// car_light_glows(car): the glows of its lights in the active scene, when the
// weather has lights and the scene is no mirror. Two head lights, and two tail
// lights while it brakes. The brighter, the more the lights face the camera.
extern "C" void car_light_glows(uint8_t* rdram, recomp_context* ctx) {
    constexpr int head_lights = 0x5C, tail_lights = 0x44; // of the model: float32[2][3], car axes
    constexpr int second_left = Vec3::bytes + Vec3::y;    // the second light's distance from the middle
    const gpr car = ctx->r4;
    const Frame frame(rdram, ctx, 0x60);
    const gpr view = globals::active_scene(rdram);
    if (MEM_W(Scene::secondary, view) != 0 || !(MEM_W(Weather::flags, globals::weather(rdram)) & layout::has_lamps)) return;
    const int32_t number = (int32_t(car) - int32_t(globals::cars.address)) / int32_t(wdc::car::car_bytes);
    const gpr glows = ADD32(view, Scene::car_glows + number * car_lights * glow_bytes);
    const auto brakes = [&] { return MEM_W(Car::braking, car) != 0 || MEM_W(Car::brake_light_timer, car) != 0; };
    const auto place = [&](int i) { return gpr(ADD32(car, Car::light_places + i * Vec3::bytes)); };

    // Both lights of a pair are the same distance from the middle.
    const auto place_pair = [&](int first, int in_model) {
        const gpr own = MEM_W(Car::model, car);
        frame.call(matrix_transform_point, place(first), ADD32(own, in_model), ADD32(car, Car::forward));
        frame.call(vec3_add_scaled, place(first + 1), place(first), ADD32(car, Car::left),
            2.0f * load_float(rdram, MEM_W(Car::model, car), in_model + second_left));
    };
    if (MEM_W(Car::drawn_this_frame, car) == 0) {
        place_pair(0, head_lights);
        if (brakes()) place_pair(2, tail_lights);
    }

    const gpr sight = frame.local(0x4C);
    frame.call(vec3_subtract, sight, ADD32(car, Car::position), ADD32(globals::scene_camera(rdram), Camera::position));
    frame.call(vec3_normalize_in_place, sight);
    const float away = frame.call_float(vec3_dot, ADD32(car, Car::forward), sight);
    for (int i = 0; i < 4; ++i) {
        const float facing = i < 2 ? (away < 0.0f ? -away : 0.0f) : (away < 0.0f ? 0.0f : away);
        store_float(rdram, glows, i * glow_bytes + brightness, facing);
    }
    for (int i = brakes() ? 3 : 1; i >= 0; --i)
        frame.call(glow_place, ADD32(glows, i * glow_bytes), ADD32(car, Car::body_end), place(i));
}

// glow_set_display_size(wide): the size of glows on the display the next frame uses.
// Wide views, for two players, are half as high.
extern "C" void glow_set_display_size(uint8_t* rdram, recomp_context* ctx) {
    const auto pixels = [&](int field) { return float(int32_t(MEM_W(field, globals::requested_display(rdram)))); };
    globals::glow_screen_scale(rdram) = pixels(Display::full_width) * 0.8f;
    store_float(rdram, globals::glow_screen_scale, size_down, pixels(Display::full_height) * (16.0f / 15.0f));
    if (int32_t(ctx->r4) == 1) store_float(rdram, globals::glow_screen_scale, size_down, load_float(rdram, globals::glow_screen_scale, size_down) * 0.5f);
}

// glow_draw_by_visibility(glow): draws a glow by how much of its light showed two
// frames ago. Not right after a cut, when that picture had another view.
extern "C" void glow_draw_by_visibility(uint8_t* rdram, recomp_context* ctx) {
    constexpr int faintest = 8;
    const gpr glow = ctx->r4;
    wdc_require_guest_range(glow, glow_bytes, 4);
    const Frame frame(rdram, ctx, 0x80);
    if (globals::glow_enabled(rdram) == 0 || MEM_W(waiting_mark, glow) == 0 ||
        MEM_W(Camera::cut, MEM_W(Scene::active_camera, globals::active_scene(rdram))) != 0 || MEM_W(Scene::cut_frames, globals::active_scene(rdram)) != 0) {
        age_positions(rdram, glow);
        return;
    }
    const int counted = (wdc::race_display::drawing() ? pixels_last_seen(rdram, glow)
                                                      : pixels_shown(rdram, glow, oldest_x, oldest_y)) - ignored_pixels;
    age_positions(rdram, glow);
    if (counted <= 0) return;
    const int32_t alpha = TRUNC_W_S(float(counted << 5 | counted << 2 | counted >> 1) * load_float(rdram, glow, strength)); // 7 are 255
    if (alpha < faintest) return;
    draw_sprites(rdram, frame, glow, alpha);
    MEM_W(waiting_mark, glow) = 0;
}

// glow_reset(glow, scene, sprites, textures): resets a glow: full
// brightness, size 1 at any depth, a place and not a direction.
extern "C" void glow_reset(uint8_t* rdram, recomp_context* ctx) {
    const gpr glow = ctx->r4, table = ctx->r6;
    wdc_require_guest_range(glow, glow_bytes, 4);
    const Frame frame(rdram, ctx, 0x30);
    MEM_W(scene, glow) = int32_t(ctx->r5);
    MEM_W(sprites, glow) = int32_t(table);
    MEM_W(glow_textures, glow) = int32_t(ctx->r7);
    int32_t count = 0;
    while (MEM_H(sprite_size, ADD32(table, count * sprite_bytes)) != 0) ++count;
    MEM_W(sprite_count, glow) = count;
    for (int field : {screen_x, screen_y, oldest_x, oldest_y, older_x, older_y}) MEM_W(field, glow) = 0;
    store_float(rdram, glow, scale, 1.0f);
    store_float(rdram, glow, brightness, 1.0f);
    frame.call(glow_set_size_and_strength, glow, 0.0f, 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f);
    MEM_W(far_away, glow) = 0;
    store_float(rdram, glow, brightness, 1.0f);
}

// glow_set_size_and_strength(glow, depth, size, depth, size, depth, strength, depth,
// strength): the size and strength of a glow near and far. The depths are kept
// times 64, as the projection has them.
extern "C" void glow_set_size_and_strength(uint8_t* rdram, recomp_context* ctx) {
    const gpr glow = ctx->r4;
    const auto given = [&](int number) { return load_float(rdram, ctx->r29, number * 4); };
    const auto first = [](gpr word) { return std::bit_cast<float>(uint32_t(word)); };
    const auto set = [&](const Range& range, float near_depth, float near, float far_depth, float far) {
        store_float(rdram, glow, range.near_depth, near_depth * 64.0f);
        store_float(rdram, glow, range.near, near);
        store_float(rdram, glow, range.far_depth, far_depth * 64.0f);
        store_float(rdram, glow, range.far, far);
    };
    set(size_range, first(ctx->r5), first(ctx->r6), first(ctx->r7), given(4));
    set(strength_range, given(5), given(6), given(7), given(8));
}

// glow_reset_scene(scene): resets the glows of the sun and of eight cars' lights.
extern "C" void glow_reset_scene(uint8_t* rdram, recomp_context* ctx) {
    const gpr view = ctx->r4;
    const Frame frame(rdram, ctx, 0x80);
    frame.call(glow_reset, ADD32(view, Scene::sun_glow), view, globals::sun_sprites, globals::glow_textures);
    MEM_W(Scene::sun_glow + far_away, view) = 1;
    for (int i = 0; i < cars * car_lights; ++i) {
        const gpr glow = ADD32(view, Scene::car_glows + i * glow_bytes);
        frame.call(glow_reset, glow, view, i % car_lights < 2 ? globals::head_light_sprites : globals::tail_light_sprites, globals::glow_textures);
        frame.call(glow_set_size_and_strength, glow, 0.0f, 1.5f, 64.0f, 0.8f, 0.0f, 1.0f, 1.0f, 1.0f);
    }
}

// glow_load_textures(): loads the six textures of the glows.
extern "C" void glow_load_textures(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    for (int i = 0; i < texture_count; ++i) {
        const auto file = [&] { return int32_t(MEM_W(i * texture_file_bytes, globals::glow_texture_files)); };
        const gpr texture = frame.call(heap_allocate, frame.call(cartridge_unpacked_size, file()));
        MEM_W(i * 4, globals::glow_textures) = int32_t(texture);
        frame.call(cartridge_unpack_file, texture, file(), 0);
    }
}

// weather_set(number): sets the weather, which also tells which lights
// glow: 0 day, 1 day with fog, 2 night, 3 night with fog, 4 morning, 5 morning
// with fog.
extern "C" void weather_set(uint8_t* rdram, recomp_context* ctx) {
    const int32_t number = ctx->r4;
    globals::weather(rdram) = int32_t(ADD32(globals::weathers, uint32_t(number) * Weather::bytes));
    globals::weather_number(rdram) = number;
}
