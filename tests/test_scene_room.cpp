// What the scene draws, in frames whose memory runs out. In the first pass each
// thing is queued whole, as in a roomy frame, or not at all, and what the frame
// still needs is left. So is in the second, where packets are added one by one.
// Runs the recovered draws on the recovered allocators; needs no ROM.
#undef NDEBUG
#include "guest_globals.h"
#include "guest_layouts.h"
#include "game_car_parts.h"
#include "game_scene_room.h"
#include "game_visibility.h"
#include "guest_call.h"
#include <cassert>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <vector>

extern "C" {
void smoke_queue_car(uint8_t*, recomp_context*); // smoke, first pass
void smoke_build_puff_squares(uint8_t*, recomp_context*); // smoke, second pass
void car_queue_draw(uint8_t*, recomp_context*); // car
void course_object_draw(uint8_t*, recomp_context*); // course object
void sky_draw(uint8_t*, recomp_context*); // sky, first pass
void tire_mark_draw(uint8_t*, recomp_context*); // tire mark
void track_section_draw(uint8_t*, recomp_context*); // track section
void polygon_bucket_sky(uint8_t*, recomp_context*); // sky, second pass
void car_faces_to_packets(uint8_t*, recomp_context*); // faces of a car's part
void reflection_add_job(uint8_t*, recomp_context*); // reflections of a car's part
void car_make_packets(uint8_t*, recomp_context*); // car, second pass
void packet_append_lists_at_tail(uint8_t*, recomp_context*); // adds a packet without vertices
void draw_memory_display_list(uint8_t*, recomp_context*); // display list, second pass
void do_break(uint32_t) { std::abort(); }
recomp_func_t* get_function(int32_t) { std::abort(); }
int complaints = 0;
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*) { ++complaints; }
// Outside what is queued: the draw list, sounds, and the shadow's shape.
void scene_append_draw(uint8_t*, recomp_context*) {}
void car_sound_release(uint8_t*, recomp_context*) {}
void car_sound_update_events(uint8_t*, recomp_context*) {}
void car_shadow_place_and_shape(uint8_t*, recomp_context*) {}
void wdc_invalidate_cache(uint8_t*, recomp_context*) {}
void car_order_put_aside(uint8_t*, recomp_context*) {} // puts a car aside to be sorted
void osRecvMesg_recomp(uint8_t*, recomp_context* ctx) { ctx->r2 = 0; } // the RSP is done
// The glows of a car's lights: for each a list and a packet behind the car's last.
void car_light_glows(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    const wdc::guest::Frame frame(rdram, ctx, 0x18);
    for (int i = 0; i < 4; ++i) {
        const gpr list = frame.call(draw_memory_display_list, 2);
        frame.call(packet_append_lists_at_tail, ADD32(car, layout::Car::body_end), 0, list, 0);
    }
}
#define UNREACHED(name) void name(uint8_t*, recomp_context*) { std::abort(); }
UNREACHED(frame_callback_is_set) UNREACHED(cartridge_unpack_file) UNREACHED(rotation_from_angles)
UNREACHED(triangle_blend_colors) UNREACHED(course_sound_request) UNREACHED(polygon_clip_and_add)
UNREACHED(glow_place) UNREACHED(profiler_start_span) UNREACHED(profiler_open_span_color) UNREACHED(profiler_return_to_color)
UNREACHED(fault_note_failed_check) UNREACHED(sdk_sinf) UNREACHED(sdk_cosf)
}

