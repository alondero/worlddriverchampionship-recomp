#include "game_car.h"
#include "game_car_parts.h"
#include "guest_memory.h"

extern "C" {
void vec3_rotate_back(uint8_t*, recomp_context*); // out, vector, matrix: rotates by a matrix's inverse
void vec3_subtract(uint8_t*, recomp_context*); // out, vector, vector: difference
void rsp_wait_job(uint8_t*, recomp_context*); // waits for the next RSP job
void packet_prepend_lists_at_head(uint8_t*, recomp_context*); // link, three display lists: a packet right behind the link
void packet_append_lists_at_tail(uint8_t*, recomp_context*); // chain's end, three display lists: a packet at the end
void reflection_normals_to_angles(uint8_t*, recomp_context*); // draw: bends its reflections' texture coordinates
void reflection_add_job(uint8_t*, recomp_context*); // job: adds its faces with reflections
void car_list_parts_from_side(uint8_t*, recomp_context*); // car, out, camera, detail: lists the parts to draw
void car_make_packets(uint8_t*, recomp_context*); // car, draw: makes its packets
void car_light_glows(uint8_t*, recomp_context*); // car: its lights' glows
void car_faces_to_packets(uint8_t*, recomp_context*); // job: adds its faces
void car_order_put_aside(uint8_t*, recomp_context*); // car: puts it aside, to be sorted among the others
void draw_memory_display_list(uint8_t*, recomp_context*); // command count: arena display list
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
}

