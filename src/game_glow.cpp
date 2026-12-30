#include "game_car.h"
#include "game_car_parts.h"
#include "guest_memory.h"
#include "race_display.h"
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
// times a second does the picture come back to RDRAM to be counted. Game thread.
namespace {
using namespace wdc::guest;
namespace record = wdc::parts; // a car's fields

constexpr gpr active_scene = address(0x8007E570), camera = address(0x8007ED6C), viewport = address(0x8007ED60); // u32
constexpr gpr combined_matrix = address(0x800B2A40); // float32[4][4], for row vectors
constexpr gpr command_cursor = address(0x8007ED84);
constexpr gpr enabled = address(0x8007FA80);         // s32, 1 in the ROM
constexpr gpr screen_scale = address(0x800B4B90);    // float32[2]: quarter pixels for size 1, across and down

constexpr gpr shown_buffer = address(0x8007D74C), display = address(0x8007D75C), next_display = address(0x8007D758);
constexpr int logical_width = 0x8, logical_height = 0xC, line_pixels = 0x10; // s32, of a display descriptor

// Scene and camera fields.
constexpr int left = 0x0, top = 0x4, width = 0x8, height = 0xC, secondary = 0x7C, active_camera = 0x2DC, sun_glow = 0x2F4, car_glows = 0x370,
    cut_frames = 0x140C;
constexpr int camera_position = 0x30, camera_cut = 0x4C;

// A glow: 0x7C bytes.
constexpr int sprites = 0x00;                        // u32
constexpr int sprite_count = 0x04;                   // s32
constexpr int glow_textures = 0x08, scene = 0x0C;    // u32
// Where the light was two frames ago, one ago and is now: s32, quarter pixels.
constexpr int oldest_x = 0x10, oldest_y = 0x14, older_x = 0x18, older_y = 0x1C, screen_x = 0x20, screen_y = 0x24;
constexpr int projected = 0x28, depth = 0x30;        // float32[3] x, y, depth; its last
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
constexpr gpr sun_sprites = address(0x8007FAB4), head_light_sprites = address(0x8007FC34), tail_light_sprites = address(0x8007FC54);

constexpr gpr textures = address(0x800B4B98);        // u32[6]
constexpr gpr texture_files = address(0x8007FA84);   // ROM start and end of each
constexpr int texture_count = 6;

constexpr gpr sprite_setup = address(0x8007FC78), mark_setup = address(0x8007FCF8); // display lists

// The square: 4 by 4 pixels without its corners.
constexpr int square = 4, square_bits = 0x6FF6, ignored_pixels = 5;

constexpr gpr weather = address(0x8007FD54), weather_number = address(0x8007FD50);
constexpr gpr weathers = address(0x8007FD5C);        // from "Day" to "Morning Fog"
constexpr int weather_bytes = 0x18, weather_flags = 0x14, lights_on = 4;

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
    const int32_t first_x = std::max(x, of_view(left)), end_x = std::min(x + square, of_view(left) + of_view(width));
    const int32_t first_y = std::max(y, of_view(top)), end_y = std::min(y + square, of_view(top) + of_view(height));
    const int32_t pixels = MEM_W(line_pixels, MEM_W(0, display));
    int shown = 0, bits = square_bits; // the shape does not move along when the view cuts its start off
    for (int32_t line = first_y; line < end_y; ++line) {
        const gpr row = ADD32(MEM_W(0, shown_buffer), uint32_t(line) * uint32_t(pixels) * 2);
        for (int32_t column = first_x; column < end_x; ++column, bits >>= 1)
            if ((bits & 1) && !(MEM_HU(0, ADD32(row, column * 2)) & 1)) ++shown;
    }
    return shown;
}

// The same, in a picture drawn at a display's rate: the count of the last one
// that was read back. The counts are for the picture only, never for the race.
int pixels_last_seen(uint8_t* rdram, gpr glow) {
    static std::unordered_map<uint32_t, int> counts; // by glow; as many as the scenes have
    int& count = counts[uint32_t(glow)];
    if (wdc::race_display::last_picture_was_read()) count = pixels_shown(rdram, glow, older_x, older_y);
    return count;
}