namespace {
using wdc::guest::address, wdc::guest::store_float;
namespace polygon = wdc::polygon;
constexpr uint32_t start = 0x80200000, roomy_top = 0x80240000, stack = 0x80700000; // the frame's memory
constexpr gpr scene = address(0x800ABE40), camera = address(0x80100000), track = address(0x80101000);
constexpr gpr car = address(0x80110000), car_model = address(0x80112000), thing = address(0x80114000);
constexpr gpr joints = address(0x80115000), models = address(0x80118000), points = address(0x80120000), props = address(0x80116000);
std::vector<uint8_t> initial(0x800000), roomy, tight;

// A model with that many points and normals.
gpr model(uint8_t* rdram, int number, int count) {
    const gpr at = models + number * 0x40;
    MEM_W(0x0, at) = MEM_W(0x20, at) = int32_t(points);
    MEM_W(0x4, at) = MEM_W(0x24, at) = count;
    return int32_t(at);
}

void prepare() {
    uint8_t* rdram = initial.data();
    for (int i = 0; i < 4; ++i) { // the views of two players and their mirrors
        MEM_W(0x64, scene + i * 0x1418) = 1;
        store_float(rdram, scene + i * 0x1418, 0x60, 384.0f);
    }
    store_float(rdram, scene, 0x98, 100.0f);
    MEM_W(0, address(0x8007E570)) = int32_t(scene);
    MEM_W(0, address(0x8007ED6C)) = int32_t(camera);
    store_float(rdram, camera, 0, 1.0f);
    store_float(rdram, camera, 0x7C, 1.0f);
    MEM_W(0, address(0x800821B0)) = int32_t(track);
    // Matrices in the RSP's form; only their place matters.
    for (uint32_t at : {0x8007E924u, 0x8007E928u, 0x8007ED68u, 0x8007E8D4u}) MEM_W(0, address(at)) = int32_t(points);

    for (uint32_t on : {0x8007D808u, 0x8007D7F4u, 0x8007DF78u, 0x8007DF6Cu}) MEM_W(0, address(on)) = 1;
    MEM_W(0, car) = int32_t(car_model);
    store_float(rdram, car, 0x624, 10.0f);
    MEM_W(0x2F4, car) = int32_t(points); // the triangle under it
    MEM_W(0x9FC, car) = 1;               // its light is known
    MEM_W(0xF4, car_model) = model(rdram, 0, 417);
    for (int i = 0; i < 8; ++i) MEM_W(0x2C4 + i * 0x10, car_model) = model(rdram, 1 + i, 20 + i);
    MEM_W(0x65C, car) = MEM_W(0x694, car) = model(rdram, 9, 24);

    MEM_W(0xC, track) = model(rdram, 10, 230);
    MEM_W(0x8, thing) = model(rdram, 11, 647);
    MEM_B(0x1E, thing) = 5;
    MEM_W(0x18, thing) = int32_t(props);
    for (int i = 0; i < 5; ++i) MEM_W(i * 0x10, props) = model(rdram, 12 + i, i * 30);
    // As a course object, a joint with two groups of points and three children.
    MEM_W(0x0, thing) = model(rdram, 17, 300);
    MEM_W(0x10, thing) = int32_t(joints);
    MEM_W(0x28, joints) = int32_t(joints + 0x400);
    MEM_W(0x2C, joints) = 3;
    for (int i = 0; i < 4; ++i) {
        const gpr joint = joints + i * 0x40, groups = joints + 0x500 + i * 0x20;
        MEM_W(i * 4, joints + 0x400) = int32_t(joint + 0x40);
        MEM_W(0x30, joint) = int32_t(groups);
        MEM_W(0x34, joint) = 2;
        for (int group = 0; group < 2; ++group) {
            MEM_H(group * 8, groups) = i * 70 + group * 33;
            MEM_H(group * 8 + 2, groups) = 33;
        }
    }
}

// Runs a body in a frame with `room` bytes left between the cursors.
void run(std::vector<uint8_t>& memory, recomp_func_t* body, uint32_t end, uint32_t taken, std::initializer_list<gpr> arguments) {
    memory = initial;
    uint8_t* rdram = memory.data();
    for (uint32_t at = start - 0x1000; at < roomy_top; at += 4) MEM_W(0, address(at)) = 0x5A5A5A5A;
    MEM_W(0, address(0x8007ED40)) = MEM_W(0, address(0x8007ED84)) = int32_t(end);
    MEM_W(0, address(0x8007FE70)) = MEM_W(0, address(0x8007FE74)) = int32_t(taken);
    recomp_context ctx{};
    ctx.f_odd = &ctx.f0.u32h;
    ctx.r29 = address(stack);
    gpr* next = &ctx.r4;
    for (gpr argument : arguments) *next++ = argument;
    complaints = 0;
    body(rdram, &ctx);
    assert(uint32_t(ctx.r29) == stack);
}
uint32_t word(std::vector<uint8_t>& memory, uint32_t at) {
    uint8_t* rdram = memory.data();
    return MEM_W(0, address(at));
}

void first_pass(const char* name, recomp_func_t* body, gpr argument) {
    run(roomy, body, start, roomy_top, {argument});
    const uint32_t commands = word(roomy, 0x8007ED40) - start, data = roomy_top - word(roomy, 0x8007FE70);
    const uint32_t reserved = wdc::scene::reserved_bytes(initial.data()), needed = commands + data;
    assert(complaints == 0 && commands > 0 && data > 0);
    // Four tables of 1152 bucket ends.
    assert(reserved > 4 * 1152 * 4);
    int drawn = 0, left_out = 0;
    uint32_t smallest = ~0u;
    const auto check = [&](uint32_t room) {
        const uint32_t end = roomy_top - room;
        run(tight, body, end, roomy_top, {argument});
        const uint32_t new_end = word(tight, 0x8007ED40), new_taken = word(tight, 0x8007FE70);
        if (new_end == end && new_taken == roomy_top) {
            ++left_out;
            assert(complaints == 1 && smallest == ~0u);
            for (uint32_t at = start - 0x1000; at < roomy_top; at += 4) assert(word(tight, at) == 0x5A5A5A5A);
            return;
        }
        ++drawn;
        smallest = std::min(smallest, room);
        assert(complaints == 0 && new_end == end + commands && new_taken == roomy_top - data);
        assert(new_taken - new_end > reserved);
        for (uint32_t at = 0; at < commands; at += 4) assert(word(tight, end + at) == word(roomy, start + at));
        for (uint32_t at = new_taken; at < roomy_top; at += 4) assert(word(tight, at) == word(roomy, at));
        for (uint32_t at = new_end; at < new_taken; at += 4) assert(word(tight, at) == 0x5A5A5A5A);
    };
    for (uint32_t room : {0u, 8u, needed / 2, needed, needed + 0x40}) check(room);
    for (uint32_t room = needed + reserved - 0x40; room <= needed + reserved + 0x280; room += 0x20) check(room & ~7u);
    // Nothing that fits by more than the rounding is left out.
    assert(drawn > 0 && left_out > 5 && smallest <= needed + reserved + 0x200);
    std::cout << name << ": " << needed << " bytes, asked for " << smallest - reserved - needed << " more\n";
}

// Runs a second-pass body with room for ever more of its packets. It leaves `kept`
// bytes free, and has all its packets once there are `spare` more than they take.
void second_pass(const char* name, recomp_func_t* body, std::initializer_list<gpr> arguments, uint32_t kept,
                 const std::function<uint32_t(std::vector<uint8_t>&)>& cursor, uint32_t spare = 0,
                 const std::function<void(std::vector<uint8_t>&)>& check = {}) {
    run(roomy, body, start, roomy_top, arguments);
    const uint32_t lowest = cursor(roomy), needed = roomy_top - lowest;
    assert(needed > 0x200 && complaints == 0);
    int partial = 0;
    for (uint32_t more = 0; more <= needed + spare + 0x80; more += 0x18) {
        const uint32_t room = kept + more;
        const uint32_t end = roomy_top - room;
        run(tight, body, end, roomy_top, arguments);
        const uint32_t reached = cursor(tight);
        assert(reached == roomy_top || reached > end + kept);
        assert(reached >= lowest && (room <= needed + kept + spare + 0x10 || reached == lowest));
        for (uint32_t at = start - 0x1000; at < reached; at += 4) assert(word(tight, at) == 0x5A5A5A5A);
        if (check && reached != roomy_top) check(tight);
        partial += reached != roomy_top && reached != lowest;
    }
    assert(partial > 0);
    std::cout << name << ": " << needed << " bytes of packets, " << partial << " partly filled frames\n";
}
}