// Draws a car: its parts from back to front for the side it is seen from, each
// with its texture, then the reflections over them. The packets go on a chain
// of the car's own, which src/game_car_order.cpp later puts in a depth bucket.
// Scene's second pass, game thread.
namespace {
using namespace wdc::parts;
using wdc::guest::Frame;

constexpr gpr active_scene = address(0x8007E570), camera = address(0x8007ED6C); // u32
constexpr int fog_color = 0x13FC;            // u8[3], of the scene
constexpr int camera_position = 0x30;
using polygon::bucket_count, polygon::packet_cursor;
constexpr gpr reflections_on = address(0x8007DF78);                              // s32
constexpr gpr detail_steps = address(0x8007F748), drawn_detail = address(0x8007F750); // s32

// The part lists. For each of the 3 by 3 by 2 regions around the body's box, the
// parts that show from there in the order they are drawn: u16 entries.
constexpr gpr near_lists = address(0x8007EF60), far_lists = address(0x8007F628);
constexpr int near_list_bytes = 0x60, far_list_bytes = 0x10;
constexpr uint32_t list_end = 0x1000, reflect_here = 0x1001; // reflections of the parts since the last one
constexpr uint32_t part_number = 0x1FFF, covered = 0x4000, dull = 0x8000; // a reflection hides its edges; it has none
constexpr int list_at = 0x190; // the chosen list's place in the frame of car_make_packets

// Parts. The model has a submodel for each.
constexpr int first_wheel = 0x1D, parts = 0x25; // four rims, then four tires
constexpr int part_models = 0xF4, part_bytes = 0x10;
constexpr int point_count = 0x4;                // s32, of a submodel
using polygon::model_polygons, polygon::model_polygon_count, polygon::model_textures;

// What a part is: u8[] by part number, then 8 bytes a kind.
constexpr gpr part_kinds = address(0x8007F7AC), kinds = address(0x8007F754);
constexpr int kind_bytes = 8, kind_group = 0x0, kind_hidden = 0x2, kind_tile = 0x3, kind_mode = 0x4; // u16, u8, u8, u32
enum Group { Body = 0, Tire = 1, Rim = 2, Lamp = 3, Distant = 4, groups = 5 };

// A draw's flags hide the kinds that have the same bit.
constexpr int no_wheels = 0x20, no_small_parts = 4;

// Display lists of two or four commands.
constexpr uint32_t tiles = 0x8007F8B8, tile_bytes = 0x20;      // u32[8] each: texture size and palette
constexpr int first_palette_tile = 1;
constexpr uint32_t solid_combiners = 0x8007F7D8, solid_blenders = 0x8007F838;
constexpr uint32_t clear_combiners = 0x8007F808, clear_blenders = 0x8007F878;
constexpr gpr body_setup = address(0x8007F9A0), lamp_setup = address(0x8007FA08), after_car = address(0x8007FA58);
constexpr int solid = 0xFC;       // an opacity from here on needs no blending
constexpr gpr heading_column = address(0x8007F998); // s32, 0 to 511: which part of the surroundings it reflects

// Rims turn into a blur: float32 most speed, u16 blurred, u16 picture.
constexpr gpr rim_pictures = address(0x8007FA30);
constexpr int rim_picture_bytes = 8;
constexpr int textures = 0x9C, blurred_rims = 0xC4, texture_lists = 0x4; // of the car model

// How a part is drawn: a byte each for two cycles instead of one, the
// combiner's row and the blender's row. Two cycles take the odd row of a pair.
struct Mode {
    uint32_t bits;
    int two_cycles() const { return bits >> 24; }
    int combiner() const { return bits >> 16 & 0xFF; }
    int blender() const { return bits >> 8 & 0xFF; }
    Mode with_edges_covered() const { return blender() == 2 ? Mode{bits & 0xFFFF00FF} : *this; }
};
constexpr Mode first_mode{0x00000200}, reflecting{0x00040600}, lamp_or_rim{0x01020400}, distant{0x01020200},
    solid_tire{0x00000000}, clear_tire{0x01000000};

// A car's draw, made by car_queue_draw.
constexpr int draw_body = 0x4, draw_wheels = 0x8, draw_lamps = 0xC, draw_flags = 0x14, draw_light = 0x18, draw_haze = 0x1C;
constexpr int wheel_draw_bytes = 8;
using polygon::draw_points, polygon::draw_reflections;

uint32_t physical(gpr at) { return uint32_t(int32_t(at)); }

struct List {
    uint8_t* rdram;
    gpr at;
    void add(uint32_t first, uint32_t second) {
        MEM_W(0, at) = first;
        MEM_W(4, at) = second;
        at = ADD32(at, 8);
    }
    void copy(uint32_t from) { add(MEM_W(0, address(from)), MEM_W(4, address(from))); }
    void load_texture(gpr image) { add(0xFD100000, physical(image)); }
    void load_colors(uint32_t extent) {
        add(0xE6000000, 0);
        add(0xF0000000, extent);
    }
    void end() { add(0xDF000000, 0); }
};

class CarPackets {
public:
    CarPackets(uint8_t* rdram, const Frame& frame, gpr car, gpr draw) : rdram(rdram), frame(frame), car(car), draw(draw) {}

    void run() {
        body = MEM_W(draw_body, draw);
        wheels = MEM_W(draw_wheels, draw);
        frame.call(rsp_wait_job);
        if (!polygon::packet_fits(rdram, MEM_W(0, packet_cursor), car_closing_bytes)) {
            frame.call(sdk_rmonPrintf_empty, polygon::too_many);
            return;
        }
        if (!place()) return;
        haze();
        MEM_W(job_memory, face_job) = MEM_W(0, packet_cursor);
        MEM_W(body_chain, car) = packet_link;
        MEM_W(job_end, face_job) = int32_t(ADD32(car, body_chain));
        choose_detail();
        frame.call(car_list_parts_from_side, car, frame.local(list_at), int32_t(MEM_W(0, camera)), detail);
        aim_reflections();
        choose_rims();
        set_tables();
        draw_parts();
        MEM_W(0, packet_cursor) = MEM_W(job_memory, face_job) & ~0xF;
        if (MEM_W(body_chain, car) == int32_t(packet_link)) return;
        finish_body();
        frame.call(car_light_glows, car);
        draw_brake_lights();
        frame.call(car_order_put_aside, car);
        MEM_W(lights_placed, car) = 1;
    }

private:
    uint8_t* rdram;
    const Frame& frame;
    gpr car, draw;
    gpr body = 0, wheels = 0;                  // draws
    int32_t detail = 0, flags = 0;
    bool reflects = false;
    gpr reflection_tile = 0;                   // display list
    gpr rims = 0;                              // the pictures of the rims
    int32_t rim_picture = 0;
    uint32_t combiners = 0, blenders = 0;
    Mode tire{};
    uint32_t covering = 0;                     // `covered` when a reflection comes after the part
    bool hidden[parts]{};

