#include "car_dynamics.h"
#include "guest_memory.h"

extern "C" void ground_impulse(uint8_t*, recomp_context*);

// The ground under a car: which track polygon each probe stands on, and the
// jolt when the suspension runs out of travel. A track is a table of sections;
// a section starts with its polygons, their count, its vertices and, at +0x10,
// links to polygons of other sections. Game thread.
namespace {
using namespace wdc::dynamics;
constexpr gpr track = address(0x800821B0);
constexpr int track_sections = 0x20, track_section_count = 0x24; // u32 table, s32
constexpr int track_bytes = 0x28, section_bytes = 0x14;
constexpr int vertex_bytes = 20;                                 // starts with float32 x, y, z
constexpr int link_bytes = 12;                                   // three {s16 section, s16 polygon}, -1 for none
constexpr gpr unloaded_text = address(0x8009A840);
constexpr gpr repeated_link_text = address(0x8009A854), repeated_text = address(0x8009A868);
constexpr gpr point_text = address(0x8009A8F4), speed_text = address(0x8009A928), previous_text = address(0x8009A950);
constexpr gpr ground_found = address(0x8007E824); // s32

// Entry of the track's section table, 0 when that section is not loaded.
gpr load_section(uint8_t* rdram, int32_t index) {
    const gpr course = MEM_W(0, track);
    wdc_require_guest_range(course, track_bytes, 4);
    const gpr entry = ADD32(MEM_W(track_sections, course), index * 4);
    wdc_require_guest_range(entry, 4, 4);
    return MEM_W(0, entry);
}

struct Triangle {
    gpr polygon, section, corner[3];

