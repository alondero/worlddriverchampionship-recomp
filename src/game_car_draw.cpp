#include "game_cheats.h"
#include "game_scene_room.h"
#include "game_visibility.h"
#include "guest_memory.h"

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

constexpr gpr active_scene = address(0x8007E570), camera = address(0x8007ED6C);
constexpr gpr view_matrix = address(0x8007ED68), light_vectors = address(0x8007E8D4);
constexpr gpr track = address(0x800821B0), section_count = address(0x8007E920);
constexpr gpr cars_visible = address(0x8007D808), shadows_on = address(0x8007D7F4), reflections = address(0x8007DF78);
constexpr gpr small_cars = address(0x8007E8D0), detail_steps = address(0x8007F748), replay = address(0x800923E8);
constexpr uint32_t race_callback = 0x8000C560;
constexpr uint32_t details = 0x8007E880;     // 8 bytes: float32 threshold, u16, u16 draw flags; 0 ends
constexpr gpr light_direction = address(0x80090108);
constexpr gpr body_matrix = address(0x800B2B00), wheel_matrix = address(0x800B2980), shadow_matrix = address(0x800B29C0);
constexpr int translation = 0x30;

// Car record fields.
constexpr int body = 0x14, up = 0x34, position = 0x44, wheel = 0x94, wheel_bytes = 0x84, triangle = 0x2F4,
    surface_mesh = 0x2F8, path = 0x3C4, path_point = 0x3C8, shadow_pose = 0x5E4, view_depth = 0x624, view_side = 0x628,
    range = 0x630, plain_shadow = 0x65C, cast_shadow = 0x694, apparent_size = 0x9B0, detail = 0x9B4, color = 0x9B8,
    brightness = 0x9BC, light = 0x9C0, light_fixed = 0x9FC, hidden = 0xB68, surface_kind = 0xB7C;

// Draw flags from the detail row and the scene.
enum Flag { NoFade = 0x40, NoWheels = 0x20, NoShadow = 0x80, PlainShadow = 0x100, Skip = 0x200, SkipInMirror = 0x400 };

gpr path_entry(uint8_t* rdram, gpr car, gpr at) { return ADD32(at, uint32_t(MEM_W(path_point, car)) * 24); }

// Whether the track section under the car is in the list the track draw made.
bool on_visible_section(uint8_t* rdram, gpr car, gpr at) {
    uint32_t section = MEM_HU(0x3E, path_entry(rdram, car, at)) & 0x8FFF;
    if (section & 0x8000) section = MEM_HU(0, ADD32(MEM_W(0x20, at), (section & 0xFFF) * 2));
    if (section == 0xFFFF) return true;
    const int32_t count = MEM_W(0, section_count);
    const int32_t wanted = MEM_W(0, ADD32(MEM_W(0x34, MEM_W(0, track)), section * 4));
    for (int32_t i = 0; i < count; ++i)
        if (int32_t(MEM_W(0, address(wdc::visibility::track_section_list + uint32_t(i) * 4))) == wanted) return true;
    return false;
}

bool in_view(uint8_t* rdram, gpr car, gpr scene) {
    if (int32_t(MEM_W(0x2E0, scene)) == int32_t(car)) {
        // The scene's own car is not drawn from its cockpit and bumper views.
        const int32_t view = MEM_W(0x74, scene);
        if (view == 0 || view == 1 || view == 2) return false;
    }
    const float depth = load_float(rdram, car, view_depth), side = load_float(rdram, car, view_side);
    if (load_float(rdram, scene, 0x60) * wdc::visibility::distance_scale() < depth || depth < -1.5f) return false;
    const float edge = depth * load_float(rdram, MEM_W(0, camera), 0x7C) + 5.0f;
    if (edge < side || side < -edge) return false;
    if (MEM_W(0, cars_visible) == 0 || wdc::cheats::enabled(wdc::cheats::Cheat::InvisibleCars)) return false;
    if (MEM_W(hidden, car) != 0) return false;
    const gpr at = MEM_W(path, car);
    return at == 0 || !(32.0f < depth) || on_visible_section(rdram, car, at);
}

// Steps through the detail rows until the car looks smaller than the next one.
void choose_detail(uint8_t* rdram, gpr car) {
    MEM_W(detail, car) = 0;
    for (int level = 0;;) {
        const gpr row = address(details + uint32_t(level) * 8);
        if (load_float(rdram, row) == 0.0f) return;
        if (load_float(rdram, row, 8) <= wdc::visibility::car_detail_size(load_float(rdram, car, apparent_size))) return;
        if (MEM_W(0, detail_steps) == 0) return;
        MEM_W(detail, car) = ++level;
    }
}