    // What the last part left. A tire and a reflection keep what they do not
    // need from the part before them.
    int tile = 0, picture = 0;
    gpr pictures = 0;
    int32_t color = 0;
    uint32_t tiles_used = 0;

    // The display list being written, the one the packets last used, and what
    // the RDP then has. A list that no packet used is written over.
    List list{};
    gpr list_start = 0, current = 0, used = 0;
    Mode last_mode = first_mode;
    int32_t last_color = 1;

    int32_t get(int field) const { return MEM_W(field, car); }

    // A body's last five points are no corners of its faces: four of its
    // outline, then its middle.
    bool place() {
        const int32_t count = MEM_W(point_count, polygon::model_of(rdram, body));
        const gpr middle = ADD32(MEM_W(draw_points, body), (count - 1) * point_bytes);
        const int32_t from_farthest = MEM_H(polygon::depth, middle) * 3 / 32 + 33; // buckets are 1/3 metre
        const int32_t buckets = MEM_W(0, bucket_count);
        if (from_farthest >= buckets) return false;
        MEM_W(job_fog, face_job) = MEM_BU(polygon::fog_alpha, middle);

        const auto outline = [&](int i) { return gpr(ADD32(middle, -(i + 1) * point_bytes)); };
        const auto set = [&](int x_field, int depth_field, gpr at) {
            MEM_W(x_field, car) = MEM_H(polygon::screen_x, at);
            MEM_W(depth_field, car) = MEM_H(polygon::depth, at);
        };
        set(left_x, left_depth, outline(0));
        set(right_x, right_depth, outline(0));
        for (int i = 1; i < 4; ++i) {
            const int32_t x = MEM_H(polygon::screen_x, outline(i));
            if (x < get(left_x)) set(left_x, left_depth, outline(i));
            if (get(right_x) < x) set(right_x, right_depth, outline(i));
        }
        if (get(opacity) < solid) { // a ghost goes over a car at the same place
            MEM_W(left_depth, car) = get(left_depth) - 8;
            MEM_W(right_depth, car) = get(right_depth) - 8;
        }
        MEM_W(bucket, car) = buckets - (from_farthest < 0 ? 0 : from_farthest) - 1;
        return true;
    }

    // Fog also takes the shine from a car.
    void haze() const {
        const uint32_t before = MEM_W(draw_haze, draw);
        const uint32_t shine = (before >> 24) * uint32_t(0x100 - MEM_W(job_fog, face_job)) >> 8;
        MEM_W(draw_haze, draw) = shine << 24 | shine << 16 | shine << 8 | (before & 0xFF);
    }

    // 0 is the whole car; 1 to 3 are ever simpler ones.
    void choose_detail() {
        flags = MEM_W(draw_flags, draw);
        if (MEM_W(0, detail_steps) == 0) return;
        detail = flags & 4 ? 3 : flags & 2 ? 2 : flags & 1 ? 1 : 0;
        if (detail < int32_t(MEM_W(0, drawn_detail))) detail = MEM_W(0, drawn_detail);
        if (detail >= 3) flags |= no_small_parts;
    }

    // The picture of the surroundings turns with the camera.
    void aim_reflections() {
        reflects = MEM_W(draw_reflections, body) != 0;
        if (!reflects) return;
        reflection_tile = ADD32(MEM_W(job_memory, face_job), -0x20);
        MEM_W(job_memory, face_job) = int32_t(reflection_tile);
        const auto column = [&](int offset) { return uint32_t(int32_t(MEM_W(0, heading_column)) + offset) & 0xFFF; };
        List tile_list{rdram, reflection_tile};
        tile_list.add(0xE8000000, 0);
        tile_list.add(0xF54004C0, 0x000D4150);
        tile_list.add(0xF2000102 | column(2) << 12, column(0x7E) << 12 | 0x202);
        tile_list.end();
        frame.call(reflection_normals_to_angles, body);
    }

