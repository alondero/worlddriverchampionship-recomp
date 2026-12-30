#include "game_track.h"
#include "guest_memory.h"
#include "race_rules.h"
#include "scene_commands.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_texts.h"

extern "C" {
void triangle_contains_point_from_above(uint8_t*, recomp_context*); // point, three corners: whether it is inside, seen from above
void triangle_blend_values(uint8_t*, recomp_context*); // point, three corners, three values, out: blend
void vec3_add_scaled(uint8_t*, recomp_context*); // out, a, b, factor: a + b * factor
void profiler_start_span(uint8_t*, recomp_context*); // profiler: track, red, green, blue, label
void profiler_open_span_color(uint8_t*, recomp_context*); // profiler: track; returns its state
void profiler_return_to_color(uint8_t*, recomp_context*); // profiler: track, state: restore
}

// Two tables that a scene needs before anything is drawn: how much fog lies up
// to each distance, and the empty depth buckets. Game thread.
namespace {
using namespace wdc::guest;

using layout::Scene, layout::Vec3, layout::Viewport;
namespace track = wdc::track;

// The track's map of the air's clearness: u8[height][width].
constexpr int map_corners = track::fog_corners, map_places = track::fog_pixels;
constexpr int map = track::fog_picture, map_width = track::fog_picture_width, map_height = track::fog_picture_height;
constexpr int steps = 256;
constexpr float map_fraction = 1024.0f;         // columns and rows are 22.10

// The microcode's place for the table.
constexpr uint32_t load_table = 0x040FF730;

constexpr uint32_t empty_bucket = 0x10000000;   // a BOSS packet link to nothing
}

