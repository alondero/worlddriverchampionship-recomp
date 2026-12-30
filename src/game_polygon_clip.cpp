#include "game_polygons.h"
#include "game_visibility.h"
#include "guest_code.h"
#include "guest_memory.h"
#include "guest_globals.h"
#include "guest_texts.h"
#include <initializer_list>

extern "C" {
void memory_copy(uint8_t*, recomp_context*); // to, from, bytes: copy
void polygon_cut_edge_at_plane(uint8_t*, recomp_context*); // a, b, line, out: where the line crosses a-b; 2 if it does not
void cache_claim_six_lines(uint8_t*, recomp_context*); // does nothing
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
void do_break(uint32_t vram);
}

// Clipping of polygons that reach out of the guard band, a rectangle around the
// view that the RSP's fixed point can still draw, or come nearer than one
// metre. A polygon becomes a fan of triangles that five planes cut one after
// the other: near, top, left, right, bottom. Points are cut before the
// division by depth. Game thread.
namespace {
using namespace wdc::polygon;
using layout::Viewport;
using wdc::guest::argument;
using wdc::guest::Frame;

// A vertex being clipped: a projected point, of which one byte takes the planes
// it is beyond, then its texture point and color.
constexpr int beyond = 0xD, texture = 0x10, color = 0x14, clip_vertex_bytes = 0x18;
constexpr int texture_s = 0x10, texture_t = 0x12, alpha = 0x17; // s16, s16, u8: parts of `texture` and `color`
constexpr int triangle_vertices = 0x0, triangle_bytes = 0x10; // u32[3]
constexpr int copied_word = 0xC;     // of a triangle: copied from the one it was cut from, but never set
gpr clip_vertex(int32_t index) { return address(globals::clipped_vertices.address + uint32_t(index) * clip_vertex_bytes); }
gpr triangle(int32_t index) { return address(globals::clipped_triangles.address + uint32_t(index) * triangle_bytes); }

// The planes. A side plane goes through the eye and one edge of the guard band.
constexpr int plane_count = 5, plane_bytes = 0xC;
constexpr int plane_flag = 0x0;   // u8
constexpr int plane_limit = 0x2;  // s16, the edge's screen coordinate
constexpr int plane_line = 0x4;   // s16[2], the view coordinate and the depth of a point on it
constexpr int line_across = 0x0, line_away = 0x2; // s16, the two of plane_line
constexpr int plane_cut = 0x8;    // function: a, b, plane, out
constexpr int32_t plane_depth = 0x180; // of that point, as the ROM's table has it
enum Plane { Near, Top, Left, Right, Bottom };
enum Flag { beyond_right = 0x01, beyond_top = 0x02, too_near = 0x04, beyond_left = 0x10, beyond_bottom = 0x20 };
gpr plane(int number) { return address(globals::clip_planes.address + uint32_t(number) * plane_bytes); }
constexpr int32_t nearest = 0x20; // one metre

// What to add to a field for x, of a point or the viewport, for the one of an axis.
constexpr int x_axis = 0, y_axis = 2;

int32_t edge(const uint8_t* rdram, Plane number) { return MEM_H(plane_limit, plane(number)); }
int side_flags(const uint8_t* rdram, gpr vertex) {
    const int32_t x = MEM_H(screen_x, vertex), y = MEM_H(screen_y, vertex);
    int flags = 0;
    if (x < edge(rdram, Left)) flags |= beyond_left;
    else if (edge(rdram, Right) < x) flags |= beyond_right;
    if (edge(rdram, Bottom) < y) flags |= beyond_bottom;
    else if (y < edge(rdram, Top)) flags |= beyond_top;
    return flags;
}

int32_t clamp_screen(int32_t value) { return value >= 0x8000 ? 0x7FFF : value < -0x7FFF ? -0x7FFF : value; }

// The screen coordinate on an axis, x_axis or y_axis.
int32_t project(const uint8_t* rdram, gpr vertex, int axis) {
    const int32_t away = MEM_H(depth, vertex) == 0 ? 1 : int32_t(MEM_H(depth, vertex));
    const gpr view = globals::viewport(rdram);
    return clamp_screen(MEM_H(Viewport::scale_x + axis, view) * MEM_H(view_x + axis, vertex) / away + MEM_H(Viewport::center_x + axis, view));
}

int32_t mix(int32_t a, int32_t b, uint32_t part) { return int32_t(uint32_t(b - a) * part) >> 12; } // part: 12 bit fraction

// Mixes the colors by where the cut is between a and b on screen. That is not
// quite where it is in space, unlike the texture point.
void mix_colors(uint8_t* rdram, gpr a, gpr b, gpr cutting, gpr out, int along, uint32_t break_address) {
    const int32_t from = MEM_H(along, a), length = MEM_H(along, b) - from;
    if (length == 0) do_break(break_address);
    const int32_t part = ((MEM_H(plane_limit, cutting) - from) << 12) / length;
    for (int channel = color; channel < color + 4; ++channel) {
        const int32_t base = MEM_BU(channel, a);
        MEM_B(channel, out) = int8_t(base + mix(base, MEM_BU(channel, b), part));
    }
}

constexpr int parallel = 2; // what polygon_cut_edge_at_plane returns then

// Quotient rounded half away from zero.
int64_t rounded(int64_t numerator, int64_t denominator) {
    const int64_t half = denominator >> 1;
    return (numerator + ((numerator ^ denominator) < 0 ? -half : half)) / denominator;
}
}