// The most first-pass memory a car takes, with all it can have at any detail.
uint32_t car_bytes(const uint8_t* rdram, gpr car) {
    using namespace wdc::scene;
    constexpr int body_model = 0xF4, wheel_models = 0x2C4, placed_model_bytes = 0x10, submodels = 8;
    constexpr int normal_count = 0x24, normals_at_once = 0x80;
    constexpr int matrices = 1 + 4 + 1, other_commands = 1 + 2 * matrices + 4; // the view, a load and product each, the light
    const gpr model = MEM_W(0, car), body_field = ADD32(model, body_model);
    uint32_t bytes = node_bytes + 2 * reference_bytes + submodels * model_draw_bytes + matrices * matrix_bytes +
        other_commands * command_bytes + job_bytes + model_bytes(rdram, body_field);
    for (int i = 0; i < submodels; ++i) bytes += model_bytes(rdram, ADD32(model, wheel_models + i * placed_model_bytes));
    if (MEM_W(triangle, car) != 0)
        bytes += std::max(model_bytes(rdram, ADD32(car, plain_shadow)), model_bytes(rdram, ADD32(car, cast_shadow)));
    const uint32_t normals = MEM_W(0, reflections) != 0 ? count_at(rdram, MEM_W(0, body_field), normal_count) : 0;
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
    if (MEM_W(light_fixed, car) == 0 && MEM_W(triangle, car) != 0) {
        const gpr corners = MEM_W(triangle, car), vertices = MEM_W(8, MEM_W(surface_mesh, car));
        const auto vertex = [&](int i) { return gpr(ADD32(vertices, uint32_t(MEM_HU(i * 2, corners)) * 20)); };
        const gpr a = vertex(0), b = vertex(1), c = vertex(2);
        frame.call(triangle_blend_colors, ADD32(car, position), a, b, c, ADD32(a, 0xC), ADD32(b, 0xC), ADD32(c, 0xC), ADD32(car, color));
    }
    Color hue{MEM_BU(color, car), MEM_BU(color + 1, car), MEM_BU(color + 2, car)};
    if (MEM_W(light_fixed, car) != 0) return hue;
    int32_t level = hue.red < hue.green ? hue.green : hue.red;
    if (level < hue.blue) level = hue.blue;
    if (level != 0) hue = {hue.red * 0xFF / level, hue.green * 0xFF / level, hue.blue * 0xFF / level};
    if (level > 0xC0) level = 0xC0;
    MEM_W(brightness, car) = level;
    MEM_W(light, car) = pack(hue, level);
    return hue;
}

