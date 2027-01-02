#include "game_car_parts.h"
#include "game_cheats.h"
#include "game_scene_room.h"
#include "game_track.h"
#include "game_visibility.h"
#include "guest_memory.h"
#include "guest_entries.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#ifndef WDC_ORACLE
#include "render3d.h"
#endif

extern "C" {
void frame_callback_is_set(uint8_t*, recomp_context*); // callback: whether it is the render callback
void scene_append_draw(uint8_t*, recomp_context*); // scene, draw record: append
void triangle_blend_colors(uint8_t*, recomp_context*); // point, three positions, three colours, out: blend
void vec3_add_scaled_in_place(uint8_t*, recomp_context*); // vector, direction, scale bits: add scaled
void vec3_subtract_in_place(uint8_t*, recomp_context*); // vector, vector: subtract
void vec3_subtract(uint8_t*, recomp_context*); // out, vector, vector: difference
void rotation_scale(uint8_t*, recomp_context*); // matrix, scale bits
void matrix_copy(uint8_t*, recomp_context*); // out, matrix: copy
void car_sound_release(uint8_t*, recomp_context*); // car: silence
void car_sound_update_events(uint8_t*, recomp_context*); // car: sound events
void model_transform_rigid_points(uint8_t*, recomp_context*); // draw one submodel
void reflection_make_texture_coordinates(uint8_t*, recomp_context*); // draw a model's reflections
void rsp_end_job_with_signal(uint8_t*, recomp_context*); // restore the previous matrix
void scene_memory_copy_matrix(uint8_t*, recomp_context*); // matrix: arena copy
void scene_memory_placed_models(uint8_t*, recomp_context*); // count, models: arena draws
void scene_memory_model_reference(uint8_t*, recomp_context*); // model: arena draw
void scene_memory_reflecting_model_reference(uint8_t*, recomp_context*); // body model: arena draw
void scene_memory_node(uint8_t*, recomp_context*); // type: arena draw record
void car_shadow_place_and_shape(uint8_t*, recomp_context*); // car, light direction, cast: places its shadow
}