// polygon_cut_edge_at_plane(a, b, line, out): cuts the edge a-b with the plane through
// the eye and the line's point (view x, depth). Sets the cut's view position,
// reciprocal depth and texture point, and returns 1; or returns 2 when the edge
// is parallel to the plane.
extern "C" void polygon_cut_edge_at_plane(uint8_t* rdram, recomp_context* ctx) {
    const gpr a = ctx->r4, b = ctx->r5, line = ctx->r6, out = ctx->r7;
    const int64_t x = MEM_H(view_x, a), away = MEM_H(depth, a);
    const int64_t line_x = MEM_H(line_across, line), line_depth = MEM_H(line_away, line);
    const int64_t distance = int32_t(line_x * away) - int64_t(int32_t(line_depth * x));
    const int64_t change = int32_t((MEM_H(view_x, b) - x) * line_depth) - int64_t(int32_t((MEM_H(depth, b) - away) * line_x));
    if (change == 0) {
        ctx->r2 = parallel;
        return;
    }
    const auto cut = [&](int offset) {
        const int32_t from = MEM_H(offset, a);
        return int32_t(rounded(distance * (MEM_H(offset, b) - from), change)) + from;
    };
    MEM_H(view_x, out) = cut(view_x);
    const int32_t cut_depth = cut(depth);
    MEM_H(depth, out) = cut_depth;
    const int32_t divisor = int32_t(uint32_t(cut_depth) * uint32_t(AT_H(globals::perspective_scale)));
    MEM_W(reciprocal, out) = divisor == 0 ? -1 : 0x7FFF0000 / divisor; // the processor's result for 0
    for (int offset : {view_y, texture_s, texture_t}) MEM_H(offset, out) = cut(offset);
    ctx->r2 = 1;
}