// scene_build_fog_table(scene, position, direction): walks the fog map from the
// camera to the end of the view and stores the fog met up to each 256th of the
// way. No fog when the weather has none or either end is off the map's corners.
//
// Leaving the map within them ends the walk. The rest of the table should then
// repeat the last amount, but the ROM fills the start of the map itself
// instead, up to its 256th byte, and the table keeps the last frame's entries.
// The port repeats the last amount in every race.
//
// A race with another weather than the course was made for has the port's own
// table and color instead (src/game_race_config.h).
extern "C" void scene_build_fog_table(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4, position = ctx->r5, direction = ctx->r6;
    wdc_require_guest_range(scene, Scene::bytes, 4);
    const Frame frame(rdram, ctx, 0xC8);
    const int32_t profile = frame.call(profiler_open_span_color, 2);
    frame.call(profiler_start_span, 2, 0x80, 0x80, 0x80, rom_text::calc_fog_table);

    const bool on = (MEM_W(layout::Weather::flags, globals::weather(rdram)) & layout::has_fog) != 0 && globals::fog_allowed(rdram) != 0;
    globals::fog_on(rdram) = on;
    const gpr places = frame.local(0xA8), far_end = frame.local(0x94);
    int on_map = 0;
    if (on) {
        for (int word = 0; word < 6; ++word) MEM_W(word * 4, places) = 0;
        frame.call(vec3_add_scaled, far_end, position, direction, load_float(rdram, globals::active_scene(rdram), Scene::draw_range));
        const auto corner = [&](int values, int number) {
            return ADD32(globals::track(rdram), values + number * Vec3::bytes);
        };
        for (int end = 0; end < 2; ++end) {
            const gpr point = end == 0 ? position : far_end;
            for (int half = 1; half < 3; ++half) {
                if (frame.call(triangle_contains_point_from_above, point, corner(map_corners, 0), corner(map_corners, half),
                        corner(map_corners, half + 1)) == 0) continue;
                frame.call(triangle_blend_values, point, corner(map_corners, 0), corner(map_corners, half),
                    corner(map_corners, half + 1), corner(map_places, 0), corner(map_places, half),
                    corner(map_places, half + 1), ADD32(places, end * Vec3::bytes));
                ++on_map;
                break;
            }
        }
    }

    const auto& air = wdc::race_rules::race.air;
    if (air.any()) {
        const float metres = load_float(rdram, globals::active_scene(rdram), Scene::draw_range) / steps;
        for (int i = 0; i < steps; ++i) MEM_B(Scene::fog_table + i, scene) = wdc::race_config::air_amount(air, metres * float(i + 1));
        MEM_B(Scene::fog_amount, scene) = wdc::race_config::air_amount(air, metres * steps);
        MEM_W(Scene::fog_table_length, scene) = steps;
    } else if (on_map == 2) {
        const gpr air = MEM_W(map, globals::track(rdram));
        const int32_t width = MEM_W(map_width, globals::track(rdram));
        const auto fixed = [&](int word) { return TRUNC_W_S(load_float(rdram, places, word * 4) * map_fraction); };
        const auto step = [](int32_t from, int32_t to) { return int32_t(uint32_t(to) - uint32_t(from)) >> 8; };
        int32_t column = fixed(0), row = fixed(1);
        const int32_t column_step = step(column, fixed(3)), row_step = step(row, fixed(4));
        uint32_t clear = 0xFFFF;
        const auto amount = [&] { return clear >> 8 ^ 0xFF; };
        for (int i = 0; i < steps; ++i) {
            column = int32_t(uint32_t(column) + uint32_t(column_step));
            row = int32_t(uint32_t(row) + uint32_t(row_step));
            const auto inside = [](int32_t place, int32_t size) { return place >= 0 && place < int32_t(uint32_t(size) << 10); };
            if (!inside(column, width) || !inside(row, MEM_W(map_height, globals::track(rdram)))) {
#ifdef WDC_ORACLE
                // The ROM's bug, only for the comparison with it: it writes
                // the course's map, not the table.
                if (i == 0) MEM_B(i++, air) = 0;
                for (const uint8_t last = MEM_BU(i - 1, air); i < steps; ++i) MEM_B(i, air) = last;
#else
                for (const uint32_t last = amount(); i < steps; ++i) MEM_B(Scene::fog_table + i, scene) = last;
#endif
                break;
            }
            const gpr cell = ADD32(air, uint32_t(row >> 10) * uint32_t(width) + uint32_t(column >> 10));
            clear = (AT_BU(cell) + 0xF01) * clear >> 12;
            MEM_B(Scene::fog_table + i, scene) = amount();
        }
        MEM_B(Scene::fog_amount, scene) = amount();
        MEM_W(Scene::fog_table_length, scene) = steps;
    } else {
        MEM_B(Scene::fog_amount, scene) = 0;
        MEM_W(Scene::fog_table_length, scene) = 1;
        for (int i = 0; i < steps; ++i) MEM_B(Scene::fog_table + i, scene) = 0;
    }
    wdc::scene::command(rdram, load_table, bits(ADD32(scene, Scene::fog_table)) & 0xFFFFFF);
    for (int channel = 0; channel < 3; ++channel)
        MEM_B(Scene::fog_color + channel, scene) = MEM_BU(track::fog_color + channel, globals::track(rdram));
    if (air.any()) {
        const auto color = wdc::race_config::air_color(air);
        const uint8_t channels[] = {color.red, color.green, color.blue};
        for (int channel = 0; channel < 3; ++channel) MEM_B(Scene::fog_color + channel, scene) = channels[channel];
    }
    MEM_H(Viewport::fog_scale, globals::viewport(rdram)) = 0x555;
    MEM_H(Viewport::fog_offset, globals::viewport(rdram)) = -0x80;
    frame.call(profiler_return_to_color, 2, profile);
}

// scene_empty_depth_buckets(heads, tails, count): empties `count` depth buckets, an even
// number. A head is the first link of a bucket, and its tail the address of the
// last one, which is the head at first. Hand-written: with fewer than 4 buckets
// it stores one pair of whatever its caller left in t1 and t2.
extern "C" void scene_empty_depth_buckets(uint8_t* rdram, recomp_context* ctx) {
    const gpr heads = ctx->r4, tails = ctx->r5;
    const uint32_t bytes = uint32_t(ctx->r6) << 2;
    if ((bytes & ~8u) == 0) {
        SD(ctx->r9, 0, heads);
        SD(ctx->r10, 0, tails);
        return;
    }
    for (uint32_t at = 0; at != (bytes & ~7u); at += 4) {
        AT_W(ADD32(heads, at)) = empty_bucket;
        AT_W(ADD32(tails, at)) = ADD32(heads, at);
    }
}
