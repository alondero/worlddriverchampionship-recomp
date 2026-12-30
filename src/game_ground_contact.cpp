#include "car_dynamics.h"
#include "game_track.h"
#include "guest_memory.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_texts.h"

extern "C" void ground_impulse(uint8_t*, recomp_context*);

// The ground under a car: which track polygon each probe stands on, and the
// jolt when the suspension runs out of travel. A track is a table of sections,
// src/game_track.h and src/game_ground_probe.cpp. Game thread.
namespace {
using namespace wdc::dynamics;
using layout::GroundTriangle, layout::GroundLink;
// The sections of a track, and one of them.
constexpr int track_sections = wdc::track::ground + wdc::track::entries;
constexpr int track_section_count = wdc::track::ground + wdc::track::entry_count;
constexpr int track_bytes = track_section_count + 4;
using wdc::track::triangles, wdc::track::triangle_count, wdc::track::vertices, wdc::track::links, wdc::track::vertex_bytes;
constexpr int section_bytes = links + 4;
constexpr int8_t has_link = -0x80;

// Entry of the track's section table, 0 when that section is not loaded.
gpr load_section(uint8_t* rdram, int32_t index) {
    const gpr course = globals::track(rdram);
    wdc_require_guest_range(course, track_bytes, 4);
    const gpr entry = ADD32(MEM_W(track_sections, course), index * 4);
    wdc_require_guest_range(entry, 4, 4);
    return AT_W(entry);
}

struct Triangle {
    gpr polygon, section, corner[3];

    void load_corners(uint8_t* rdram) {
        wdc_require_guest_range(polygon, GroundTriangle::bytes, 2);
        wdc_require_guest_range(section, section_bytes, 4);
        for (int i = 0; i < 3; ++i)
            corner[i] = ADD32(MEM_HU(GroundTriangle::vertices + i * 2, polygon) * vertex_bytes, MEM_W(vertices, section));
    }
    // Remembers the triangle under a probe.
    void store(uint8_t* rdram, gpr car, int probe) const {
        MEM_W(probe_polygon + probe * 4, car) = polygon;
        MEM_W(probe_section + probe * 4, car) = section;
        for (int i = 0; i < 3; ++i) MEM_W(probe_corners + i * probe_row_bytes + probe * 4, car) = corner[i];
    }
    // Bit i is set when the point lies outside edge i, seen from above.
    int outside(uint8_t* rdram, const Reals& point, float tolerance) const {
        int edges = 0;
        for (int i = 0; i < 3; ++i) {
            wdc_require_guest_range(corner[i], Vec3::bytes, 4);
            wdc_require_guest_range(corner[(i + 1) % 3], Vec3::bytes, 4);
            const Reals a(rdram, corner[i]), b(rdram, corner[(i + 1) % 3]);
            if ((point[Vec3::y] - a[Vec3::y]) * (b[Vec3::x] - a[Vec3::x]) + (a[Vec3::y] - b[Vec3::y]) * (point[Vec3::x] - a[Vec3::x]) < tolerance) edges |= 1 << i;
        }
        return edges;
    }
    // Plane as a unit normal and its distance, using two stack vectors.
    void plane(const wdc::guest::Frame& frame, uint8_t* rdram, gpr out, gpr first, gpr second) const {
        frame.call(subtract, first, corner[1], corner[0]);
        frame.call(subtract, second, corner[2], corner[0]);
        frame.call(cross, out, first, second);
        frame.call(normalize, out);
        store_float(rdram, out, plane_distance, frame.call_float(dot, out, corner[0]));
    }
};
}

