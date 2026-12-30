#include "game_car.h"
#include "game_car_parts.h"
#include "guest_memory.h"
#include "guest_globals.h"
#include "guest_texts.h"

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
using layout::Camera, layout::Car, layout::CarFile, layout::Color, layout::Command, layout::PlacedModel, layout::Scene, layout::Surroundings, layout::Vec3;

// The body's box: float32 metres along the car's axes.
constexpr int box_back = Car::inner_low + Vec3::x, box_right = Car::inner_low + Vec3::y;
constexpr int box_front = Car::inner_high + Vec3::x, box_left = Car::inner_high + Vec3::y, box_top = Car::inner_high + Vec3::z;

// The part lists. For each of the 3 by 3 by 2 regions around the body's box, the
// parts that show from there in the order they are drawn: u16 entries.
constexpr int near_list_bytes = 0x60, far_list_bytes = 0x10;
constexpr uint32_t list_end = 0x1000, reflect_here = 0x1001; // reflections of the parts since the last one
constexpr uint32_t part_number = 0x1FFF, covered = 0x4000, dull = 0x8000; // a reflection hides its edges; it has none
constexpr int list_at = 0x190; // the chosen list's place in the frame of car_make_packets

// Parts. The model has a submodel for each.
constexpr int parts = CarFile::first_wheel + 8; // up to the last tire
using polygon::model_polygons, polygon::model_polygon_count, polygon::model_textures;

// What a part is: u8[] by part number, then 8 bytes a kind.
constexpr int kind_bytes = 8, kind_group = 0x0, kind_hidden = 0x2, kind_tile = 0x3, kind_mode = 0x4; // u16, u8, u8, u32
enum Group { Body = 0, Tire = 1, Rim = 2, Lamp = 3, Distant = 4, groups = 5 };

// A draw's flags hide the kinds that have the same bit.
constexpr int no_wheels = 0x20, no_small_parts = 4;

// Display lists of two or four commands.
constexpr uint32_t tile_bytes = 0x20;      // u32[8] each: texture size and palette
constexpr int solid = 0xFC;       // an opacity from here on needs no blending

// Rims turn into a blur: float32 most speed, u16 blurred, u16 picture. A picture
// is a material of the car's blurred rims, or else of its other materials.
struct RimPicture {
    static constexpr int most_speed = 0x0, blurred = 0x4, picture = 0x6;
    static constexpr int bytes = 8;
};
constexpr int texture_of = 0x4;   // of a material set: u32 table of display lists by material

// The display lists of a job, by what they set up.
constexpr int mode_list = job_lists, picture_list = job_lists + 4, tile_list = job_lists + 8;
constexpr int last_palette = 5;   // of the car's own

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

constexpr int wheel_draw_bytes = 8;
using layout::ModelDraw;

uint32_t physical(gpr at) { return uint32_t(int32_t(at)); }

struct List {
    uint8_t* rdram;
    gpr at;
    void add(uint32_t first, uint32_t second) {
        MEM_W(Command::first, at) = first;
        MEM_W(Command::second, at) = second;
        at = ADD32(at, Command::bytes);
    }
    void copy(uint32_t from) { add(MEM_W(Command::first, address(from)), MEM_W(Command::second, address(from))); }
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
        body = MEM_W(CarDraw::body, draw);
        wheels = MEM_W(CarDraw::wheels, draw);
        frame.call(rsp_wait_job);
        if (!polygon::packet_fits(rdram, globals::packet_cursor(rdram), car_closing_bytes)) {
            frame.call(sdk_rmonPrintf_empty, rom_text::allocated_some_polygons_too_far_back_draw_2);
            return;
        }
        if (!place()) return;
        haze();
        MEM_W(job_memory, globals::car_face_job) = globals::packet_cursor(rdram);
        MEM_W(Car::body_chain, car) = packet_link;
        MEM_W(job_end, globals::car_face_job) = int32_t(ADD32(car, Car::body_chain));
        choose_detail();
        frame.call(car_list_parts_from_side, car, frame.local(list_at), int32_t(globals::scene_camera(rdram)), detail);
        aim_reflections();
        choose_rims();
        set_tables();
        draw_parts();
        globals::packet_cursor(rdram) = MEM_W(job_memory, globals::car_face_job) & ~0xF;
        if (MEM_W(Car::body_chain, car) == int32_t(packet_link)) return;
        finish_body();
        frame.call(car_light_glows, car);
        draw_shadow();
        frame.call(car_order_put_aside, car);
        MEM_W(Car::drawn_this_frame, car) = 1;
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
        const int32_t count = MEM_W(layout::Model::point_count, polygon::model_of(rdram, body));
        const gpr middle = ADD32(MEM_W(ModelDraw::points, body), (count - 1) * point_bytes);
        const int32_t from_farthest = MEM_H(polygon::depth, middle) * 3 / 32 + 33; // buckets are 1/3 metre
        const int32_t buckets = globals::bucket_count(rdram);
        if (from_farthest >= buckets) return false;
        MEM_W(job_fog, globals::car_face_job) = MEM_BU(polygon::fog_alpha, middle);