    void choose_rims() {
        if (detail != 0 || (flags & no_wheels)) return;
        const float turning = load_float(rdram, car, wheel_speed);
        const float fast = turning < 0.0f ? -turning : turning;
        gpr row = rim_pictures;
        while (load_float(rdram, row) < fast) row = ADD32(row, rim_picture_bytes);
        rims = ADD32(MEM_W(model, car), MEM_HU(4, row) != 0 ? blurred_rims : textures);
        rim_picture = MEM_HU(6, row);
    }

    void set_tables() {
        const bool clear = get(opacity) < solid;
        tire = clear ? clear_tire : solid_tire;
        combiners = clear ? clear_combiners : solid_combiners;
        blenders = clear ? clear_blenders : solid_blenders;
        covering = MEM_W(0, reflections_on) != 0 && MEM_W(draw_haze, draw) != 0 ? covered : 0;
        pictures = ADD32(MEM_W(model, car), textures);
    }

    void draw_parts() {
        const auto entry = [&](int i) { return uint32_t(MEM_HU(list_at + i * 2, frame.local(0))); };
        int without_reflection = 0;
        for (int i = 0; entry(i) != list_end; ++i) {
            if (entry(i) != reflect_here) {
                draw_part(entry(i));
            } else if (reflects) {
                for (; without_reflection != i; ++without_reflection) {
                    const uint32_t earlier = entry(without_reflection), part = earlier & part_number;
                    if ((earlier & dull) || hidden[part]) continue;
                    tile = 0;
                    add_faces(part, reflecting, true);
                }
                ++without_reflection;
            }
        }
    }

    void draw_part(uint32_t entry) {
        int part = entry & part_number;
        wdc_require_guest_index(part, parts);
        const gpr kind = ADD32(kinds, MEM_BU(0, ADD32(part_kinds, part)) * kind_bytes);
        hidden[part] = (MEM_BU(kind_hidden, kind) & flags) != 0;
        if (hidden[part]) return;
        const int32_t light = MEM_W(draw_light, draw);
        const auto use = [&](gpr from, int number, int32_t tint) {
            pictures = from;
            picture = number;
            color = tint;
            tile = MEM_BU(kind_tile, kind);
        };
        const gpr usual = ADD32(MEM_W(model, car), textures);
        const int group = MEM_HU(kind_group, kind);
        wdc_require_guest_index(group, groups);
        Mode mode{};
        switch (group) {
        case Body:
            use(usual, part, light);
            mode = Mode{uint32_t(MEM_W(kind_mode, kind))};
            if (entry & covering) mode = mode.with_edges_covered();
            break;
        case Tire:
            mode = tire;
            break;
        case Rim:
            use(rims, rim_picture, light);
            mode = lamp_or_rim;
            break;
        case Lamp:
            use(usual, part, -1);
            mode = lamp_or_rim;
            break;
        case Distant:
            part = uint8_t(part + detail - 1);
            use(usual, part, light);
            mode = distant;
            break;
        }
        add_faces(part, mode, false);
    }

    // Sets up what differs from the last part.
    void set_up(Mode mode) {
        if (list.at == 0) {
            list_start = ADD32(MEM_W(job_memory, face_job), -0x40);
            MEM_W(job_memory, face_job) = int32_t(list_start);
            list = {rdram, list_start};
        }
        if (last_color != color) list.add(0xFA001700, color);
        if (last_mode.bits != mode.bits) {
            list.add(0xE7000000, 0);
            if (mode.two_cycles() != last_mode.two_cycles()) list.add(0xE3000A01, mode.two_cycles() != 0 ? 0x100000 : 0);
            if (mode.combiner() != last_mode.combiner()) list.copy(combiners + (mode.combiner() | mode.two_cycles()) * 8);
            if (mode.blender() != last_mode.blender()) list.copy(blenders + (mode.blender() | mode.two_cycles()) * 8);
        }
        if (list.at == list_start) return;
        list.end();
        current = list_start;
        list.at = 0;
    }