int main() {
    prepare();
    { // A model that is not there has no points, whatever low memory holds.
        uint8_t* rdram = initial.data();
        const gpr none = address(0x80117000);
        MEM_W(0x4, address(0x80000000)) = 0x100000;
        assert(wdc::scene::model_bytes(rdram, none) == 0);
        assert(wdc::scene::count_at(rdram, MEM_W(0, none), 0x24) == 0);
    }
    first_pass("section", track_section_draw, thing);
    first_pass("object", course_object_draw, thing);
    first_pass("car", car_queue_draw, car);
    first_pass("sky", sky_draw, address(0x800821B0));

    uint8_t* rdram = initial.data();
    // A tire mark and a car's smoke begin with their model's address.
    MEM_W(0, thing) = model(rdram, 20, 64);
    for (int i = 1; i < 8; ++i) MEM_W(i * 4, thing) = 0;
    MEM_W(0x18, thing) = 1; // one puff
    first_pass("tire mark", tire_mark_draw, thing);
    first_pass("smoke", smoke_queue_car, thing);

    // Tire marks and smoke are drawn within 128 units, more with more distance.
    for (recomp_func_t* body : {tire_mark_draw, smoke_queue_car}) {
        const auto drawn = [&](int distance, int away) {
            uint8_t* rdram = initial.data();
            wdc::visibility::configure(false, false, distance);
            MEM_W(0x4, thing) = away << 16;
            run(roomy, body, start, roomy_top, {thing});
            return word(roomy, 0x8007FE70) != roomy_top;
        };
        assert(drawn(1, 128) && !drawn(1, 129) && drawn(2, 129) && drawn(2, 256) && !drawn(2, 257));
        assert(drawn(8, 1024) && !drawn(8, 1025) && drawn(16, 8192) && !drawn(16, 8193));
        assert(!drawn(16, 30000) && !drawn(1, 257)); // their squares still fit
        MEM_W(0x4, thing) = 0;
    }
    { // Course objects hide polygons by distance unless the track keeps full detail.
        MEM_W(0, thing) = model(rdram, 17, 300);
        MEM_W(0x10, thing) = int32_t(joints);
        const auto detail = [&](bool full_track, float depth) {
            wdc::visibility::configure(false, full_track, 1);
            store_float(initial.data(), joints, 0, depth);
            run(roomy, course_object_draw, start, roomy_top, {thing});
            return word(roomy, roomy_top - wdc::scene::node_bytes + 0x10);
        };
        assert(detail(false, 10) == 0x100 && detail(false, 50) == 0x200 && detail(false, 300) == 0x4000);
        for (float depth : {10.0f, 50.0f, 300.0f}) assert(detail(true, depth) == 0x100);
        store_float(rdram, joints, 0, 0);
        wdc::visibility::configure(false, false, 1);
    }

    // Twenty faces in view of a model, for the sky and for a car.
    constexpr gpr draw = address(0x80130000), faces = draw + 0x1000, corners = draw + 0x2000, tail = draw + 0x100;
    constexpr int count = 20;
    const gpr shape = model(rdram, 21, 4);
    MEM_W(layout::ModelDraw::model, draw) = int32_t(tail + 0x20);
    MEM_W(0, tail + 0x20) = int32_t(shape);
    MEM_W(layout::ModelDraw::points, draw) = int32_t(corners);
    MEM_W(polygon::model_polygons, shape) = int32_t(faces);
    MEM_W(polygon::model_polygon_count, shape) = count;
    MEM_W(polygon::model_textures, shape) = int32_t(points);
    MEM_W(0, tail) = int32_t(tail + 0x10);
    for (int i = 0; i < 3; ++i) MEM_W(0x40 + i * 4, tail) = int32_t(points);
    for (int i = 0; i < 4; ++i) {
        MEM_H(polygon::screen_x, corners + i * polygon::point_bytes) = i == 1 || i == 2 ? 400 : 0;
        MEM_H(polygon::screen_y, corners + i * polygon::point_bytes) = i >= 2 ? 0 : 400;
    }
    for (int i = 0; i < count; ++i)
        for (int corner = 0; corner < 4; ++corner)
            MEM_H(polygon::corner_point + corner * 2, faces + i * polygon::polygon_bytes) = corner == 3 && i % 2 ? -1 : corner;
    const auto packets = [](std::vector<uint8_t>& memory) { return word(memory, 0x8007FE74); };
    // Three views follow this one, with 1152 buckets each.
    MEM_W(0, globals::bucket_count) = 1152;
    const uint32_t kept = polygon::kept_free(rdram);
    assert(kept == polygon::after_scenes + 3 * (1152 * 4 + 8));
    second_pass("sky", polygon_bucket_sky, {draw, tail, tail + 0x40}, kept, packets);

    using namespace wdc::parts;
    MEM_W(job_end, globals::car_face_job) = int32_t(tail + 0x10);
    MEM_W(job_faces, globals::car_face_job) = int32_t(faces);
    MEM_W(job_faces_end, globals::car_face_job) = int32_t(faces + count * polygon::polygon_bytes);
    MEM_W(job_points, globals::car_face_job) = int32_t(corners);
    MEM_W(job_memory, globals::car_face_job) = int32_t(roomy_top);
    second_pass("car", car_faces_to_packets, {globals::car_face_job}, kept + car_closing_bytes,
        [](std::vector<uint8_t>& memory) { return word(memory, uint32_t(globals::car_face_job + job_memory)); });

    // Reflections that show more than the picture's top.
    constexpr gpr reflections = draw + 0x3000;
    for (int i = 0; i < 9; ++i) MEM_H(i * 4 + 2, reflections) = 0x300;
    MEM_W(job_coordinates, globals::car_face_job) = int32_t(reflections);
    second_pass("reflections", reflection_add_job, {globals::car_face_job}, kept + car_closing_bytes,
        [](std::vector<uint8_t>& memory) { return word(memory, uint32_t(globals::car_face_job + job_memory)); });

    // Tiny faces, three quarter pixels wide, only with more distance or car detail.
    for (int i = 0; i < 4; ++i) {
        const gpr point = corners + i * polygon::point_bytes;
        const bool right = i == 1 || i == 2, low = i < 2;
        MEM_H(polygon::screen_x, point) = right ? 2 : 0;
        MEM_H(polygon::screen_y, point) = low ? 3 : 0;
        MEM_H(polygon::view_x, point) = right ? 16 : 0;
        MEM_H(polygon::view_y, point) = low ? 0 : 22;
        MEM_H(polygon::depth, point) = 4000;
    }
    for (recomp_func_t* body : {car_faces_to_packets, reflection_add_job}) {
        const auto drawn = [&](bool full_cars, bool full_track, int distance) {
            wdc::visibility::configure(full_cars, full_track, distance);
            run(roomy, body, start, roomy_top, {globals::car_face_job});
            return word(roomy, uint32_t(globals::car_face_job + job_memory)) != roomy_top;
        };
        assert(!drawn(false, false, 1) && !drawn(false, true, 1) && drawn(true, false, 1) && drawn(false, false, 2));
    }
    wdc::visibility::configure(false, false, 1);
    for (int i = 0; i < 4; ++i) {
        MEM_H(polygon::screen_x, corners + i * polygon::point_bytes) = i == 1 || i == 2 ? 400 : 0;
        MEM_H(polygon::screen_y, corners + i * polygon::point_bytes) = i >= 2 ? 0 : 400;
    }

    // A whole car: its 29 parts take turns in two modes, so each needs a list of
    // its own, then all are drawn once more as reflections. It has brake lights.
    constexpr gpr car_draw = draw + 0x400, kinds = address(0x8007F754), part_kinds = address(0x8007F7AC);
    constexpr int car_parts = 29, faces_of_part = 2;
    MEM_W(0x4, shape) = 9; // the last five are its outline and middle
    MEM_W(polygon::model_normal_count, shape) = 9;
    MEM_W(polygon::model_polygon_count, shape) = faces_of_part;
    MEM_W(layout::ModelDraw::reflections, draw) = int32_t(reflections);
    for (int part = 0; part < car_parts; ++part) {
        MEM_W(0xF4 + part * 0x10, car_model) = int32_t(shape);
        MEM_B(part, part_kinds) = part % 2;
    }
    MEM_W(0x4, kinds) = 0x00020000; // another combiner
    MEM_W(0x9C + 0x4, car_model) = int32_t(points); // textures
    for (int region = 0; region < 18; ++region) {
        const gpr list = address(0x8007EF60u + region * 0x60);
        for (int part = 0; part < car_parts; ++part) MEM_H(part * 2, list) = part;
        MEM_H(car_parts * 2, list) = 0x1001; // the reflections
        MEM_H(car_parts * 2 + 2, list) = 0x1000;
    }
    MEM_W(0x4, car_draw) = MEM_W(0x8, car_draw) = MEM_W(0xC, car_draw) = int32_t(draw);
    MEM_W(layout::Car::opacity, car) = 0xFF;
    MEM_W(layout::Car::surroundings, car) = int32_t(points);
    // Both chains end, and all of their packets are in the memory the car took.
    int most_packets = 0;
    const auto chains = [&](std::vector<uint8_t>& memory) {
        if (word(memory, uint32_t(car + layout::Car::body_chain)) == packet_link) return; // no face at all: it is not drawn
        for (int chain : {layout::Car::body_chain, layout::Car::shadow_chain}) {
            uint32_t next = word(memory, uint32_t(car + chain)), last = uint32_t(car + chain);
            int packets = 0;
            for (; next != packet_link; next = word(memory, last)) {
                last = (next & ~0xFu) ^ (0x80000000 | packet_link);
                assert(last >= word(memory, 0x8007FE74) && last < roomy_top && ++packets < 1000);
            }
            // Lights without a face lose the first packet, as in the ROM.
            assert(packets >= (chain == layout::Car::body_chain ? 2 : 1) && last == word(memory, uint32_t(car + (chain == layout::Car::body_chain ? layout::Car::body_end : layout::Car::shadow_end))));
            most_packets = std::max(most_packets, packets);
        }
    };
    second_pass("whole car", car_make_packets, {car, car_draw}, kept, packets, car_closing_bytes, chains);
    // Its faces, their reflections, four glows, and the first and last packet.
    assert(most_packets == 2 * car_parts * faces_of_part + 4 + 2);

    // Puffs at one depth, their looks behind the model's points.
    constexpr gpr stamp = draw + 0x200, puffs = stamp + 0x40, looks = stamp + 0x80, view = stamp + 0x20;
    MEM_W(0, stamp) = int32_t(stamp + 0x10);
    MEM_W(4, stamp) = int32_t(corners + 0x400);
    MEM_W(0, stamp + 0x10) = int32_t(puffs);
    MEM_W(0x4, puffs) = count;
    MEM_W(0x10, puffs) = int32_t(looks);
    MEM_W(0, address(0x8007ED60)) = int32_t(view);
    MEM_W(0, address(0x8007D75C)) = int32_t(view);
    for (int i = 0; i < count; ++i) {
        MEM_H(0, looks + i * 8) = 10;
        MEM_H(polygon::depth, corners + 0x400 + i * polygon::point_bytes) = 0x100;
    }
    constexpr int last_bucket = 100;
    constexpr gpr tails = draw + 0x800;
    for (int i = 0; i <= last_bucket; ++i) MEM_W(i * 4, tails) = int32_t(tail + 0x10);
    second_pass("smoke", smoke_build_puff_squares, {stamp, tails, last_bucket, tail + 0x40}, kept, packets);
}