    void load_corners(uint8_t* rdram) {
        wdc_require_guest_range(polygon, polygon_bytes, 2);
        wdc_require_guest_range(section, section_bytes, 4);
        for (int i = 0; i < 3; ++i)
            corner[i] = ADD32(MEM_HU(i * 2, polygon) * vertex_bytes, MEM_W(8, section));
    }
    // Remembers the triangle under a probe.
    void store(uint8_t* rdram, gpr car, int probe) const {
        MEM_W(probe_polygon + probe * 4, car) = polygon;
        MEM_W(probe_section + probe * 4, car) = section;
        for (int i = 0; i < 3; ++i) MEM_W(probe_corners + i * 0x14 + probe * 4, car) = corner[i];
    }
    // Bit i is set when the point lies outside edge i, seen from above.
    int outside(uint8_t* rdram, const Reals& point, float tolerance) const {
        int edges = 0;
        for (int i = 0; i < 3; ++i) {
            wdc_require_guest_range(corner[i], 12, 4);
            wdc_require_guest_range(corner[(i + 1) % 3], 12, 4);
            const Reals a(rdram, corner[i]), b(rdram, corner[(i + 1) % 3]);
            if ((point[4] - a[4]) * (b[0] - a[0]) + (a[4] - b[4]) * (point[0] - a[0]) < tolerance) edges |= 1 << i;
        }
        return edges;
    }
    // Plane as a unit normal and its distance, using two stack vectors.
    void plane(const wdc::guest::Frame& frame, uint8_t* rdram, gpr out, gpr first, gpr second) const {
        frame.call(subtract, first, corner[1], corner[0]);
        frame.call(subtract, second, corner[2], corner[0]);
        frame.call(cross, out, first, second);
        frame.call(normalize, out);
        store_float(rdram, out, 0xC, frame.call_float(dot, out, corner[0]));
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
    const gpr point = MEM_W(0x10, ctx->r29), distance = MEM_W(0x14, ctx->r29);
    wdc_require_guest_range(car, object_bytes, 4);
    wdc_require_guest_index(probe, probes);
    wdc_require_guest_range(origin, 12, 4);
    wdc_require_guest_range(direction, 12, 4);
    wdc_require_guest_range(point, 12, 4);
    wdc_require_guest_range(distance, 4, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0x118);
    const gpr plane = ADD32(car, probe_plane + probe * 16), offset = frame.local(0xE0);
    Triangle here{MEM_W(probe_polygon + probe * 4, car), MEM_W(probe_section + probe * 4, car), {}};
    for (int i = 0; i < 3; ++i) here.corner[i] = MEM_W(probe_corners + i * 0x14 + probe * 4, car);

    // Moves to the neighbour across the first open edge; false ends the walk.
    gpr previous = 0;
    const auto cross_edge = [&](int edges) {
        for (int edge = 0; edge < 3; ++edge) {
            if (!(edges >> edge & 1)) continue;
            wdc_require_guest_range(here.polygon, polygon_bytes);
            Triangle next = here;
            int32_t section = 0, polygon = 0;
            const bool linked = int8_t(MEM_B(8, here.polygon)) == -0x80; // on the border of its section
            if (linked) {
                wdc_require_guest_range(here.section, section_bytes, 4);
                const gpr link = ADD32(MEM_W(0x10, here.section), MEM_H(6, here.polygon) * link_bytes + edge * 4);
                wdc_require_guest_range(link, 4, 2);
                section = MEM_H(0, link);
                polygon = MEM_H(2, link);
                if (section == -1 || polygon == -1) continue;
                next.section = load_section(rdram, section);
                if (next.section == 0) {
                    frame.call(print, unloaded_text, section, polygon);
                    continue;
                }
                wdc_require_guest_range(next.section, section_bytes, 4);
                next.polygon = ADD32(MEM_W(0, next.section), polygon * polygon_bytes);
            } else {
                const int32_t step = MEM_B(6 + edge, here.polygon);
                if (step == 0) continue;
                next.polygon = ADD32(here.polygon, step * polygon_bytes);
            }
            if (next.polygon == previous) {
                if (linked) frame.call(print, repeated_link_text, section, polygon);
                else frame.call(print, repeated_text);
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
        store_float(rdram, distance, 0, (load_float(rdram, plane, 0xC) - height) / slope);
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
    const gpr course = MEM_W(0, track);
    wdc_require_guest_range(course, track_bytes, 4);
    wdc::guest::copy_words(rdram, start, car, 12);
    for (int32_t i = 0; i < int32_t(MEM_W(track_section_count, course)); ++i) {
        const gpr section = load_section(rdram, i);
        if (section == 0) continue;
        wdc_require_guest_range(section, section_bytes, 4);
        for (int32_t j = 0; j < int32_t(MEM_W(4, section)); ++j) {
            Triangle here{ADD32(MEM_W(0, section), j * polygon_bytes), section, {}};
            here.load_corners(rdram);
            here.plane(frame, rdram, plane, frame.local(0xC4), frame.local(0xB8));
            store_float(rdram, fall, 0, 0.0f);
            store_float(rdram, fall, 4, 0.0f);
            store_float(rdram, fall, 8, -1.0f);
            const float height = frame.call_float(dot, start, plane);
            const float slope = frame.call_float(dot, fall, plane);
            frame.call(scale_by, fall, (load_float(rdram, plane, 0xC) - height) / slope);
            frame.call(add, point.at(0), start, fall);
            if (here.outside(rdram, point, -0.01f) != 0) continue;
            here.store(rdram, car, probe);
            frame.call(copy_bytes, ADD32(car, probe_plane + probe * 16), plane, 0x10);
            MEM_W(0, ground_found) = 1;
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
    wdc_require_guest_range(arm, 12, 4);
    wdc_require_guest_range(normal, 12, 4);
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
    const double x = point_velocity[0], y = point_velocity[4], z = point_velocity[8];
    frame.call(print, point_text, 0, high_word(x), low_word(x), high_word(y), low_word(y), high_word(z), low_word(z));
    const double after = frame.call_float(dot, local_normal, point_velocity.at(0));
    frame.call(print, speed_text, 0, high_word(after), low_word(after));
    frame.call(print, previous_text, 0, high_word(approach), low_word(approach));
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
        frame.call(add_to, arm, ADD32(car, wheel_offset + wheel * 12));
        frame.call(add_to, normal, ADD32(car, ground_normal + wheel * 12));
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
    wdc_require_guest_range(ctx->r4, 12, 4);
    wdc_require_guest_range(ctx->r5, 12, 4);
    wdc_require_guest_range(ctx->r6, 12, 4);
    wdc_require_guest_range(ctx->r7, 12, 4);
    wdc_require_guest_range(MEM_W(0x10, ctx->r29), 4, 4);
    const gpr point = ctx->r4, direction = ctx->r5, hit = ctx->r6, normal = ctx->r7, distance = MEM_W(0x10, ctx->r29);
    const wdc::guest::Frame frame(rdram, ctx, 0x18);
    store_float(rdram, distance, 0, -load_float(rdram, point, 8) / load_float(rdram, direction, 8));
    frame.call(scale, hit, direction, load_float(rdram, distance));
    frame.call(add_to, hit, point);
    store_float(rdram, normal, 0, 0.0f);
    store_float(rdram, normal, 4, 0.0f);
    store_float(rdram, normal, 8, 1.0f);
}