// polygon_set_guard_band(viewport): sets the guard band around the view's center, and
// the planes through its edges. Half its size is 7/4 of the viewport's horizontal
// scale and 3/2 of the vertical one, or 256 by 128 pixels for a view that is
// mirrored or at most 200 pixels wide.
extern "C" void polygon_set_guard_band(uint8_t* rdram, recomp_context* ctx) {
    const gpr view = ctx->r4;
    wdc_require_guest_range(view, Viewport::center_y + 2, 2);
    const int32_t scale_x = MEM_H(Viewport::scale_x, view), scale_y = MEM_H(Viewport::scale_y, view);
    const int32_t center_x = MEM_H(Viewport::center_x, view), center_y = MEM_H(Viewport::center_y, view);
    int32_t reach_x = 0x400, reach_y = 0x200;
    if (scale_x > 400) {
        const int32_t tall = scale_y < 0 ? -scale_y : scale_y;
        reach_x = scale_x + (scale_x >> 1) + (scale_x >> 2);
        reach_y = tall + (tall >> 1);
    }
    const auto set = [&](Plane number, int32_t limit, int32_t middle, int32_t across, uint32_t break_address) {
        MEM_H(plane_limit, plane(number)) = limit;
        if (across == 0) do_break(break_address);
        MEM_H(plane_line, plane(number)) = (int16_t(limit) - middle) * plane_depth / across;
    };
    set(Right, center_x + reach_x, center_x, scale_x, code::guard_band_right);
    set(Left, center_x - reach_x, center_x, scale_x, code::guard_band_left);
    set(Top, center_y - reach_y, center_y, scale_y, code::guard_band_top);
    set(Bottom, center_y + reach_y, center_y, scale_y, code::guard_band_bottom);
}

