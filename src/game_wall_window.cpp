#include "car_dynamics.h"
#include "game_car.h"
#include "guest_memory.h"

extern "C" {
void wall_window_drop_front(uint8_t*, recomp_context*);
void wall_window_drop_back(uint8_t*, recomp_context*);
void wall_window_add_back(uint8_t*, recomp_context*);
void wall_window_add_front(uint8_t*, recomp_context*);
void wall_window_start(uint8_t*, recomp_context*);
void wall_window_follow_car(uint8_t*, recomp_context*);
}

// The walls a car can hit: those of the track segments from 10 m behind it to
// 10 m ahead. They sit in a ring of 50 in the dynamics object, in track order,
// and enter and leave at its ends as the car moves. Game thread.
//
// The course line is a list of sections: +0x00 next, +0x04 previous, +0x08 s32
// segment count, +0x24 wall lists, +0x28 segments of 0x18 bytes. A segment has
// its length in metres at +0x0C (float32) and at +0x14 a u16 index into the
// section's wall lists. A wall list is s16: a mesh number, pairs of vertices
// ended by -1, further meshes, and a final -1.
//
// Dropping a segment brings the ring position back into range only once, as in
// the ROM, so a segment may have at most 50 walls. The window as a whole must
// have fewer, because a full ring would read as an empty one. A position that
// leaves the ring stops the game instead of reaching other memory.
namespace {
using namespace wdc::dynamics;
using wdc::guest::Frame;

constexpr gpr track = address(0x800821B0);              // track data; +0x20 mesh table
constexpr gpr earliest_text = address(0x8009A87C);
constexpr int next_section = 0x00, previous_section = 0x04, segment_count = 0x08, wall_lists = 0x24;
constexpr int segments = 0x28, segment_bytes = 0x18, segment_length = 0x0C, segment_walls = 0x14;
constexpr int mesh_vertices = 0x08, vertex_bytes = 0x14;
constexpr int wall_end = 0x0C, wall_line_kind = 0x28, wall_last_kind = 0x2C;
constexpr float margin = 10.0f;                         // metres of track kept on each side

// Car record fields.
constexpr int course_section = 0x3C4, course_segment = 0x3C8; // guest pointer, s32
constexpr int along_segment = 0x3CC, travelled = 0xA2C;       // float32 metres; travelled is per sample

// The ends of the window in the dynamics object: section, segment, and the
// distance from the car to the far edge of that segment. At the back the
// distance is to the segment's front edge.
constexpr int back = 0xCDC, front = 0xCE8;
constexpr int end_segment = 4, end_distance = 8;

// Address of a segment. Place keeps its number within the section's count.
gpr find_segment(gpr section, int32_t segment) {
    wdc_require_guest_range(section, segments, 4);
    wdc_require_guest_index(segment, INT32_MAX);
    wdc_require_guest_array(ADD32(section, segments), int64_t(segment) + 1, segment_bytes, 4);
    return ADD32(section, segments + segment * segment_bytes);
}

// A place on the course line, which is a loop.
struct Place {
    uint8_t* rdram;
    gpr section;
    int32_t segment;

    float length() const { return load_float(rdram, find_segment(section, segment), segment_length); }
    void forward() {
        wdc_require_guest_range(section, segments, 4);
        if (++segment == int32_t(MEM_W(segment_count, section))) {
            section = MEM_W(next_section, section);
            segment = 0;
        }
    }
    void backward() {
        wdc_require_guest_range(section, segments, 4);
        if (--segment < 0) {
            section = MEM_W(previous_section, section);
            wdc_require_guest_range(section, segments, 4);
            segment = int32_t(MEM_W(segment_count, section)) - 1;
        }
    }
};

Place load_place(uint8_t* rdram, gpr car, int end) {
    return {rdram, gpr(MEM_W(end, car)), int32_t(MEM_W(end + end_segment, car))};
}
void store_place(uint8_t* rdram, gpr car, int end, const Place& place, float distance) {
    MEM_W(end, car) = place.section;
    MEM_W(end + end_segment, car) = place.segment;
    store_float(rdram, car, end + end_distance, distance);
}

// Calls mesh(number) for each mesh with walls in a segment, then wall(start
// vertex, end vertex) for each wall on it.
template <typename Mesh, typename Wall>
void each_wall(uint8_t* rdram, gpr section, int32_t segment, Mesh mesh, Wall wall) {
    const int first = MEM_HU(segment_walls, find_segment(section, segment));
    gpr at = ADD32(MEM_W(wall_lists, section), first * 2);
    const auto next = [&] {
        wdc_require_guest_range(at, 2, 2);
        const int value = MEM_H(0, at);
        at = ADD32(at, 2);
        return value;
    };
    for (int number; (number = next()) >= 0;) {
        mesh(number);
        for (int start; (start = next()) >= 0;) wall(start, next());
    }
}
constexpr auto any_mesh = [](int) {};

gpr find_mesh(uint8_t* rdram, int number) {
    const gpr data = MEM_W(0, track);
    wdc_require_guest_range(data, 0x24, 4);
    const gpr entry = ADD32(MEM_W(0x20, data), number * 4);
    wdc_require_guest_range(entry, 4, 4);
    return MEM_W(0, entry);
}
void write_wall(const Frame& frame, uint8_t* rdram, gpr car, int32_t slot, gpr shape, int start, int end) {
    wdc_require_guest_index(slot, contact_capacity);
    wdc_require_guest_range(shape, mesh_vertices + 4, 4);
    const gpr at = ADD32(car, contacts + slot * contact_bytes);
    MEM_W(wall_line_kind, at) = -1;
    MEM_W(wall_last_kind, at) = -1;
    frame.call(copy, at, ADD32(MEM_W(mesh_vertices, shape), start * vertex_bytes));
    frame.call(copy, ADD32(at, wall_end), ADD32(MEM_W(mesh_vertices, shape), end * vertex_bytes));
}
}