    void add_faces(int part, Mode mode, bool reflection) {
        tiles_used |= 1u << (tile & 31);
        set_up(mode);
        const gpr submodel = MEM_W(part_models + part * part_bytes, MEM_W(model, car));
        const int32_t before = MEM_W(job_end, face_job);
        const auto set = [&](int field, gpr value) { MEM_W(field, face_job) = int32_t(value); };
        const gpr faces = MEM_W(model_polygons, submodel);
        set(job_faces, faces);
        set(job_faces_end, ADD32(faces, uint32_t(MEM_W(model_polygon_count, submodel)) << 5));
        set(job_lists, current);
        if (reflection) {
            set(job_points, MEM_W(draw_points, body));
            set(job_coordinates, MEM_W(draw_reflections, body));
            set(job_lists + 8, reflection_tile);
            frame.call(reflection_add_job, face_job);
        } else {
            const gpr from = part < first_wheel ? body : gpr(ADD32(wheels, (part - first_wheel) * wheel_draw_bytes));
            set(job_points, MEM_W(draw_points, from));
            set(job_coordinates, MEM_W(model_textures, submodel));
            set(job_lists + 4, MEM_W(picture * 4, MEM_W(texture_lists, pictures)));
            set(job_lists + 8, address(tiles + tile * tile_bytes));
            frame.call(car_faces_to_packets, face_job);
        }
        if (MEM_W(job_end, face_job) == before) {
            list = {rdram, list_start};
            current = used;
        } else {
            last_mode = mode;
            last_color = color;
            used = current;
        }
    }

    // The fog's color, and how much of the car shows.
    void set_colors(List& to, uint32_t fog_alpha) const {
        const gpr scene = MEM_W(0, active_scene);
        to.add(0xF8000000, uint32_t(MEM_BU(fog_color, scene)) << 24 | uint32_t(MEM_BU(fog_color + 1, scene)) << 16 |
            uint32_t(MEM_BU(fog_color + 2, scene)) << 8 | fog_alpha);
        to.add(0xFB000000, get(opacity) & 0xFF);
        if (get(opacity) >= solid) return;
        to.add(0xE3000A01, 0x100000);
        to.add(0xE200001C, 0xC81041C8);
        to.add(0xFCFFFFFF, 0xFFFFFA38);
    }
    void end_chain(int end_field) const {
        const int32_t end = MEM_W(job_end, face_job);
        MEM_W(end_field, car) = end;
        MEM_W(0, gpr(end)) = packet_link;
    }

    // The chain starts by loading palettes and the reflected picture.
    void finish_body() {
        end_chain(body_end);
        List setup{rdram, frame.call(draw_memory_display_list, 20)};
        frame.call(packet_prepend_lists_at_head, ADD32(car, body_chain), body_setup, 0, setup.at);
        const auto surrounding = [&](int field) { return gpr(MEM_W(field, MEM_W(surroundings, car))); };
        if (reflects) {
            setup.load_texture(surrounding(0));
            setup.add(0xF3000000, 0x070FF000);
        }
        set_colors(setup, (uint32_t(MEM_W(draw_haze, draw)) >> 24) * uint32_t(get(opacity)) >> 8 & 0xFF);
        constexpr uint32_t one_palette = 0x0603C000, seven_palettes = 0x061BC000;
        if (tiles_used & 0x3E) {
            // The first is what precedes the car's own six; reflections use it.
            setup.load_texture(ADD32(car, palettes - palette_bytes));
            setup.load_colors(seven_palettes);
            if (reflects) {
                setup.load_texture(surrounding(4));
                setup.load_colors(one_palette);
            }
            setup.add(0xE8000000, 0);
        } else {
            setup.load_texture(ADD32(car, palettes + 5 * palette_bytes));
            setup.add(0xF5000160, 0x06000000);
            setup.load_colors(one_palette);
            setup.add(0xE8000000, 0);
            setup.add(0xF5000100, 0x06000000);
        }
        setup.add(0xF5100000, 0x07000000);
        setup.end();
        frame.call(packet_append_lists_at_tail, ADD32(car, body_end), after_car, 0, 0);
    }

