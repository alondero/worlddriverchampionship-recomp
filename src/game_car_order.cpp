#include "game_car_parts.h"
#include "guest_memory.h"
#include <algorithm>

extern "C" {
void car_order_point_is_nearer(uint8_t*, recomp_context*); // point, line: whether the point is nearer; v0
void car_order_sort(uint8_t*, recomp_context*); // (): sorts the cars and puts them in depth buckets
}

// The order of the cars. One depth bucket for a whole car is too coarse when two
// are side by side, so a car that overlaps others on screen shares the bucket of
// one behind it, and is drawn after it. Each car is a line on screen, from its
// leftmost corner to its rightmost. Scene's second pass, game thread.
namespace {
using namespace wdc::parts;
using wdc::guest::Frame;

constexpr int most_cars = 8;
constexpr gpr car_count = address(0x8007FA70);       // s32: cars put aside in this scene
constexpr gpr aside = address(0x800B4A10);           // u32[8]
constexpr gpr cars_behind = address(0x800B4A30);     // u32[8]: bits of the cars behind each, by place in `aside`
// Groups of cars that share a bucket, in the order they are drawn.
constexpr gpr members = address(0x800B4A50);         // u32[8][8]
constexpr gpr member_count = address(0x800B4B50);    // s32[8]
constexpr gpr group_bucket = address(0x800B4B70);    // s32[8]

constexpr int same_place = 19;       // buckets; cars farther apart than 6 metres are never sorted
constexpr int lights_farther = 6;    // buckets: a car's brake lights are drawn before what stands there
constexpr int none = -1;

struct Cars {
    uint8_t* rdram;
    const Frame& frame;
    int32_t count = 0;
    int groups = 0;
    int group_of[most_cars];

    void read_count() {
        count = MEM_W(0, car_count);
        wdc_require_guest_index(count, most_cars + 1);
    }
    gpr car(int i) const { return MEM_W(i * 4, aside); }
    int32_t get(int i, int field) const { return MEM_W(field, car(i)); }
    uint32_t behind(int i) const { return MEM_W(i * 4, cars_behind); }

    void compare(int i, int j) {
        if (std::abs(get(j, bucket) - get(i, bucket)) >= same_place) return;
        if (get(j, right_x) < get(i, left_x) || get(i, right_x) < get(j, left_x)) return;
        // The right end that is over the other line tells which is nearer.
        const bool i_ends_first = get(i, right_x) < get(j, right_x);
        const int point = i_ends_first ? i : j, line = i_ends_first ? j : i;
        const bool nearer = frame.call(car_order_point_is_nearer, ADD32(car(point), right_x), ADD32(car(line), left_x)) != 0;
        const int front = nearer ? point : line, back = nearer ? line : point;
        MEM_W(front * 4, cars_behind) = behind(front) | 1u << back;
        read_count();
    }

    void join(int i, int group) {
        const int32_t place = MEM_W(group * 4, member_count);
        wdc_require_guest_index(place, most_cars);
        MEM_W((group * most_cars + place) * 4, members) = int32_t(car(i));
        MEM_W(group * 4, member_count) = place + 1;
        group_of[i] = group;
    }
    void start_group(int i) {
        MEM_W(groups * 4, group_bucket) = get(i, bucket);
        join(i, groups++);
    }

    // Whether every car behind this one has its group; then it joins the nearest
    // of those groups that is not farther than the car, or starts its own.
    bool settle(int i) {
        int32_t nearest = get(i, bucket);
        int group = none;
        for (int other = 0; other < count; ++other) {
            if (!(behind(i) & 1u << other)) continue;
            const int its = group_of[other];
            if (its == none) return false;
            if (int32_t(MEM_W(its * 4, group_bucket)) < nearest) continue;
            group = its;
            nearest = MEM_W(its * 4, group_bucket);
        }
        if (group == none) start_group(i);
        else join(i, group);
        return true;
    }

    void sort() {
        read_count();
        for (int i = 0; i < count; ++i) MEM_W(i * 4, cars_behind) = 0;
        for (int i = 0; i < count; ++i)
            for (int j = i + 1; j < count; ++j) compare(i, j);
        for (int i = 0; i < count; ++i) {
            group_of[i] = none;
            MEM_W(i * 4, member_count) = 0;
        }
        int left_over = count;
        const auto each_left_over = [&](auto done) {
            for (int i = 0; i < count; ++i)
                if (group_of[i] == none && done(i)) --left_over;
        };
        each_left_over([&](int i) { return behind(i) == 0 && (start_group(i), true); });
        while (left_over != 0) {
            const int before = left_over;
            each_left_over([&](int i) { return settle(i); });
            // Cars that are each behind the other in a circle go by themselves.
            if (left_over == before) each_left_over([&](int i) { return start_group(i), true; });
        }
    }

    // Links a chain of packets behind the last one in a bucket.
    void append(int32_t to, gpr of_car, int chain, int end) const {
        if (int32_t(ADD32(of_car, chain)) == int32_t(MEM_W(end, of_car))) return;
        const gpr last = ADD32(MEM_W(0, polygon::bucket_tails), uint32_t(to) * 4);
        MEM_W(0, MEM_W(0, last)) = MEM_W(chain, of_car);
        MEM_W(0, last) = MEM_W(end, of_car);
    }
    void draw() const {
        for (int group = 0; group < groups; ++group) {
            const int32_t own = MEM_W(group * 4, group_bucket), lights = std::max(own - lights_farther, 0);
            for (int i = 0; i < int32_t(MEM_W(group * 4, member_count)); ++i) {
                const gpr member = MEM_W((group * most_cars + i) * 4, members);
                append(own, member, body_chain, body_end);
                append(lights, member, light_chain, light_end);
            }
        }
    }
};
}

// car_order_point_is_nearer(point, line): whether a point is nearer than a line from
// left to right at its x; s32 x and depth, two points for the line. Not when the
// line is a single column.
extern "C" void car_order_point_is_nearer(uint8_t* rdram, recomp_context* ctx) {
    const gpr point = ctx->r4, line = ctx->r5;
    const int32_t x = MEM_W(0, line), width = uint32_t(MEM_W(8, line)) - uint32_t(x);
    ctx->r2 = 0;
    if (width == 0) return;
    const uint32_t depth = MEM_W(4, line), change = uint32_t(MEM_W(0xC, line)) - depth;
    const int32_t part = int32_t(change * (uint32_t(MEM_W(0, point)) - uint32_t(x))) / width;
    ctx->r2 = int32_t(MEM_W(4, point)) < int32_t(depth + uint32_t(part));
}

// car_order_sort(): puts the packets of the cars put aside in the depth
// buckets, those that hide others on screen after them.
extern "C" void car_order_sort(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0xC0);
    Cars cars{rdram, frame};
    cars.sort();
    cars.draw();
}

// car_order_draw(draw): draws the cars that were put aside. Nothing uses the
// argument.
extern "C" void car_order_draw(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    ctx->r4 = 0;
    frame.call(car_order_sort);
}

// car_order_forget(): forgets the cars that were put aside.
extern "C" void car_order_forget(uint8_t* rdram, recomp_context*) {
    MEM_W(0, car_count) = 0;
}

// car_order_put_aside(car): puts a car aside; car_order_sort draws it.
extern "C" void car_order_put_aside(uint8_t* rdram, recomp_context* ctx) {
    const int32_t place = MEM_W(0, car_count);
    wdc_require_guest_index(place, most_cars);
    MEM_W(place * 4, aside) = int32_t(ctx->r4);
    MEM_W(0, car_count) = place + 1;
}