void age_positions(uint8_t* rdram, gpr glow) {
    for (int field : {oldest_x, oldest_y, older_x, older_y}) MEM_W(field, glow) = MEM_W(field + 8, glow);
}

// The sprites, in a row through the view's middle and the light.
void draw_sprites(uint8_t* rdram, const Frame& frame, gpr glow, int32_t alpha) {
    // An empty link in the command stream; the packets go behind it.
    gpr link = MEM_W(0, command_cursor);
    MEM_W(0, command_cursor) = int32_t(ADD32(link, 8));
    MEM_W(4, link) = 0x10000000;
    MEM_W(0, link) = 0x10000000;

    const float whole = load_float(rdram, glow, size);
    const int32_t half_height = TRUNC_W_S(load_float(rdram, screen_scale, 4) * whole);
    const int32_t half_width = TRUNC_W_S(load_float(rdram, screen_scale) * whole);
    // The view's left and top count twice too much here. Only the sun has
    // sprites away from the light, and its view starts at 0, 0.
    const gpr view = MEM_W(scene, glow);
    const int32_t middle_x = (MEM_W(left, view) * 4 + MEM_W(width, view)) * 2;
    const int32_t middle_y = (MEM_W(top, view) * 4 + MEM_W(height, view)) * 2;
    const int32_t to_light_x = MEM_W(screen_x, glow) - middle_x, to_light_y = MEM_W(screen_y, glow) - middle_y;

    gpr packet = frame.call(draw_memory_quads, int32_t(MEM_W(sprite_count, glow)));
    gpr list = frame.call(draw_memory_display_list, uint32_t(MEM_W(sprite_count, glow)) * 8);
    const auto add = [&](uint32_t first, uint32_t second) {
        MEM_W(0, list) = first;
        MEM_W(4, list) = second;
        list = ADD32(list, 8);
    };
    int32_t loaded = -1;
    const auto sprite = [&](int i) { return gpr(ADD32(MEM_W(sprites, glow), i * sprite_bytes)); };
    for (int i = 0; MEM_H(sprite_size, sprite(i)) != 0; ++i) {
        MEM_W(0, packet) = MEM_W(0, link);
        MEM_W(0, link) = uint32_t(packet) + 0x90000004; // two triangles
        link = packet;

        const int32_t own_size = MEM_H(sprite_size, sprite(i)), place = MEM_H(sprite_place, sprite(i));
        const int32_t half_x = (half_width * own_size) >> 8, half_y = (half_height * own_size) >> 8;
        const int32_t x = ((place * to_light_x) >> 8) + middle_x - half_x, y = ((place * to_light_y) >> 8) + middle_y - half_y;
        constexpr uint32_t texels = 32 << 5;
        for (int corner = 0; corner < 4; ++corner) {
            const bool on_right = corner & 1, at_bottom = corner & 2;
            const gpr vertex = ADD32(packet, 0x10 + corner * 0x10);
            MEM_H(0, vertex) = on_right ? x + half_x * 2 : x;
            MEM_H(2, vertex) = at_bottom ? y + half_y * 2 : y;
            MEM_W(8, vertex) = (on_right ? texels << 16 : 0) | (at_bottom ? 0 : texels);
            MEM_W(0xC, vertex) = 0xF000;
        }
        MEM_W(4, packet) = int32_t(sprite_setup);
        MEM_W(8, packet) = int32_t(list);
        MEM_W(0xC, packet) = 0;
        packet = ADD32(packet, 0x50);

        const uint32_t color = MEM_W(sprite_color, sprite(i));
        add(0xFA001700, (color & ~0xFFu) | (color & 0xFF) * uint32_t(alpha) >> 8);
        add(0xE7000000, 0);
        add(0xFB000000, MEM_W(sprite_edge, sprite(i)));
        if (const int32_t wanted = MEM_W(sprite_texture, sprite(i)); wanted != loaded) {
            loaded = wanted;
            add(0xFD100000, MEM_W(0, ADD32(MEM_W(glow_textures, glow), wanted * 4)));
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
    const float x = load_float(rdram, place), y = load_float(rdram, place, 4), z = load_float(rdram, place, 8);
    const auto axis = [&](int column) {
        const auto entry = [&](int row) { return load_float(rdram, combined_matrix, row * 0x10 + column * 4); };
        return entry(3) + (x * entry(0) + y * entry(1) + z * entry(2));
    };
    float away = axis(3);
    if (-smallest_depth < away && away < smallest_depth) away = away < 0.0f ? -smallest_depth : smallest_depth;
    store_float(rdram, out, 8, away);
    const float inverse = 1.0f / away;
    const float across = axis(0) * inverse, up = axis(1) * inverse;
    const bool in_view = !(inverse < 0.0f || up < -1.0f || across < -1.0f || up > 1.0f || across > 1.0f);
    // The viewport has its scale at +0 and its center at +8.
    const auto on_screen = [&](float value, int offset) {
        const gpr view = MEM_W(0, viewport);
        const float at = float(MEM_H(8 + offset, view)) + value * float(MEM_H(offset, view));
        return at > farthest ? farthest : at < -farthest ? -farthest : at;
    };
    const float screen_across = on_screen(across, 0), screen_down = on_screen(up, 2);
    store_float(rdram, out, 0, screen_across);
    store_float(rdram, out, 4, screen_down);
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
    if (MEM_W(0, enabled) == 0 || load_float(rdram, glow, brightness) == 0.0f) return;

    bool in_view;
    if (MEM_W(far_away, glow) != 0) {
        in_view = frame.call(glow_project_point, ADD32(glow, projected), place) != 0;
    } else {
        const gpr from_camera = frame.local(0x50);
        frame.call(vec3_subtract, from_camera, place, ADD32(MEM_W(0, camera), camera_position));
        in_view = frame.call(glow_project_point, ADD32(glow, projected), from_camera) != 0;
    }
    MEM_W(screen_x, glow) = TRUNC_W_S(load_float(rdram, glow, projected));
    MEM_W(screen_y, glow) = TRUNC_W_S(load_float(rdram, glow, projected + 4));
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
    frame.call(packet_append_lists_at_tail, chain, mark_setup, list, 0);
    const int32_t x = (int32_t(MEM_W(screen_x, glow)) >> 2) - square / 2, y = (int32_t(MEM_W(screen_y, glow)) >> 2) - square / 2;
    const auto corner = [](int32_t across, int32_t down) { return uint32_t(across & 0x3FF) << 14 | uint32_t(down & 0x3FF) << 2; };
    MEM_W(4, list) = corner(x, y);
    MEM_W(0, list) = 0xF6000000 | corner(x + square, y + square);
    MEM_W(8, list) = 0xDF000000;
    MEM_W(0xC, list) = 0;
}

// car_light_glows(car): the glows of its lights in the active scene, when the
// weather has lights and the scene is no mirror. Two head lights, and two tail
// lights while it brakes. The brighter, the more the lights face the camera.
extern "C" void car_light_glows(uint8_t* rdram, recomp_context* ctx) {
    constexpr int place_bytes = 12;
    constexpr int head_lights = 0x5C, tail_lights = 0x44; // of the model: float32[2][3], car axes
    constexpr int second_left = 0x10;                     // the second light's distance from the middle
    const gpr car = ctx->r4;
    const Frame frame(rdram, ctx, 0x60);
    const gpr view = MEM_W(0, active_scene);
    if (MEM_W(secondary, view) != 0 || !(MEM_W(weather_flags, MEM_W(0, weather)) & lights_on)) return;
    const int32_t number = (int32_t(car) - int32_t(wdc::car::cars)) / int32_t(wdc::car::car_bytes);
    const gpr glows = ADD32(view, car_glows + number * car_lights * glow_bytes);
    const auto brakes = [&] { return MEM_W(record::braking, car) != 0 || MEM_W(record::brake_light_timer, car) != 0; };
    const auto place = [&](int i) { return gpr(ADD32(car, record::light_places + i * place_bytes)); };

    // Both lights of a pair are the same distance from the middle.
    const auto place_pair = [&](int first, int in_model) {
        const gpr own = MEM_W(record::model, car);
        frame.call(matrix_transform_point, place(first), ADD32(own, in_model), ADD32(car, record::pose));
        frame.call(vec3_add_scaled, place(first + 1), place(first), ADD32(car, record::left),
            2.0f * load_float(rdram, MEM_W(record::model, car), in_model + second_left));
    };
    if (MEM_W(record::lights_placed, car) == 0) {
        place_pair(0, head_lights);
        if (brakes()) place_pair(2, tail_lights);
    }

    const gpr sight = frame.local(0x4C);
    frame.call(vec3_subtract, sight, ADD32(car, record::position), ADD32(MEM_W(0, camera), camera_position));
    frame.call(vec3_normalize_in_place, sight);
    const float away = frame.call_float(vec3_dot, ADD32(car, record::forward), sight);
    for (int i = 0; i < 4; ++i) {
        const float facing = i < 2 ? (away < 0.0f ? -away : 0.0f) : (away < 0.0f ? 0.0f : away);
        store_float(rdram, glows, i * glow_bytes + brightness, facing);
    }
    for (int i = brakes() ? 3 : 1; i >= 0; --i)
        frame.call(glow_place, ADD32(glows, i * glow_bytes), ADD32(car, record::body_end), place(i));
}

// glow_set_display_size(wide): the size of glows on the display the next frame uses.
// Wide views, for two players, are half as high.
extern "C" void glow_set_display_size(uint8_t* rdram, recomp_context* ctx) {
    const auto pixels = [&](int field) { return float(int32_t(MEM_W(field, MEM_W(0, next_display)))); };
    store_float(rdram, screen_scale, 0, pixels(logical_width) * 0.8f);
    store_float(rdram, screen_scale, 4, pixels(logical_height) * (16.0f / 15.0f));
    if (int32_t(ctx->r4) == 1) store_float(rdram, screen_scale, 4, load_float(rdram, screen_scale, 4) * 0.5f);
}

// glow_draw_by_visibility(glow): draws a glow by how much of its light showed two
// frames ago. Not right after a cut, when that picture had another view.
extern "C" void glow_draw_by_visibility(uint8_t* rdram, recomp_context* ctx) {
    constexpr int faintest = 8;
    const gpr glow = ctx->r4;
    wdc_require_guest_range(glow, glow_bytes, 4);
    const Frame frame(rdram, ctx, 0x80);
    if (MEM_W(0, enabled) == 0 || MEM_W(waiting_mark, glow) == 0 ||
        MEM_W(camera_cut, MEM_W(active_camera, MEM_W(0, active_scene))) != 0 || MEM_W(cut_frames, MEM_W(0, active_scene)) != 0) {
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
    frame.call(glow_reset, ADD32(view, sun_glow), view, sun_sprites, textures);
    MEM_W(sun_glow + far_away, view) = 1;
    for (int i = 0; i < cars * car_lights; ++i) {
        const gpr glow = ADD32(view, car_glows + i * glow_bytes);
        frame.call(glow_reset, glow, view, i % car_lights < 2 ? head_light_sprites : tail_light_sprites, textures);
        frame.call(glow_set_size_and_strength, glow, 0.0f, 1.5f, 64.0f, 0.8f, 0.0f, 1.0f, 1.0f, 1.0f);
    }
}

// glow_load_textures(): loads the six textures of the glows.
extern "C" void glow_load_textures(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    for (int i = 0; i < texture_count; ++i) {
        const auto file = [&] { return int32_t(MEM_W(i * 8, texture_files)); };
        const gpr texture = frame.call(heap_allocate, frame.call(cartridge_unpacked_size, file()));
        MEM_W(i * 4, textures) = int32_t(texture);
        frame.call(cartridge_unpack_file, texture, file(), 0);
    }
}

// weather_set(number): sets the weather, which also tells which lights
// glow: 0 day, 1 day with fog, 2 night, 3 night with fog, 4 morning, 5 morning
// with fog.
extern "C" void weather_set(uint8_t* rdram, recomp_context* ctx) {
    const int32_t number = ctx->r4;
    MEM_W(0, weather) = int32_t(ADD32(weathers, uint32_t(number) * weather_bytes));
    MEM_W(0, weather_number) = number;
}