// polygon_clip_and_add(draw, tail, material lists, packet, polygon): clips a
// polygon, adds the triangles that are left of it and face the viewer to a
// bucket and returns the lowest packet, or returns 0 when nothing needs
// clipping. The packets go below `packet`; the caller owns the cursor. Triangles
// that the frame's memory has no room for are left out, see packet_fits().
extern "C" void polygon_clip_and_add(uint8_t* rdram, recomp_context* ctx) {
    const gpr draw = ctx->r4, tail = ctx->r5, materials = ctx->r6;
    gpr packet = ctx->r7;
    const gpr polygon = argument(rdram, ctx, 5);
    const Frame frame(rdram, ctx, 0x78);
    frame.call(cache_claim_six_lines);

    const gpr model = model_of(rdram, draw);
    const gpr textures = MEM_W(model_textures, model), colors = MEM_W(model_colors, model);
    const bool fogged = globals::use_fog_alpha(rdram) != 0;
    int32_t vertex_count = MEM_H(fourth_point, polygon) < 0 ? 3 : 4;
    int beyond_any = 0;
    for (int corner = 0; corner < vertex_count; ++corner) {
        const gpr vertex = clip_vertex(corner), point = corner_of(rdram, MEM_W(layout::ModelDraw::points, draw), polygon, corner);
        wdc::guest::copy_words(rdram, vertex, point, point_bytes);
        MEM_W(texture, vertex) = MEM_W(MEM_H(corner_texture + corner * 2, polygon) * 4, textures);
        MEM_W(color, vertex) = MEM_W(MEM_H(corner_color + corner * 2, polygon) * 4, colors);
        if (fogged) MEM_B(alpha, vertex) = MEM_BU(fog_alpha, point);
        const int flags = side_flags(rdram, vertex) | (MEM_H(depth, vertex) < nearest ? too_near : 0);
        MEM_B(beyond, vertex) = flags;
        beyond_any |= flags;
    }
    if (beyond_any == 0) {
        ctx->r2 = 0;
        return;
    }

    const auto corner_vertex = [&](gpr at, int corner) -> gpr { return MEM_W(triangle_vertices + corner * 4, at); };
    const auto set_triangle = [&](gpr at, gpr a, gpr b, gpr c) {
        MEM_W(triangle_vertices, at) = int32_t(a);
        MEM_W(triangle_vertices + 1 * 4, at) = int32_t(b);
        MEM_W(triangle_vertices + 2 * 4, at) = int32_t(c);
    };
    const auto flags_of = [&](gpr vertex) { return int(MEM_BU(beyond, vertex)); };
    const auto outside_entirely = [&](gpr at) {
        return (flags_of(corner_vertex(at, 0)) & flags_of(corner_vertex(at, 1)) & flags_of(corner_vertex(at, 2))) != 0;
    };
    set_triangle(triangle(0), clip_vertex(0), clip_vertex(1), clip_vertex(2));
    if (vertex_count == 4) set_triangle(triangle(1), clip_vertex(0), clip_vertex(2), clip_vertex(3));
    globals::clipped_triangle_count(rdram) = vertex_count - 2;

    for (int number = 0; number < plane_count; ++number) {
        const gpr cutting = plane(number);
        const auto out_of_it = [&](gpr vertex) { return (flags_of(vertex) & MEM_BU(plane_flag, cutting)) != 0; };
        if (!(MEM_BU(plane_flag, cutting) & beyond_any)) continue;
        // The triangles this plane adds are inside it already.
        const int32_t before = globals::clipped_triangle_count(rdram);
        for (int32_t i = 0; i < before; ++i) {
            const gpr at = triangle(i);
            const auto corner = [&](int which) { return corner_vertex(at, which); };
            if (outside_entirely(at) || !(out_of_it(corner(0)) || out_of_it(corner(1)) || out_of_it(corner(2)))) continue;
            // Turn it until the first corner is inside and the second is not.
            while (out_of_it(corner(0)) || !out_of_it(corner(1))) set_triangle(at, corner(1), corner(2), corner(0));

            const auto cut = [&](gpr from, gpr to, gpr out) { frame.call(LOOKUP_FUNC(MEM_W(plane_cut, cutting)), from, to, cutting, out); };
            const gpr first = clip_vertex(vertex_count), second = clip_vertex(vertex_count + 1);
            vertex_count += 2;
            cut(corner(0), corner(1), first);
            if (out_of_it(corner(2))) {
                cut(corner(0), corner(2), second);
            } else {
                const int32_t added = globals::clipped_triangle_count(rdram);
                globals::clipped_triangle_count(rdram) = added + 1;
                cut(corner(2), corner(1), second);
                set_triangle(triangle(added), corner(0), second, corner(2));
                MEM_W(copied_word, triangle(added)) = MEM_W(copied_word, at);
            }
            set_triangle(at, corner(0), first, second);
            for (gpr vertex : {first, second}) MEM_B(beyond, vertex) = side_flags(rdram, vertex);
        }
    }

    const int32_t count = globals::clipped_triangle_count(rdram);
    const bool small = wdc::visibility::small_track_faces();
    int32_t lists[3];
    for (int i = 0; i < 3; ++i) lists[i] = MEM_W(MEM_BU(material, polygon) * 4, MEM_W(i * 4, materials));
    for (int32_t i = 0; i < count; ++i) {
        const gpr at = triangle(i);
        if (outside_entirely(at)) continue;
        if (!shows(rdram, corner_vertex(at, 0), corner_vertex(at, 1), corner_vertex(at, 2), globals::polygon_winding(rdram), -0x10, small)) continue;
        if (!packet_fits(rdram, packet, packet_bytes(3))) {
            frame.call(sdk_rmonPrintf_empty, rom_text::allocated_some_polygons_too_far_back_draw_2);
            break;
        }
        packet = ADD32(packet, -packet_bytes(3));
        append(rdram, tail, packet, one_triangle);
        for (int list = 0; list < 3; ++list) MEM_W(packet_lists + list * 4, packet) = lists[list];
        for (int corner = 0; corner < 3; ++corner) {
            const gpr from = corner_vertex(at, corner), to = ADD32(packet, packet_vertices + corner * vertex_bytes);
            MEM_W(screen_x, to) = MEM_W(screen_x, from);
            MEM_W(vertex_color, to) = MEM_W(color, from);
            MEM_W(vertex_texture, to) = MEM_W(texture, from);
            MEM_W(vertex_reciprocal, to) = MEM_W(reciprocal, from);
        }
    }
    ctx->r2 = packet;
}