// car_queue_draw(car): culls one car for the active view, picks its detail,
// lights it from the track under it and queues body, wheels and lights. Also
// starts or stops its sound. Game thread; the car is a live 0x18A0-byte record.
// A car that the frame has no memory for counts as out of view.
namespace {
using wdc::guest::address;
using wdc::guest::load_float;
using wdc::guest::store_float;

using layout::Camera, layout::Car, layout::CarFile, layout::Command, layout::GroundTriangle, layout::Matrix, layout::Model,
    layout::ModelDraw, layout::Node, layout::PlacedModel, layout::Scene, layout::Wheel;
using wdc::parts::CarDraw;
namespace track = wdc::track;

constexpr uint32_t race_callback = entry::race_run_frame;

// A node of the scene's draw list with a car.
constexpr int car_node = 0x300;
constexpr int node_car = Node::content + CarDraw::car, node_body = Node::content + CarDraw::body,
    node_wheels = Node::content + CarDraw::wheels, node_shadow = Node::content + CarDraw::shadow,
    node_flags = Node::content + CarDraw::flags, node_light = Node::content + CarDraw::light,
    node_haze = Node::content + CarDraw::haze, node_apparent_size = Node::content + CarDraw::apparent_size;

// A row of car_detail_levels.
struct DetailLevel {
    static constexpr int below_size = 0x0; // float32, for cars that look smaller than this; 0 ends the table
    static constexpr int flags = 0x6;      // u16, Flag
    static constexpr int bytes = 8;
};

constexpr int wheel_models = CarFile::parts + CarFile::first_wheel * PlacedModel::bytes;
constexpr int wheel_model_count = 8;       // four rims, then four tires
constexpr int vertex_color = 0xC;          // of a ground vertex, u8[3]

// Draw flags from the detail row and the scene.
enum Flag { NoFade = 0x40, NoWheels = 0x20, NoShadow = 0x80, PlainShadow = 0x100, Skip = 0x200, SkipInMirror = 0x400 };

gpr path_entry(uint8_t* rdram, gpr car, gpr at) { return ADD32(at, uint32_t(MEM_W(Car::road_segment, car)) * track::node_bytes); }

// Whether the track section under the car is in the list the track draw made.
bool on_visible_section(uint8_t* rdram, gpr car, gpr at) {
    uint32_t section = MEM_HU(track::nodes + track::node_section, path_entry(rdram, car, at)) & 0x8FFF;
    if (section & 0x8000) section = AT_HU(ADD32(MEM_W(track::drawn_sections, at), (section & 0xFFF) * 2));
    if (section == 0xFFFF) return true;
    const int32_t count = globals::track_visible_sections(rdram);
    const int32_t wanted = AT_W(ADD32(MEM_W(track::sections + track::entries, globals::track(rdram)), section * 4));
    for (int32_t i = 0; i < count; ++i)
        if (int32_t(AT_W(address(globals::track_section_list.address + uint32_t(i) * 4))) == wanted) return true;
    return false;
}

bool in_view(uint8_t* rdram, gpr car, gpr scene) {
    if (int32_t(MEM_W(Scene::car, scene)) == int32_t(car)) {
        // The scene's own car is not drawn from its cockpit and bumper views.
        const int32_t view = MEM_W(Scene::view_kind, scene);
        if (view == 0 || view == 1 || view == 2) return false;
    }
    const float depth = load_float(rdram, car, Car::view_depth), side = load_float(rdram, car, Car::view_side);
    if (load_float(rdram, scene, Scene::draw_range) * wdc::visibility::distance_scale() < depth || depth < -1.5f) return false;
    const float edge = depth * load_float(rdram, globals::scene_camera(rdram), Camera::horizontal_extent) + 5.0f;
    if (edge < side || side < -edge) return false;
    if (globals::draw_cars(rdram) == 0 || wdc::cheats::enabled(wdc::cheats::Cheat::InvisibleCars)) return false;
    if (MEM_W(Car::hidden, car) != 0) return false;
    const gpr at = MEM_W(Car::road_piece, car);
    return at == 0 || !(32.0f < depth) || on_visible_section(rdram, car, at);
}

// Steps through the detail rows until the car looks smaller than the next one.
void choose_detail(uint8_t* rdram, gpr car) {
    MEM_W(Car::detail, car) = 0;
    for (int level = 0;;) {
        const gpr row = address(globals::car_detail_levels.address + uint32_t(level) * DetailLevel::bytes);
        if (load_float(rdram, row, DetailLevel::below_size) == 0.0f) return;
        if (load_float(rdram, row, DetailLevel::bytes + DetailLevel::below_size) <= wdc::visibility::car_detail_size(load_float(rdram, car, Car::apparent_size))) return;
        if (globals::car_detail_steps(rdram) == 0) return;
        MEM_W(Car::detail, car) = ++level;
    }
}

// The most first-pass memory a car takes, with all it can have at any detail.
uint32_t car_bytes(const uint8_t* rdram, gpr car) {
    using namespace wdc::scene;
    constexpr int submodels = wheel_model_count;
    constexpr int normals_at_once = 0x80;
    constexpr int matrices = 1 + 4 + 1, other_commands = 1 + 2 * matrices + 4; // the view, a load and product each, the light
    const gpr model = MEM_W(Car::model, car), body_field = ADD32(model, CarFile::parts);
    uint32_t bytes = node_bytes + 2 * reference_bytes + submodels * model_draw_bytes + matrices * matrix_bytes +
        other_commands * command_bytes + job_bytes + model_bytes(rdram, body_field);
    for (int i = 0; i < submodels; ++i) bytes += model_bytes(rdram, ADD32(model, wheel_models + i * PlacedModel::bytes));
    if (MEM_W(Car::ground, car) != 0)
        bytes += std::max(model_bytes(rdram, ADD32(car, Car::flat_shadow_reference)), model_bytes(rdram, ADD32(car, Car::cast_shadow_reference)));
    const uint32_t normals = globals::draw_reflections(rdram) != 0 ? count_at(rdram, MEM_W(PlacedModel::model, body_field), Model::normal_count) : 0;
    return bytes + (normals + 7) * 4 + batch_bytes(normals, normals_at_once);
}

struct Color { int32_t red, green, blue; };
uint32_t pack(Color color, int32_t level) {
    const auto scaled = [&](int32_t channel) { return uint32_t(channel) * uint32_t(level); };
    return (scaled(color.red) << 16 & 0xFF000000) | (scaled(color.green) << 8 & 0xFF0000) | scaled(color.blue) | 0xFF;
}

// The car's light: its track triangle's vertex colours, blended at the car and
// split into a hue and a brightness of at most 0xC0.
Color light_car(uint8_t* rdram, const wdc::guest::Frame& frame, gpr car) {
    if (MEM_W(Car::drawn_this_frame, car) == 0 && MEM_W(Car::ground, car) != 0) {
        const gpr corners = MEM_W(Car::ground, car), vertices = MEM_W(track::vertices, MEM_W(Car::ground_section, car));
        const auto vertex = [&](int i) { return gpr(ADD32(vertices, uint32_t(MEM_HU(GroundTriangle::vertices + i * 2, corners)) * track::vertex_bytes)); };
        const gpr a = vertex(0), b = vertex(1), c = vertex(2);
        frame.call(triangle_blend_colors, ADD32(car, Car::position), a, b, c, ADD32(a, vertex_color), ADD32(b, vertex_color), ADD32(c, vertex_color), ADD32(car, Car::track_color));
    }
    Color hue{MEM_BU(Car::track_color + layout::Color::red, car), MEM_BU(Car::track_color + layout::Color::green, car), MEM_BU(Car::track_color + layout::Color::blue, car)};
    if (MEM_W(Car::drawn_this_frame, car) != 0) return hue;
    int32_t level = hue.red < hue.green ? hue.green : hue.red;
    if (level < hue.blue) level = hue.blue;
    if (level != 0) hue = {hue.red * 0xFF / level, hue.green * 0xFF / level, hue.blue * 0xFF / level};
    if (level > 0xC0) level = 0xC0;
    MEM_W(Car::brightness, car) = level;
    MEM_W(Car::light, car) = pack(hue, level);
    return hue;
}

void draw(uint8_t* rdram, const wdc::guest::Frame& frame, gpr car, uint32_t flags) {
    const Color hue = light_car(rdram, frame, car);

    // Small cars fade into the haze, 0..63, and brighten or darken with it.
    int32_t haze = 0x3F, level = MEM_W(Car::brightness, car);
    const float size = load_float(rdram, car, Car::apparent_size);
    if ((flags & NoFade) || size < 45.0f) {
        haze = flags & NoFade ? 0 : TRUNC_W_S(63.0f * (size - 15.0f) / 30.0f);
        if (haze < 0) haze = 0;
        if (level < 0xE2) level += int32_t(uint32_t(level) * uint32_t(0x3F - haze)) / 0x3F >> 3;
        else level = 0xFF - haze;
    }

    const gpr record = frame.call(scene_memory_node, car_node);
    wdc_require_guest_range(record, wdc::scene::node_bytes, 4);
    frame.call(scene_append_draw, int32_t(globals::active_scene(rdram)), record);
    MEM_W(node_light, record) = pack(hue, level);
    const uint32_t shade = uint32_t(haze);
    MEM_W(node_haze, record) = (haze != 0 ? 0xFFu : 0u) | shade << 24 | shade << 16 | shade << 8;

    const auto shrunk = [&] { return globals::small_cars(rdram) != 0 || wdc::cheats::enabled(wdc::cheats::Cheat::SmallCars); };
    const auto relative = [&](gpr matrix) {
        frame.call(vec3_subtract_in_place, ADD32(matrix, Matrix::position), ADD32(globals::scene_camera(rdram), Camera::position));
    };
    // Loads a matrix for the next submodel.
    const auto load = [&](gpr matrix) {
        const gpr command = wdc::scene::reserve_command(rdram);
        MEM_W(Command::first, command) = 0x0403F830;
        MEM_W(Command::second, command) = uint32_t(frame.call(scene_memory_copy_matrix, matrix)) & 0xFFFFFF;
        wdc::scene::command(rdram, 0x0A000830, 0x087008B0);
    };

    // Body. A small car also drops to keep its wheels on the road.
    frame.call(matrix_copy, globals::car_body_matrix, ADD32(car, Car::forward));
    relative(globals::car_body_matrix);
    if (shrunk()) {
        frame.call(vec3_add_scaled_in_place, ADD32(globals::car_body_matrix, Matrix::position), ADD32(car, Car::up), -0.1f);
        frame.call(rotation_scale, globals::car_body_matrix, 1.0f / 512);
    } else {
        frame.call(rotation_scale, globals::car_body_matrix, 1.0f / 256);
    }
    wdc::scene::command(rdram, 0x0403F870, uint32_t(globals::scene_view_matrix(rdram)) & 0xFFFFFF);
    load(globals::car_body_matrix);
    MEM_W(node_car, record) = int32_t(car);
    MEM_W(node_flags, record) = flags;
    const gpr model = frame.call(scene_memory_reflecting_model_reference, ADD32(MEM_W(Car::model, car), CarFile::parts));
    MEM_W(node_body, record) = int32_t(model);
    frame.call(model_transform_rigid_points, model);
    MEM_W(node_apparent_size, record) = MEM_W(Car::apparent_size, car);

    // Wheels: four tyres here, their rims under each wheel's own matrix below.
    const auto wheel_model = [&](int i) { return gpr(ADD32(MEM_W(node_wheels, record), i * wdc::scene::model_draw_bytes)); };
    if (flags & NoWheels) {
        MEM_W(node_wheels, record) = 0;
    } else {
        MEM_W(node_wheels, record) = int32_t(frame.call(scene_memory_placed_models, wheel_model_count, ADD32(MEM_W(Car::model, car), wheel_models)));
        for (int i = 4; i < wheel_model_count; ++i) frame.call(model_transform_rigid_points, wheel_model(i));
    }
    if (globals::draw_reflections(rdram) != 0 && MEM_W(node_haze, record) != 0) {
        const uint32_t vectors = globals::reflection_vectors(rdram);
        wdc::scene::command(rdram, 0x0400F638, vectors & 0xFFFFFF);
        wdc::scene::command(rdram, 0x0400F650, (vectors + 0x10) & 0xFFFFFF);
        wdc::scene::command(rdram, 0x08000000, 0x830);
        wdc::scene::command(rdram, 0x18000830, 0x1630);
        frame.call(reflection_make_texture_coordinates, int32_t(MEM_W(node_body, record)));
    } else {
        MEM_W(ModelDraw::reflections, MEM_W(node_body, record)) = 0;
    }
    if (MEM_W(node_wheels, record) != 0) {
        for (int i = 0; i < 4; ++i) {
            const gpr offset = frame.local(0x68), place = globals::scratch_matrix + Matrix::position;
            frame.call(matrix_copy, globals::scratch_matrix, ADD32(car, Car::wheels + i * Wheel::bytes));
            if (shrunk()) {
                frame.call(vec3_subtract, offset, place, ADD32(car, Car::position));
                frame.call(vec3_add_scaled_in_place, place, offset, -0.5f);
                frame.call(vec3_add_scaled_in_place, place, ADD32(car, Car::up), -0.1f);
                frame.call(rotation_scale, globals::scratch_matrix, 1.0f / 512);
            } else {
                frame.call(rotation_scale, globals::scratch_matrix, 1.0f / 256);
            }
            relative(globals::scratch_matrix);
            load(globals::scratch_matrix);
            frame.call(model_transform_rigid_points, wheel_model(i));
        }
    }

    if (MEM_W(Car::ground, car) == 0 || globals::draw_car_shadows(rdram) == 0 || (flags & NoShadow)) {
        MEM_W(node_shadow, record) = 0;
    } else {
        const bool plain = flags & PlainShadow;
        frame.call(car_shadow_place_and_shape, car, globals::car_light_direction, int(!plain));
        MEM_W(node_shadow, record) = int32_t(frame.call(scene_memory_model_reference, ADD32(car, plain ? Car::flat_shadow_reference : Car::cast_shadow_reference)));
        const gpr place = globals::car_shadow_matrix + Matrix::position;
        frame.call(matrix_copy, globals::car_shadow_matrix, ADD32(car, Car::shadow_pose));
        frame.call(vec3_subtract, place, place, ADD32(globals::scene_camera(rdram), Camera::position));
        frame.call(rotation_scale, globals::car_shadow_matrix, shrunk() ? 1.0f / 512 : 1.0f / 256);
        load(globals::car_shadow_matrix);
        frame.call(model_transform_rigid_points, int32_t(MEM_W(node_shadow, record)));
    }
    frame.call(rsp_end_job_with_signal);
}
}