        const auto outline = [&](int i) { return gpr(ADD32(middle, -(i + 1) * point_bytes)); };
        const auto set = [&](int x_field, int depth_field, gpr at) {
            MEM_W(x_field, car) = MEM_H(polygon::screen_x, at);
            MEM_W(depth_field, car) = MEM_H(polygon::depth, at);
        };
        set(Car::left_x, Car::left_depth, outline(0));
        set(Car::right_x, Car::right_depth, outline(0));
        for (int i = 1; i < 4; ++i) {
            const int32_t x = MEM_H(polygon::screen_x, outline(i));
            if (x < get(Car::left_x)) set(Car::left_x, Car::left_depth, outline(i));
            if (get(Car::right_x) < x) set(Car::right_x, Car::right_depth, outline(i));
        }
        if (get(Car::opacity) < solid) { // a ghost goes over a car at the same place
            MEM_W(Car::left_depth, car) = get(Car::left_depth) - 8;
            MEM_W(Car::right_depth, car) = get(Car::right_depth) - 8;
        }
        MEM_W(Car::bucket, car) = buckets - (from_farthest < 0 ? 0 : from_farthest) - 1;
        return true;
    }

    // Fog also takes the shine from a car.
    void haze() const {
        const uint32_t before = MEM_W(CarDraw::haze, draw);
        const uint32_t shine = (before >> 24) * uint32_t(0x100 - MEM_W(job_fog, globals::car_face_job)) >> 8;
        MEM_W(CarDraw::haze, draw) = shine << 24 | shine << 16 | shine << 8 | (before & 0xFF);
    }

    // 0 is the whole car; 1 to 3 are ever simpler ones.
    void choose_detail() {
        flags = MEM_W(CarDraw::flags, draw);
        if (globals::car_detail_steps(rdram) == 0) return;
        detail = flags & 4 ? 3 : flags & 2 ? 2 : flags & 1 ? 1 : 0;
        if (detail < int32_t(globals::car_drawn_detail(rdram))) detail = globals::car_drawn_detail(rdram);
        if (detail >= 3) flags |= no_small_parts;
    }

    // The picture of the surroundings turns with the camera.
    void aim_reflections() {
        reflects = MEM_W(ModelDraw::reflections, body) != 0;
        if (!reflects) return;
        reflection_tile = ADD32(MEM_W(job_memory, globals::car_face_job), -reflection_list_bytes);
        MEM_W(job_memory, globals::car_face_job) = int32_t(reflection_tile);
        const auto column = [&](int offset) { return uint32_t(int32_t(globals::car_reflection_column(rdram)) + offset) & 0xFFF; };
        List tile_list{rdram, reflection_tile};
        tile_list.add(0xE8000000, 0);
        tile_list.add(0xF54004C0, 0x000D4150);
        tile_list.add(0xF2000102 | column(2) << 12, column(0x7E) << 12 | 0x202);
        tile_list.end();
        frame.call(reflection_normals_to_angles, body);
    }

    void choose_rims() {
        if (detail != 0 || (flags & no_wheels)) return;
        const float turning = load_float(rdram, car, Car::wheel_turned);
        const float fast = turning < 0.0f ? -turning : turning;
        gpr row = globals::car_rim_pictures;
        while (load_float(rdram, row, RimPicture::most_speed) < fast) row = ADD32(row, RimPicture::bytes);
        rims = ADD32(MEM_W(Car::model, car), MEM_HU(RimPicture::blurred, row) != 0 ? CarFile::blurred_rims : CarFile::materials);
        rim_picture = MEM_HU(RimPicture::picture, row);
    }

    void set_tables() {
        const bool clear = get(Car::opacity) < solid;
        tire = clear ? clear_tire : solid_tire;
        combiners = clear ? globals::car_clear_combiners.address : globals::car_solid_combiners.address;
        blenders = clear ? globals::car_clear_blenders.address : globals::car_solid_blenders.address;
        covering = globals::draw_reflections(rdram) != 0 && MEM_W(CarDraw::haze, draw) != 0 ? covered : 0;
        pictures = ADD32(MEM_W(Car::model, car), CarFile::materials);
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
        const gpr kind = ADD32(globals::car_part_kind_table, AT_BU(ADD32(globals::car_part_kinds, part)) * kind_bytes);
        hidden[part] = (MEM_BU(kind_hidden, kind) & flags) != 0;
        if (hidden[part]) return;
        const int32_t light = MEM_W(CarDraw::light, draw);
        const auto use = [&](gpr from, int number, int32_t tint) {
            pictures = from;
            picture = number;
            color = tint;
            tile = MEM_BU(kind_tile, kind);
        };
        const gpr usual = ADD32(MEM_W(Car::model, car), CarFile::materials);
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
            list_start = ADD32(MEM_W(job_memory, globals::car_face_job), -part_list_bytes);
            MEM_W(job_memory, globals::car_face_job) = int32_t(list_start);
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
        const gpr submodel = MEM_W(CarFile::parts + part * PlacedModel::bytes, MEM_W(Car::model, car));
        const int32_t before = MEM_W(job_end, globals::car_face_job);
        const auto set = [&](int field, gpr value) { MEM_W(field, globals::car_face_job) = int32_t(value); };
        const gpr faces = MEM_W(model_polygons, submodel);
        set(job_faces, faces);
        set(job_faces_end, ADD32(faces, uint32_t(MEM_W(model_polygon_count, submodel)) << 5));
        set(mode_list, current);
        if (reflection) {
            set(job_points, MEM_W(ModelDraw::points, body));
            set(job_coordinates, MEM_W(ModelDraw::reflections, body));
            set(tile_list, reflection_tile);
            frame.call(reflection_add_job, globals::car_face_job);
        } else {
            const gpr from = part < CarFile::first_wheel ? body : gpr(ADD32(wheels, (part - CarFile::first_wheel) * wheel_draw_bytes));
            set(job_points, MEM_W(ModelDraw::points, from));
            set(job_coordinates, MEM_W(model_textures, submodel));
            set(picture_list, MEM_W(picture * 4, MEM_W(texture_of, pictures)));
            set(tile_list, address(globals::car_part_tiles.address + tile * tile_bytes));
            frame.call(car_faces_to_packets, globals::car_face_job);
        }
        if (MEM_W(job_end, globals::car_face_job) == before) {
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
        const gpr scene = globals::active_scene(rdram);
        to.add(0xF8000000, uint32_t(MEM_BU(Scene::fog_color + Color::red, scene)) << 24 | uint32_t(MEM_BU(Scene::fog_color + Color::green, scene)) << 16 |
            uint32_t(MEM_BU(Scene::fog_color + Color::blue, scene)) << 8 | fog_alpha);
        to.add(0xFB000000, get(Car::opacity) & 0xFF);
        if (get(Car::opacity) >= solid) return;
        to.add(0xE3000A01, 0x100000);
        to.add(0xE200001C, 0xC81041C8);
        to.add(0xFCFFFFFF, 0xFFFFFA38);
    }
    void end_chain(int end_field) const {
        const int32_t end = MEM_W(job_end, globals::car_face_job);
        MEM_W(end_field, car) = end;
        MEM_W(polygon::packet_next, gpr(end)) = packet_link;
    }

    // The chain starts by loading palettes and the reflected picture.
    void finish_body() {
        end_chain(Car::body_end);
        List setup{rdram, frame.call(draw_memory_display_list, 20)};
        frame.call(packet_prepend_lists_at_head, ADD32(car, Car::body_chain), globals::car_body_setup, 0, setup.at);
        const auto surrounding = [&](int field) { return gpr(MEM_W(field, MEM_W(Car::surroundings, car))); };
        if (reflects) {
            setup.load_texture(surrounding(Surroundings::picture));
            setup.add(0xF3000000, 0x070FF000);
        }
        set_colors(setup, (uint32_t(MEM_W(CarDraw::haze, draw)) >> 24) * uint32_t(get(Car::opacity)) >> 8 & 0xFF);
        constexpr uint32_t one_palette = 0x0603C000, seven_palettes = 0x061BC000;
        if (tiles_used & 0x3E) {
            // The first is what precedes the car's own six; reflections use it.
            setup.load_texture(ADD32(car, Car::palettes - CarFile::palette_bytes));
            setup.load_colors(seven_palettes);
            if (reflects) {
                setup.load_texture(surrounding(Surroundings::palette));
                setup.load_colors(one_palette);
            }
            setup.add(0xE8000000, 0);
        } else {
            setup.load_texture(ADD32(car, Car::palettes + last_palette * CarFile::palette_bytes));
            setup.add(0xF5000160, 0x06000000);
            setup.load_colors(one_palette);
            setup.add(0xE8000000, 0);
            setup.add(0xF5000100, 0x06000000);
        }
        setup.add(0xF5100000, 0x07000000);
        setup.end();
        frame.call(packet_append_lists_at_tail, ADD32(car, Car::body_end), globals::car_restore_setup, 0, 0);
    }

    void draw_shadow() {
        const gpr shadow = MEM_W(CarDraw::shadow, draw), chain = ADD32(car, Car::shadow_chain);
        if (shadow == 0) {
            MEM_W(Car::shadow_chain, car) = packet_link;
            MEM_W(Car::shadow_end, car) = int32_t(chain);
            return;
        }
        List setup{rdram, frame.call(draw_memory_display_list, 12)};
        const gpr setup_start = setup.at;
        MEM_W(Car::shadow_chain, car) = packet_link;
        const auto set = [&](int field, gpr value) { MEM_W(field, globals::car_face_job) = int32_t(value); };
        const gpr submodel = polygon::model_of(rdram, shadow), faces = MEM_W(model_polygons, submodel);
        set(job_end, chain);
        set(mode_list, globals::car_shadow_setup);
        set(picture_list, 0);
        set(tile_list, setup_start);
        set(job_faces, faces);
        set(job_faces_end, ADD32(faces, uint32_t(MEM_W(model_polygon_count, submodel)) << 5));
        set(job_points, MEM_W(ModelDraw::points, shadow));
        set(job_coordinates, MEM_W(model_textures, submodel));
        set(job_memory, globals::packet_cursor(rdram));
        frame.call(car_faces_to_packets, globals::car_face_job);
        globals::packet_cursor(rdram) = MEM_W(job_memory, globals::car_face_job) & ~0xF;
        end_chain(Car::shadow_end);
        frame.call(packet_prepend_lists_at_head, chain, globals::car_shadow_setup, 0, setup_start);
        set_colors(setup, 0);
        setup.end();
        frame.call(packet_append_lists_at_tail, ADD32(car, Car::shadow_end), globals::car_restore_setup, 0, 0);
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
    frame.call(vec3_subtract, from_car, ADD32(eye, Camera::position), ADD32(car, Car::position));
    frame.call(vec3_rotate_back, from_car, from_car, ADD32(car, Car::forward));
    const auto below = [&](int axis, int field) { return load_float(rdram, from_car, axis * 4) < load_float(rdram, car, field); };
    int region = below(0, box_back) ? 6 : below(0, box_front) ? 3 : 0;
    if (below(1, box_left)) region += below(1, box_right) ? 2 : 1;
    if (load_float(rdram, car, box_top) < load_float(rdram, from_car, Vec3::z)) region += 9;
    const gpr list = simple ? ADD32(globals::car_far_part_lists, region * far_list_bytes) : ADD32(globals::car_near_part_lists, region * near_list_bytes);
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
    frame.call(car_make_packets, int32_t(MEM_W(CarDraw::car, draw)), draw);
}

// car_make_packets(car, draw): makes a car's packets once the RSP has its
// points, on two chains: the car with its lights' glows, and its shadow.
// A car beyond the farthest bucket gets none.
extern "C" void car_make_packets(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4, draw = ctx->r5;
    const Frame frame(rdram, ctx, 0x210);
    CarPackets(rdram, frame, car, draw).run();
}