    void draw_brake_lights() {
        const gpr lamps = MEM_W(draw_lamps, draw), chain = ADD32(car, light_chain);
        if (lamps == 0) {
            MEM_W(light_chain, car) = packet_link;
            MEM_W(light_end, car) = int32_t(chain);
            return;
        }
        List setup{rdram, frame.call(draw_memory_display_list, 12)};
        const gpr setup_start = setup.at;
        MEM_W(light_chain, car) = packet_link;
        const auto set = [&](int field, gpr value) { MEM_W(field, face_job) = int32_t(value); };
        const gpr submodel = polygon::model_of(rdram, lamps), faces = MEM_W(model_polygons, submodel);
        set(job_end, chain);
        set(job_lists, lamp_setup);
        set(job_lists + 4, 0);
        set(job_lists + 8, setup_start);
        set(job_faces, faces);
        set(job_faces_end, ADD32(faces, uint32_t(MEM_W(model_polygon_count, submodel)) << 5));
        set(job_points, MEM_W(draw_points, lamps));
        set(job_coordinates, MEM_W(model_textures, submodel));
        set(job_memory, MEM_W(0, packet_cursor));
        frame.call(car_faces_to_packets, face_job);
        MEM_W(0, packet_cursor) = MEM_W(job_memory, face_job) & ~0xF;
        end_chain(light_end);
        frame.call(packet_prepend_lists_at_head, chain, lamp_setup, 0, setup_start);
        set_colors(setup, 0);
        setup.end();
        frame.call(packet_append_lists_at_tail, ADD32(car, light_end), after_car, 0, 0);
    }
};
}

// car_list_parts_from_side(car, out, camera, detail): copies the list of the parts that
// show from the camera's side of the car, its end mark too. Detail 0 has every
// part, any other the simplest few.
extern "C" void car_list_parts_from_side(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4, out = ctx->r5, eye = ctx->r6;
    const bool simple = ctx->r7 != 0;
    wdc_require_guest_range(car, wdc::car::car_bytes, 4);
    const Frame frame(rdram, ctx, 0x40);
    const gpr from_car = frame.local(0x34);
    frame.call(vec3_subtract, from_car, ADD32(eye, camera_position), ADD32(car, position));
    frame.call(vec3_rotate_back, from_car, from_car, ADD32(car, pose));
    const auto below = [&](int axis, int field) { return load_float(rdram, from_car, axis * 4) < load_float(rdram, car, field); };
    int region = below(0, box_back) ? 6 : below(0, box_front) ? 3 : 0;
    if (below(1, box_left)) region += below(1, box_right) ? 2 : 1;
    if (load_float(rdram, car, box_top) < load_float(rdram, from_car, 8)) region += 9;
    const gpr list = simple ? ADD32(far_lists, region * far_list_bytes) : ADD32(near_lists, region * near_list_bytes);
    for (int i = 0;; ++i) {
        const uint32_t entry = MEM_HU(i * 2, list);
        MEM_H(i * 2, out) = entry;
        if (entry == list_end) return;
    }
}

// car_draw_queued(draw): a queued car in the scene's second pass.
extern "C" void car_draw_queued(uint8_t* rdram, recomp_context* ctx) {
    const gpr draw = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(car_make_packets, int32_t(MEM_W(0, draw)), draw);
}

// car_make_packets(car, draw): makes a car's packets once the RSP has its
// points, on two chains: the car with its lights' glows, and its brake lights.
// A car beyond the farthest bucket gets none.
extern "C" void car_make_packets(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4, draw = ctx->r5;
    const Frame frame(rdram, ctx, 0x210);
    CarPackets(rdram, frame, car, draw).run();
}