void draw(uint8_t* rdram, const wdc::guest::Frame& frame, gpr car, uint32_t flags) {
    const Color hue = light_car(rdram, frame, car);

    // Small cars fade into the haze, 0..63, and brighten or darken with it.
    int32_t haze = 0x3F, level = MEM_W(brightness, car);
    const float size = load_float(rdram, car, apparent_size);
    if ((flags & NoFade) || size < 45.0f) {
        haze = flags & NoFade ? 0 : TRUNC_W_S(63.0f * (size - 15.0f) / 30.0f);
        if (haze < 0) haze = 0;
        if (level < 0xE2) level += int32_t(uint32_t(level) * uint32_t(0x3F - haze)) / 0x3F >> 3;
        else level = 0xFF - haze;
    }

    const gpr record = frame.call(scene_memory_node, 0x300);
    wdc_require_guest_range(record, 0x30, 4);
    frame.call(scene_append_draw, int32_t(MEM_W(0, active_scene)), record);
    MEM_W(0x20, record) = pack(hue, level);
    const uint32_t shade = uint32_t(haze);
    MEM_W(0x24, record) = (haze != 0 ? 0xFFu : 0u) | shade << 24 | shade << 16 | shade << 8;

    const auto shrunk = [&] { return MEM_W(0, small_cars) != 0 || wdc::cheats::enabled(wdc::cheats::Cheat::SmallCars); };
    const auto relative = [&](gpr matrix) {
        frame.call(vec3_subtract_in_place, ADD32(matrix, translation), ADD32(MEM_W(0, camera), translation));
    };
    // Loads a matrix for the next submodel.
    const auto load = [&](gpr matrix) {
        const gpr command = wdc::scene::reserve_command(rdram);
        MEM_W(0, command) = 0x0403F830;
        MEM_W(4, command) = uint32_t(frame.call(scene_memory_copy_matrix, matrix)) & 0xFFFFFF;
        wdc::scene::command(rdram, 0x0A000830, 0x087008B0);
    };

    // Body. A small car also drops to keep its wheels on the road.
    frame.call(matrix_copy, body_matrix, ADD32(car, body));
    relative(body_matrix);
    if (shrunk()) {
        frame.call(vec3_add_scaled_in_place, ADD32(body_matrix, translation), ADD32(car, up), -0.1f);
        frame.call(rotation_scale, body_matrix, 1.0f / 512);
    } else {
        frame.call(rotation_scale, body_matrix, 1.0f / 256);
    }
    wdc::scene::command(rdram, 0x0403F870, uint32_t(MEM_W(0, view_matrix)) & 0xFFFFFF);
    load(body_matrix);
    MEM_W(0x8, record) = int32_t(car);
    MEM_W(0x1C, record) = flags;
    const gpr model = frame.call(scene_memory_reflecting_model_reference, ADD32(MEM_W(0, car), 0xF4));
    MEM_W(0xC, record) = int32_t(model);
    frame.call(model_transform_rigid_points, model);
    MEM_W(0x2C, record) = MEM_W(apparent_size, car);

    // Wheels: four tyres here, their rims under each wheel's own matrix below.
    const auto wheel_model = [&](int i) { return gpr(ADD32(MEM_W(0x10, record), i * 8)); };
    if (flags & NoWheels) {
        MEM_W(0x10, record) = 0;
    } else {
        MEM_W(0x10, record) = int32_t(frame.call(scene_memory_placed_models, 8, ADD32(MEM_W(0, car), 0x2C4)));
        for (int i = 4; i < 8; ++i) frame.call(model_transform_rigid_points, wheel_model(i));
    }
    if (MEM_W(0, reflections) != 0 && MEM_W(0x24, record) != 0) {
        const uint32_t vectors = MEM_W(0, light_vectors);
        wdc::scene::command(rdram, 0x0400F638, vectors & 0xFFFFFF);
        wdc::scene::command(rdram, 0x0400F650, (vectors + 0x10) & 0xFFFFFF);
        wdc::scene::command(rdram, 0x08000000, 0x830);
        wdc::scene::command(rdram, 0x18000830, 0x1630);
        frame.call(reflection_make_texture_coordinates, int32_t(MEM_W(0xC, record)));
    } else {
        MEM_W(8, MEM_W(0xC, record)) = 0;
    }
    if (MEM_W(0x10, record) != 0) {
        for (int i = 0; i < 4; ++i) {
            const gpr offset = frame.local(0x68), place = wheel_matrix + translation;
            frame.call(matrix_copy, wheel_matrix, ADD32(car, wheel + i * wheel_bytes));
            if (shrunk()) {
                frame.call(vec3_subtract, offset, place, ADD32(car, position));
                frame.call(vec3_add_scaled_in_place, place, offset, -0.5f);
                frame.call(vec3_add_scaled_in_place, place, ADD32(car, up), -0.1f);
                frame.call(rotation_scale, wheel_matrix, 1.0f / 512);
            } else {
                frame.call(rotation_scale, wheel_matrix, 1.0f / 256);
            }
            relative(wheel_matrix);
            load(wheel_matrix);
            frame.call(model_transform_rigid_points, wheel_model(i));
        }
    }

    if (MEM_W(triangle, car) == 0 || MEM_W(0, shadows_on) == 0 || (flags & NoShadow)) {
        MEM_W(0x14, record) = 0;
    } else {
        const bool plain = flags & PlainShadow;
        frame.call(car_shadow_place_and_shape, car, light_direction, int(!plain));
        MEM_W(0x14, record) = int32_t(frame.call(scene_memory_model_reference, ADD32(car, plain ? plain_shadow : cast_shadow)));
        const gpr place = shadow_matrix + translation;
        frame.call(matrix_copy, shadow_matrix, ADD32(car, shadow_pose));
        frame.call(vec3_subtract, place, place, ADD32(MEM_W(0, camera), translation));
        frame.call(rotation_scale, shadow_matrix, shrunk() ? 1.0f / 512 : 1.0f / 256);
        load(shadow_matrix);
        frame.call(model_transform_rigid_points, int32_t(MEM_W(0x14, record)));
    }
    frame.call(rsp_end_job_with_signal);
}
}

extern "C" void car_queue_draw(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    wdc_require_guest_range(car, 0x18A0, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0xE0);
    MEM_W(detail, car) = -1;
    const gpr at = MEM_W(path, car);
    const uint32_t kind = at != 0 ? (MEM_HU(0x3E, path_entry(rdram, car, at)) & 0x7000) >> 12 : 0;
    MEM_W(surface_kind, car) = uint32_t(MEM_W(0x304, MEM_W(0, track))) + kind * 12;

    if (MEM_W(0x7C, MEM_W(0, active_scene)) == 0) // not again for a mirror
        frame.call(load_float(rdram, car, range) <= 140.0f ? car_sound_update_events : car_sound_release, car);
    const gpr scene = MEM_W(0, active_scene);
    if (!in_view(rdram, car, scene)) return;

    store_float(rdram, car, apparent_size, load_float(rdram, scene, 0x98) * 2.5f);
    if (MEM_W(0, replay) != 0 && frame.call(frame_callback_is_set, address(race_callback)) != 0)
        store_float(rdram, car, apparent_size, load_float(rdram, car, apparent_size) * 1.5f);
    if (const float depth = load_float(rdram, car, view_depth); 1.0f < depth)
        store_float(rdram, car, apparent_size, load_float(rdram, car, apparent_size) / depth);
    choose_detail(rdram, car);

    const gpr view = MEM_W(0, active_scene);
    const uint32_t flags = MEM_HU(6, address(details + uint32_t(MEM_W(detail, car)) * 8)) | uint32_t(MEM_W(0x70, view));
    if ((flags & Skip) || ((flags & SkipInMirror) && MEM_W(0x74, view) == 2)) MEM_W(detail, car) = -1;
    else if (wdc::scene::fits(rdram, frame, [&] { return car_bytes(rdram, car); })) draw(rdram, frame, car, flags);
    else MEM_W(detail, car) = -1;
}