// ground_probe_cast(car, probe, origin, direction, point out, distance out):
// where a line from `origin` meets the ground, walking from the polygon the
// probe was on last to its neighbours. The distance is in lengths of
// `direction`. When the walk ends at the edge of the track the last polygon's
// plane is used, but the probe keeps its old polygon.
extern "C" void ground_probe_cast(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4, origin = ctx->r6, direction = ctx->r7;
    const int probe = int32_t(ctx->r5);
    const gpr point = wdc::guest::argument(rdram, ctx, 5), distance = wdc::guest::argument(rdram, ctx, 6);
    wdc_require_guest_range(car, object_bytes, 4);
    wdc_require_guest_index(probe, probes);
    wdc_require_guest_range(origin, Vec3::bytes, 4);
    wdc_require_guest_range(direction, Vec3::bytes, 4);
    wdc_require_guest_range(point, Vec3::bytes, 4);
    wdc_require_guest_range(distance, 4, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0x118);
    const gpr plane = ADD32(car, probe_plane + probe * plane_bytes), offset = frame.local(0xE0);
    Triangle here{gpr(MEM_W(probe_polygon + probe * 4, car)), gpr(MEM_W(probe_section + probe * 4, car)), {}};
    for (int i = 0; i < 3; ++i) here.corner[i] = MEM_W(probe_corners + i * probe_row_bytes + probe * 4, car);

    // Moves to the neighbour across the first open edge; false ends the walk.
    gpr previous = 0;
    const auto cross_edge = [&](int edges) {
        for (int edge = 0; edge < 3; ++edge) {
            if (!(edges >> edge & 1)) continue;
            wdc_require_guest_range(here.polygon, GroundTriangle::bytes);
            Triangle next = here;
            int32_t section = 0, polygon = 0;
            const bool linked = int8_t(MEM_B(GroundTriangle::link_mark, here.polygon)) == has_link; // on the border of its section
            if (linked) {
                wdc_require_guest_range(here.section, section_bytes, 4);
                const gpr link = ADD32(MEM_W(links, here.section), MEM_H(GroundTriangle::link_number, here.polygon) * GroundLink::bytes + edge * GroundLink::edge_bytes);
                wdc_require_guest_range(link, GroundLink::edge_bytes, 2);
                section = MEM_H(GroundLink::section, link);
                polygon = MEM_H(GroundLink::triangle, link);
                if (section == -1 || polygon == -1) continue;
                next.section = load_section(rdram, section);
                if (next.section == 0) {
                    frame.call(print, rom_text::pset_not_loaded, section, polygon);
                    continue;
                }
                wdc_require_guest_range(next.section, section_bytes, 4);
                next.polygon = ADD32(MEM_W(triangles, next.section), polygon * GroundTriangle::bytes);
            } else {
                const int32_t step = MEM_B(GroundTriangle::neighbours + edge, here.polygon);
                if (step == 0) continue;
                next.polygon = ADD32(here.polygon, step * GroundTriangle::bytes);
            }
            if (next.polygon == previous) {
                if (linked) frame.call(print, rom_text::repeated_walk_case, section, polygon);
                else frame.call(print, rom_text::repeated_walk_case_2);
                return false;
            }
            previous = here.polygon;
            here = next;
            return true;
        }
        return false;
    };

    for (;;) {
        const float height = frame.call_float(dot, plane, origin);
        const float slope = frame.call_float(dot, plane, direction);
        AT_W(distance) = wdc::guest::word((load_float(rdram, plane, plane_distance) - height) / slope);
        frame.call(scale, offset, direction, load_float(rdram, distance));
        frame.call(add, point, origin, offset);
        const int edges = here.outside(rdram, Reals(rdram, point), -0.1f);
        if (edges == 0) {
            here.store(rdram, car, probe);
            frame.call(copy_bytes, plane, plane, 4); // no effect
            return;
        }
        if (!cross_edge(edges)) return;
        here.load_corners(rdram);
        here.plane(frame, rdram, plane, frame.local(0xA4), frame.local(0x98));
    }
}

// ground_find_start_polygon(car, probe): finds the polygon below the car by trying
// every polygon of the track. Used to put a car on the grid.
extern "C" void ground_find_start_polygon(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    const int probe = int32_t(ctx->r5);
    wdc_require_guest_range(car, object_bytes, 4);
    wdc_require_guest_index(probe, probes);
    const wdc::guest::Frame frame(rdram, ctx, 0x108);
    const gpr start = frame.local(0xEC), fall = frame.local(0xFC), plane = frame.local(0xA8);
    const Reals point(rdram, frame.local(0x98));
    const gpr course = globals::track(rdram);
    wdc_require_guest_range(course, track_bytes, 4);
    wdc::guest::copy_words(rdram, start, car, Vec3::bytes);
    for (int32_t i = 0; i < int32_t(MEM_W(track_section_count, course)); ++i) {
        const gpr section = load_section(rdram, i);
        if (section == 0) continue;
        wdc_require_guest_range(section, section_bytes, 4);
        for (int32_t j = 0; j < int32_t(MEM_W(triangle_count, section)); ++j) {
            Triangle here{ADD32(MEM_W(triangles, section), j * GroundTriangle::bytes), section, {}};
            here.load_corners(rdram);
            here.plane(frame, rdram, plane, frame.local(0xC4), frame.local(0xB8));
            store_float(rdram, fall, Vec3::x, 0.0f);
            store_float(rdram, fall, Vec3::y, 0.0f);
            store_float(rdram, fall, Vec3::z, -1.0f);
            const float height = frame.call_float(dot, start, plane);
            const float slope = frame.call_float(dot, fall, plane);
            frame.call(scale_by, fall, (load_float(rdram, plane, plane_distance) - height) / slope);
            frame.call(add, point.at(0), start, fall);
            if (here.outside(rdram, point, -0.01f) != 0) continue;
            here.store(rdram, car, probe);
            frame.call(copy_bytes, ADD32(car, probe_plane + probe * plane_bytes), plane, plane_bytes);
            globals::ground_found(rdram) = 1;
            return;
        }
    }
}