extern "C" void car_queue_draw(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    wdc_require_guest_range(car, Car::bytes, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0xE0);
    MEM_W(Car::detail, car) = -1;
    const gpr at = MEM_W(Car::road_piece, car);
    const uint32_t kind = at != 0 ? (MEM_HU(track::nodes + track::node_section, path_entry(rdram, car, at)) & 0x7000) >> 12 : 0;
    MEM_W(Car::surroundings, car) = uint32_t(MEM_W(track::surfaces, globals::track(rdram))) + kind * track::surface_bytes;

    if (MEM_W(Scene::secondary, globals::active_scene(rdram)) == 0) // not again for a mirror
        frame.call(load_float(rdram, car, Car::view_range) <= 140.0f ? car_sound_update_events : car_sound_release, car);
    const gpr scene = globals::active_scene(rdram);
#ifndef WDC_ORACLE
    // Also a car that is out of view: its shadow and its lamps may be in it.
    if (wdc::render3d::recording() && globals::draw_cars(rdram) != 0 && !wdc::cheats::enabled(wdc::cheats::Cheat::InvisibleCars)) {
        light_car(rdram, frame, car);
        MEM_W(Car::drawn_this_frame, car) = 1;
        wdc::render3d::record_car(car);
    }
#endif
    if (!in_view(rdram, car, scene)) return;

    store_float(rdram, car, Car::apparent_size, load_float(rdram, scene, Scene::pixels_per_unit) * 2.5f);
    if (globals::next_race_is_replay(rdram) != 0 && frame.call(frame_callback_is_set, address(race_callback)) != 0)
        store_float(rdram, car, Car::apparent_size, load_float(rdram, car, Car::apparent_size) * 1.5f);
    if (const float depth = load_float(rdram, car, Car::view_depth); 1.0f < depth)
        store_float(rdram, car, Car::apparent_size, load_float(rdram, car, Car::apparent_size) / depth);
    choose_detail(rdram, car);

    const gpr view = globals::active_scene(rdram);
    const uint32_t flags = MEM_HU(DetailLevel::flags, address(globals::car_detail_levels.address + uint32_t(MEM_W(Car::detail, car)) * DetailLevel::bytes)) |
        uint32_t(MEM_W(Scene::car_draw_flags, view));
    if ((flags & Skip) || ((flags & SkipInMirror) && MEM_W(Scene::view_kind, view) == 2)) MEM_W(Car::detail, car) = -1;
#ifndef WDC_ORACLE
    else if (wdc::render3d::recording()) return;
#endif
    else if (wdc::scene::fits(rdram, frame, [&] { return car_bytes(rdram, car); })) draw(rdram, frame, car, flags);
    else MEM_W(Car::detail, car) = -1;
}