// wall_window_drop_front(car, section, segment): drops a segment's walls at the front.
extern "C" void wall_window_drop_front(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, object_bytes, 4);
    const gpr car = ctx->r4;
    each_wall(rdram, ctx->r5, ctx->r6, any_mesh, [&](int, int) { MEM_W(contact_end, car) -= 1; });
    if (MEM_W(contact_end, car) < 0) MEM_W(contact_end, car) += contact_capacity;
    wdc_require_guest_index(int32_t(MEM_W(contact_end, car)), contact_capacity);
}

// wall_window_drop_back(car, section, segment): drops a segment's walls at the back.
extern "C" void wall_window_drop_back(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, object_bytes, 4);
    const gpr car = ctx->r4;
    each_wall(rdram, ctx->r5, ctx->r6, any_mesh, [&](int, int) { MEM_W(contact_first, car) += 1; });
    if (MEM_W(contact_first, car) >= contact_capacity) MEM_W(contact_first, car) -= contact_capacity;
    wdc_require_guest_index(int32_t(MEM_W(contact_first, car)), contact_capacity);
}

// wall_window_add_back(car, section, segment): adds a segment's walls at the back.
extern "C" void wall_window_add_back(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, object_bytes, 4);
    const gpr car = ctx->r4;
    const Frame frame(rdram, ctx, 0x40);
    gpr shape = 0;
    each_wall(rdram, ctx->r5, ctx->r6, [&](int number) { shape = find_mesh(rdram, number); }, [&](int start, int end) {
        int32_t slot = int32_t(MEM_W(contact_first, car)) - 1;
        if (slot < 0) slot += contact_capacity;
        MEM_W(contact_first, car) = slot;
        write_wall(frame, rdram, car, slot, shape, start, end);
    });
}

// wall_window_add_front(car, section, segment): adds a segment's walls at the front.
extern "C" void wall_window_add_front(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, object_bytes, 4);
    const gpr car = ctx->r4;
    const Frame frame(rdram, ctx, 0x40);
    gpr shape = 0;
    each_wall(rdram, ctx->r5, ctx->r6, [&](int number) { shape = find_mesh(rdram, number); }, [&](int start, int end) {
        write_wall(frame, rdram, car, MEM_W(contact_end, car), shape, start, end);
        int32_t slot = int32_t(MEM_W(contact_end, car)) + 1;
        if (slot >= contact_capacity) slot -= contact_capacity;
        MEM_W(contact_end, car) = slot;
    });
}

// wall_window_start(car record): fills the window on the starting grid with the
// car's own segment, the one before and the one after. The ring starts empty.
extern "C" void wall_window_start(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    const gpr record = ctx->r4, car = ADD32(record, in_car_record);
    const Frame frame(rdram, ctx, 0x50);
    Place place{rdram, gpr(MEM_W(course_section, record)), int32_t(MEM_W(course_segment, record))};
    const auto add = [&] { frame.call(wall_window_add_front, car, place.section, place.segment); };
    place.backward();
    frame.call(print, earliest_text, place.section, place.segment);
    add();
    store_place(rdram, car, back, place, load_float(rdram, record, along_segment));
    place.forward();
    add();
    float ahead = place.length() - load_float(rdram, record, along_segment);
    place.forward();
    add();
    ahead += place.length();
    store_place(rdram, car, front, place, ahead);
}

// wall_window_follow_car(car record): moves the window along with the car.
extern "C" void wall_window_follow_car(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    const gpr record = ctx->r4, car = ADD32(record, in_car_record);
    const Frame frame(rdram, ctx, 0x40);
    const auto moved = [&] { return load_float(rdram, record, travelled); };
    const auto change = [&](recomp_func_t* function, const Place& place) {
        frame.call(function, car, place.section, place.segment);
    };
    const auto distance = [&](int end) { return load_float(rdram, car, end + end_distance); };

    if (moved() >= 0.0f) {
        Place place = load_place(rdram, car, back);
        float behind = distance(back) + moved();
        while (behind > margin) {
            change(wall_window_drop_back, place);
            place.forward();
            behind -= place.length();
        }
        store_place(rdram, car, back, place, behind);
        place = load_place(rdram, car, front);
        float ahead = distance(front) - moved();
        while (ahead < margin) {
            place.forward();
            ahead += place.length();
            change(wall_window_add_front, place);
        }
        store_place(rdram, car, front, place, ahead);
        return;
    }
    Place place = load_place(rdram, car, front);
    float ahead = distance(front) - moved();
    while (ahead - place.length() > margin) {
        change(wall_window_drop_front, place);
        ahead -= place.length();
        place.backward();
    }
    store_place(rdram, car, front, place, ahead);
    place = load_place(rdram, car, back);
    float behind = distance(back) + moved();
    while (behind + place.length() < margin) {
        behind += place.length();
        place.backward();
        change(wall_window_add_back, place);
    }
    store_place(rdram, car, back, place, behind);
}