// polygon_cut_edge_left_right(a, b, plane, out): cuts the edge a-b at the guard band's left
// or right. An edge parallel to the plane yields a itself.
extern "C" void polygon_cut_edge_left_right(uint8_t* rdram, recomp_context* ctx) {
    const gpr a = ctx->r4, b = ctx->r5, cutting = ctx->r6, out = ctx->r7;
    const Frame frame(rdram, ctx, 0x20);
    if (int32_t(frame.call(polygon_cut_edge_at_plane, a, b, ADD32(cutting, plane_line), out)) == parallel) {
        frame.call(memory_copy, out, a, clip_vertex_bytes);
        return;
    }
    MEM_H(screen_x, out) = MEM_H(plane_limit, cutting);
    MEM_H(screen_y, out) = project(rdram, out, y_axis);
    mix_colors(rdram, a, b, cutting, out, screen_x, code::cut_left_right);
}

// polygon_cut_edge_top_bottom(a, b, plane, out): the same at the top or bottom. It hands
// polygon_cut_edge_at_plane copies of the points with x and y exchanged.
extern "C" void polygon_cut_edge_top_bottom(uint8_t* rdram, recomp_context* ctx) {
    const gpr a = ctx->r4, b = ctx->r5, cutting = ctx->r6, out = ctx->r7;
    const Frame frame(rdram, ctx, 0x60);
    const gpr turned_a = frame.local(0x48), turned_b = frame.local(0x30);
    const auto turn = [&](gpr to, gpr from) {
        MEM_H(view_x, to) = MEM_H(view_y, from);
        MEM_H(view_y, to) = MEM_H(view_x, from);
        MEM_H(depth, to) = MEM_H(depth, from);
        MEM_W(texture, to) = MEM_W(texture, from);
    };
    turn(turned_a, a);
    turn(turned_b, b);
    if (int32_t(frame.call(polygon_cut_edge_at_plane, turned_a, turned_b, ADD32(cutting, plane_line), out)) == parallel) {
        frame.call(memory_copy, out, a, clip_vertex_bytes);
        return;
    }
    const int32_t x = MEM_H(view_y, out);
    MEM_H(view_y, out) = MEM_H(view_x, out);
    MEM_H(view_x, out) = x;
    MEM_H(screen_x, out) = project(rdram, out, x_axis);
    MEM_H(screen_y, out) = MEM_H(plane_limit, cutting);
    mix_colors(rdram, a, b, cutting, out, screen_y, code::cut_top_bottom);
}

// polygon_cut_edge_near(a, b, plane, out): cuts the edge a-b one metre from the eye.
// The plane is not used. a is the end inside.
extern "C" void polygon_cut_edge_near(uint8_t* rdram, recomp_context* ctx) {
    const gpr a = ctx->r4, b = ctx->r5, out = ctx->r7;
    const uint32_t length = MEM_H(depth, a) - MEM_H(depth, b);
    const uint32_t part = uint32_t((MEM_H(depth, a) - nearest) << 12) / (length == 0 ? 1 : length);
    const auto screen = [&](int axis) {
        const int32_t from = MEM_H(view_x + axis, a);
        // With a fraction of 12 bits, over a depth of 32.
        const int32_t slope = int32_t(uint32_t(from << 12) + uint32_t(MEM_H(view_x + axis, b) - from) * part) >> 5;
        const gpr view = globals::viewport(rdram);
        const int32_t offset = int32_t(uint32_t(MEM_H(Viewport::scale_x + axis, view)) * uint32_t(slope)) >> 12;
        return clamp_screen(offset + MEM_H(Viewport::center_x + axis, view));
    };
    const int32_t x = screen(x_axis), y = screen(y_axis);
    MEM_H(screen_x, out) = x;
    MEM_H(screen_y, out) = y;
    MEM_W(reciprocal, out) = globals::nearest_reciprocal(rdram);
    const auto mix_half = [&](int offset) { MEM_H(offset, out) = mix(MEM_H(offset, a), MEM_H(offset, b), part) + MEM_H(offset, a); };
    mix_half(view_x);
    mix_half(view_y);
    MEM_H(depth, out) = nearest;
    for (int channel = color; channel < color + 4; ++channel)
        MEM_B(channel, out) = int8_t(mix(MEM_BU(channel, a), MEM_BU(channel, b), part) + MEM_BU(channel, a));
    mix_half(texture_s);
    mix_half(texture_t);
}