// ground_impulse(car, arm, normal): an impulse at `arm` (car axes) along the
// ground's `normal` (world axes) that sends the point back at a twentieth of
// its approach speed. Nothing happens when it is already moving away.
extern "C" void ground_impulse(uint8_t* rdram, recomp_context* ctx) {
    const gpr at = ctx->r4, arm = ctx->r5, normal = ctx->r6;
    wdc_require_guest_range(at, object_bytes, 4);
    wdc_require_guest_range(arm, Vec3::bytes, 4);
    wdc_require_guest_range(normal, Vec3::bytes, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0xA8);
    const Reals car(rdram, at), point_velocity(rdram, frame.local(0x88));
    const gpr local_normal = frame.local(0x70), body = frame.local(0x9C), turn = frame.local(0x7C);
    const gpr impulse = frame.local(0x58), push = frame.local(0x4C), spin = frame.local(0x40);
    const gpr turning = car.at(angular_velocity), matrix = car.at(rotation), inertia = car.at(inverse_inertia);
    const auto measure = [&] { // velocity of the point, car axes
        frame.call(to_car, body, car.at(velocity), matrix);
        frame.call(cross, point_velocity.at(0), turning, arm);
        frame.call(add_to, point_velocity.at(0), body);
    };

    frame.call(to_car, local_normal, normal, matrix);
    measure();
    const float approach = frame.call_float(dot, local_normal, point_velocity.at(0));
    ctx->r2 = 0;
    if (approach >= 0.0f) return;

    frame.call(cross, turn, arm, local_normal);
    frame.call(to_world, turn, turn, inertia);
    frame.call(cross, turn, turn, arm);
    const float yielding = frame.call_float(dot, turn, local_normal);
    frame.call(scale, impulse, local_normal, -1.05f * approach / (car[inverse_mass] + yielding));
    frame.call(scale, push, impulse, float(car[inverse_mass]));
    frame.call(cross, turn, arm, impulse);
    frame.call(to_world, spin, turn, inertia);
    frame.call(add_to, body, push);
    frame.call(to_world, car.at(velocity), body, matrix);
    frame.call(add_to, turning, spin);

    // Debug report: velocity of the point, then its speed along the normal, now
    // and before. A double starts at an even argument word.
    using wdc::guest::high_word, wdc::guest::low_word;
    measure();
    const double x = point_velocity[Vec3::x], y = point_velocity[Vec3::y], z = point_velocity[Vec3::z];
    frame.call(print, rom_text::final_velocity_of_point_real_real_real, 0, high_word(x), low_word(x), high_word(y), low_word(y), high_word(z), low_word(z));
    const double after = frame.call_float(dot, local_normal, point_velocity.at(0));
    frame.call(print, rom_text::relative_to_ground_velocity_is_real, 0, high_word(after), low_word(after));
    frame.call(print, rom_text::was_real, 0, high_word(approach), low_word(approach));
    ctx->r2 = 1;
}

// suspension_hit_bottom(car): after a step, wheels pressed further than their
// travel bounce the car once, at their mean position and ground normal.
extern "C" void suspension_hit_bottom(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    wdc_require_guest_range(car, object_bytes, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0x88);
    const gpr arm = frame.local(0x7C), normal = frame.local(0x70);
    frame.call(set, arm, 0, 0, 0);
    frame.call(set, normal, 0, 0, 0);
    float count = 0.0f;
    for (int wheel = 0; wheel < wheels; ++wheel) {
        if (!(0.11f < load_float(rdram, car, compression + wheel * 4))) continue;
        frame.call(add_to, arm, ADD32(car, wheel_offset + wheel * Vec3::bytes));
        frame.call(add_to, normal, ADD32(car, ground_normal + wheel * Vec3::bytes));
        count += 1.0f;
    }
    if (count > 1.0f) {
        frame.call(scale_by, arm, 1.0f / count);
        frame.call(scale_by, normal, 1.0f / count);
        frame.call(normalize, normal);
    }
    if (count > 0.0f) frame.call(ground_impulse, car, arm, normal);
}

// ray_hit_level_ground(point, direction, out point, out normal, out distance):
// where a ray meets level ground at height 0. Nothing in the ROM calls it.
extern "C" void ray_hit_level_ground(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Vec3::bytes, 4);
    wdc_require_guest_range(ctx->r5, Vec3::bytes, 4);
    wdc_require_guest_range(ctx->r6, Vec3::bytes, 4);
    wdc_require_guest_range(ctx->r7, Vec3::bytes, 4);
    wdc_require_guest_range(wdc::guest::argument(rdram, ctx, 5), 4, 4);
    const gpr point = ctx->r4, direction = ctx->r5, hit = ctx->r6, normal = ctx->r7, distance = wdc::guest::argument(rdram, ctx, 5);
    const wdc::guest::Frame frame(rdram, ctx, 0x18);
    AT_W(distance) = wdc::guest::word(-load_float(rdram, point, Vec3::z) / load_float(rdram, direction, Vec3::z));
    frame.call(scale, hit, direction, load_float(rdram, distance));
    frame.call(add_to, hit, point);
    store_float(rdram, normal, Vec3::x, 0.0f);
    store_float(rdram, normal, Vec3::y, 0.0f);
    store_float(rdram, normal, Vec3::z, 1.0f);
}
