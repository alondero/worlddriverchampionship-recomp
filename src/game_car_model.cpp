#include "game_car.h"
#include "guest_memory.h"

#include <algorithm>
#include <initializer_list>
#include <iterator>

extern "C" {
void cartridge_read(uint8_t*, recomp_context*); // out, ROM start, ROM end, bytes: read
void unpack_stream_reset(uint8_t*, recomp_context*); // stream, unused: starts on a new file
void unpack_offer_memory(uint8_t*, recomp_context*); // start, bytes: zlib's memory
void cartridge_unpacked_size(uint8_t*, recomp_context*); // packed file: how many bytes it unpacks to
void cartridge_unpack_file(uint8_t*, recomp_context*); // out, packed file, stream or 0: unpack
void triangle_unit_normal(uint8_t*, recomp_context*); // out, a, b, c: unit normal of a triangle
void rotation_facing_direction(uint8_t*, recomp_context*); // out matrix, up, direction: rotation
void vec3_rotate_back(uint8_t*, recomp_context*); // out, vector, matrix: rotate by its inverse
void memory_copy(uint8_t*, recomp_context*); // out, source, bytes: copy
void vec3_copy(uint8_t*, recomp_context*); // out, vector: copy
void vec3_add_in_place(uint8_t*, recomp_context*); // a, b: a += b
void vec3_add(uint8_t*, recomp_context*); // out, a, b: a + b
void vec3_scale_in_place(uint8_t*, recomp_context*); // vector, factor: multiply
void vec3_midpoint(uint8_t*, recomp_context*); // out, a, b: the middle
void vec3_normalize_in_place(uint8_t*, recomp_context*); // vector: normalize
void vec2_copy(uint8_t*, recomp_context*); // out, vector: copy x and y
void relocate_pointer_unless_null(uint8_t*, recomp_context*); // pointer, base: relocate unless it is 0
void relocate_model_reference(uint8_t*, recomp_context*); // model reference, base: relocate
void car_file_relocate(uint8_t*, recomp_context*); // car file, base: relocate
void car_load_textures(uint8_t*, recomp_context*); // packed textures, material set: load
void car_read_palette(uint8_t*, recomp_context*); // cartridge address, out: read a palette
void car_read_paint_palettes(uint8_t*, recomp_context*); // cartridge address, car file: read its palettes
void car_change_paint(uint8_t*, recomp_context*); // car, paint: load
void car_load_model(uint8_t*, recomp_context*); // car, model record, paint, in steps: load; returns 1 when done
void car_build_palettes(uint8_t*, recomp_context*); // car: build its palettes
void relocate_material_set(uint8_t*, recomp_context*); // material set, base: relocate
void fault_note_failed_check(uint8_t*, recomp_context*); // text: keeps it for a crash report
}

// Loading a car's model and what is worked out from it: the box around it and
// the shape of its shadow. Each car object has memory of its own for one
// model. Points are s16[3] in 1/256 metre: x forward, y left, z up. The game
// thread, while no graphics task reads the car.
namespace {
using namespace wdc::guest;

// A car model record, 0x80 bytes; src/game_career_records.h has the rest.
constexpr uint32_t model_records = 0x80081030;
constexpr int record_shift = 7;
constexpr int packed_model = 0x14, packed_textures = 0x1C;
constexpr int packed_paints = 0x24, paint_step = 8; // cartridge address of a paint's palettes

// The unpacked car file.
constexpr int palettes = 0x7C, palette_count = 8, palette_bytes = 0x20; // u32[8]: 16 colours RGBA 5551 each
constexpr int materials = 0x9C, other_materials = 0xC4; // material sets, see src/game_relocation.cpp
constexpr int parts = 0xF4, part_bytes = 0x10, part_count = 41; // first word: its model
constexpr int first_shared_rim = 30, last_shared_rim = 32; // use the model of part 29
constexpr int unmeasured_parts[] = {23, 24, 29, 30, 31, 32};
constexpr int lamp_places[] = {0x14, 0x20, 0x2C, 0x38}; // float32[3], metres
constexpr int texture_lists = 0x18, texture_count = 0x1C; // of a material set
// A texture's display list.
constexpr int image_address = 0x4, block_size = 0x14; // u32; block_size has the last 16-bit texel in bits 12 to 23

// A model.
constexpr int model_points = 0x0, model_point_count = 0x4, point_bytes = 6;
constexpr int shadow_model_bytes = 0x28;
// Every model ends in points that are not its own shape's: four corners on the
// ground, which this file fills in for the body, and one more.
constexpr int extra_points = 5;

// Car fields.
constexpr int file = 0x0, record = 0x4, paint = 0x8;
constexpr int pose = 0x14;
constexpr int box_low = 0x2A4, box_high = 0x2B0; // float32[3], metres
constexpr int inner_low = 0x2BC, inner_high = 0x2C8; // float32[3]: part of the box, for the order of its faces
constexpr int lamp_middle = 0x2D4;             // float32[3]
constexpr int ground = 0x2F4, ground_normal = 0x360, ground_point = 0x36C;
constexpr int shadow_pose = 0x5E4, shadow_position = 0x614; // float32 matrix, on the ground
constexpr int flat_shadow = 0x634, cast_shadow = 0x66C; // models; 0x28 bytes on, a reference to each
constexpr int outline = 0x6A4;                 // float32[24][2][3]: a low and a high point, 1/256 metre
constexpr int flat_points = 0x8F0, cast_points = 0x920; // s16[8][3] and [24][3]
constexpr int shadow_done = 0x9F8;             // s32, for this frame: 1 its pose, 2 its shape
constexpr int hidden = 0xB68;                  // s32
constexpr int wheel_contacts = 0xC6C;          // float32[4][3], world
constexpr int columns = 24, half_columns = columns / 2;

constexpr gpr car_count = address(0x80080D90), simulated = address(0x8007DF40); // s32
constexpr gpr loading_car = address(0x80080F00); // u32: the car that is being loaded in steps, or 0
constexpr gpr load_stage = address(0x800C6CF4), load_stream = address(0x800C6CF8);
enum Stage { Begin, Unpack, Textures, Measure, Done };
constexpr gpr command_arena = address(0x8007ED50); // u32: drawing's memory, also used while loading
constexpr int unpack_work = 0x20000;

gpr body_model(uint8_t* rdram, gpr car) { return MEM_W(parts, MEM_W(file, car)); }

struct Extent {
    int32_t low[3], high[3];
};
// The box around all parts that are not hidden inside others.
Extent measure(uint8_t* rdram, gpr car_file) {
    Extent box{{0, 0, 0x7F}, {0, 0, 0}};
    for (int part = 0; part < part_count; ++part) {
        if (std::find(std::begin(unmeasured_parts), std::end(unmeasured_parts), part) != std::end(unmeasured_parts)) continue;
        const gpr model = MEM_W(parts + part * part_bytes, car_file);
        const gpr points = MEM_W(model_points, model);
        const int32_t count = MEM_W(model_point_count, model) - extra_points;
        for (int32_t i = 0; i < count; ++i)
            for (int axis = 0; axis < 3; ++axis) {
                const int32_t at = MEM_H(i * point_bytes + axis * 2, points);
                box.low[axis] = std::min(box.low[axis], at);
                box.high[axis] = std::max(box.high[axis], at);
            }
    }
    return box;
}
void set_point(uint8_t* rdram, gpr at, int32_t x, int32_t y) {
    MEM_H(0, at) = x;
    MEM_H(2, at) = y;
    MEM_H(4, at) = 0;
}

// The ground corners of the body, a little inside its box.
void set_corners(uint8_t* rdram, gpr model, const Extent& box) {
    gpr corner = ADD32(MEM_W(model_points, model), uint32_t(MEM_W(model_point_count, model) - extra_points) * point_bytes);
    for (int32_t x : {box.high[0], box.low[0]})
        for (int32_t y : {box.high[1], box.low[1]}) {
            set_point(rdram, corner, x * 15 >> 4, y * 7 >> 3);
            corner = ADD32(corner, point_bytes);
        }
}

// The flat shadow: the box from above, without its corners.
void set_flat_shadow(uint8_t* rdram, gpr car, const Extent& box) {
    const auto [back, right, bottom] = box.low;
    const auto [front, left, top] = box.high;
    const auto length = [](int32_t x) { return x * 9 / 10; };
    const auto width = [](int32_t y) { return y * 4 / 5; };
    const int32_t octagon[8][2] = {
        {length(back), left}, {back, width(left)}, {back, width(right)}, {length(back), right},
        {length(front), right}, {front, width(right)}, {front, width(left)}, {length(front), left},
    };
    for (int i = 0; i < 8; ++i) set_point(rdram, ADD32(car, flat_points + i * point_bytes), octagon[i][0], octagon[i][1]);
}

// The columns whose shadows make the cast shadow: a table of places in the box
// for the left side, and the same ones mirrored.
void set_outline(uint8_t* rdram, gpr car) {
    constexpr uint32_t places = 0x80080F04; // float32[12][2][3], parts of the box
    const auto real = [&](int field) { return load_float(rdram, car, field); };
    for (int height = 0; height < 2; ++height)
        for (int column = 0; column < half_columns; ++column) {
            const int offset = (column * 2 + height) * 12;
            const gpr place = address(places + uint32_t(offset));
            const float along = load_float(rdram, place);
            const float x = along >= 0.0f ? real(box_high) * along : real(box_low) * -along;
            const float y = real(box_high + 4) * load_float(rdram, place, 4);
            const float bottom = real(box_low + 8);
            const float z = bottom + (real(box_high + 8) - bottom) * load_float(rdram, place, 8);
            for (int mirrored = 0; mirrored < 2; ++mirrored) {
                const gpr out = ADD32(car, outline + mirrored * half_columns * 24 + offset);
                store_float(rdram, out, 0, x);
                store_float(rdram, out, 4, mirrored ? -y : y);
                store_float(rdram, out, 8, z);
            }
        }
    for (int i = 0; i < columns; ++i) MEM_H(cast_points + i * point_bytes + 4, car) = 0;
}

void work_out_sizes(uint8_t* rdram, const Frame& frame, gpr car) {
    constexpr gpr lamps_lowered = address(0x8009B21C);                       // 0.3
    constexpr gpr inner_part = address(0x8009B220), inner_front = address(0x8009B224); // 0.7 and 0.33
    const auto model = [&](int field) { return ADD32(MEM_W(file, car), field); };
    const gpr middle = ADD32(car, lamp_middle);
    frame.call(vec3_add, middle, model(lamp_places[0]), model(lamp_places[1]));
    frame.call(vec3_add_in_place, middle, model(lamp_places[2]));
    frame.call(vec3_add_in_place, middle, model(lamp_places[3]));
    frame.call(vec3_scale_in_place, middle, 0.25f);
    store_float(rdram, middle, 8, load_float(rdram, middle, 8) - load_float(rdram, lamps_lowered));

    const Extent box = measure(rdram, MEM_W(file, car));
    set_corners(rdram, body_model(rdram, car), box);
    set_flat_shadow(rdram, car, box);
    const float low[3] = {float(box.low[0]), float(box.low[1]), 0.0f};
    const float high[3] = {float(box.high[0]), float(box.high[1]), float(box.high[2] - box.low[2])};
    for (int axis = 0; axis < 3; ++axis) {
        store_float(rdram, car, box_low + axis * 4, low[axis]);
        store_float(rdram, car, box_high + axis * 4, high[axis]);
    }
    set_outline(rdram, car);

    frame.call(vec3_scale_in_place, ADD32(car, box_low), 1.0f / 256);
    frame.call(vec3_scale_in_place, ADD32(car, box_high), 1.0f / 256);
    const auto inner = [&](int out, int from, float part) { store_float(rdram, car, out, load_float(rdram, car, from) * part); };
    const float part = load_float(rdram, inner_part);
    inner(inner_low, box_low, 0.5f);
    inner(inner_low + 4, box_low + 4, part);
    inner(inner_low + 8, box_low + 8, part);
    inner(inner_high, box_high, load_float(rdram, inner_front));
    inner(inner_high + 4, box_high + 4, part);
    inner(inner_high + 8, box_high + 8, part);
}
}

// cars_build_palettes(): builds the palettes of all cars again.
extern "C" void cars_build_palettes(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    for (int32_t i = 0; i < int32_t(MEM_W(0, car_count)); ++i) frame.call(car_build_palettes, wdc::car::object(i));
}

// car_shadow_make_models(car): makes the models of its two shadows. All their
// points share one texture coordinate and one colour, both 0.
extern "C" void car_shadow_make_models(uint8_t* rdram, recomp_context* ctx) {
    constexpr uint32_t flat_polygons = 0x80080DA0, cast_polygons = 0x80080E00; // in the ROM's data
    constexpr uint32_t texture_coordinate = 0x800C6CF0, color = 0x800C6D18;
    const gpr car = ctx->r4;
    MEM_W(0, address(color)) = 0;
    MEM_W(0, address(texture_coordinate)) = 0;
    const auto make = [&](int at, int points, int point_count, uint32_t polygons, int polygon_count) {
        const gpr model = ADD32(car, at);
        const int32_t fields[] = {int32_t(ADD32(car, points)), point_count, int32_t(polygons), polygon_count,
                                  int32_t(texture_coordinate), 1, int32_t(color), 1};
        for (int i = 0; i < 8; ++i) MEM_W(i * 4, model) = fields[i];
        MEM_W(shadow_model_bytes, model) = int32_t(model);
    };
    make(flat_shadow, flat_points, 8, flat_polygons, 3);
    make(cast_shadow, cast_points, columns, cast_polygons, 8);
}

// car_file_relocate(car file, base): turns its offsets into addresses.
extern "C" void car_file_relocate(uint8_t* rdram, recomp_context* ctx) {
    const gpr car_file = ctx->r4, base = ctx->r5;
    const Frame frame(rdram, ctx, 0x30);
    for (int i : {0, 2, 1, 3, 4, 5, 6, 7}) frame.call(relocate_pointer_unless_null, ADD32(car_file, palettes + i * 4), base);
    for (int part = 0; part < part_count; ++part) {
        const bool shared = part >= first_shared_rim && part <= last_shared_rim;
        frame.call(shared ? relocate_pointer_unless_null : relocate_model_reference, ADD32(car_file, parts + part * part_bytes), base);
    }
    frame.call(relocate_material_set, ADD32(car_file, materials), base);
    frame.call(relocate_material_set, ADD32(car_file, other_materials), base);
}

// car_load_textures(packed textures, material set): unpacks them one after
// another into the drawing memory, then copies each to where its list loads it.
extern "C" void car_load_textures(uint8_t* rdram, recomp_context* ctx) {
    const gpr packed = ctx->r4, set = ctx->r5;
    const Frame frame(rdram, ctx, 0x30);
    frame.call(unpack_offer_memory, int32_t(MEM_W(0, command_arena)), unpack_work);
    gpr texels = ADD32(MEM_W(0, command_arena), unpack_work);
    frame.call(cartridge_unpack_file, texels, packed, 0);
    gpr list = MEM_W(texture_lists, set);
    for (int32_t i = 0; i < int32_t(MEM_W(texture_count, set)); ++i, list = ADD32(list, 4)) {
        const gpr commands = MEM_W(0, list);
        const int32_t bytes = ((uint32_t(MEM_W(block_size, commands)) >> 12 & 0xFFF) + 1) * 2;
        frame.call(memory_copy, int32_t(MEM_W(image_address, commands)), texels, bytes);
        texels = ADD32(texels, bytes);
    }
}

// car_read_palette(cartridge address, out): reads a palette of 16 colours.
extern "C" void car_read_palette(uint8_t* rdram, recomp_context* ctx) {
    const int32_t start = ctx->r4;
    const gpr out = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(cartridge_read, out, start, int32_t(ADD32(start, palette_bytes)), palette_bytes);
}

// car_read_paint_palettes(cartridge address, car file): reads its eight palettes.
extern "C" void car_read_paint_palettes(uint8_t* rdram, recomp_context* ctx) {
    const int32_t start = ctx->r4;
    const gpr car_file = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    for (int i = 0; i < palette_count; ++i)
        frame.call(car_read_palette, int32_t(ADD32(start, i * palette_bytes)), int32_t(MEM_W(palettes + i * 4, car_file)));
}

// car_change_paint(car, paint): gives a loaded car another paint. The first
// colour of a palette is always transparent.
extern "C" void car_change_paint(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    const int32_t number = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    const gpr of_paint = ADD32(MEM_W(record, car), uint32_t(number) * paint_step);
    frame.call(car_read_paint_palettes, int32_t(MEM_W(packed_paints, of_paint)), int32_t(MEM_W(file, car)));
    for (int i = 0; i < palette_count; ++i) MEM_H(0, MEM_W(palettes + i * 4, MEM_W(file, car))) = 0;
    frame.call(car_build_palettes, car);
    MEM_W(paint, car) = number;
}

// car_load_model(car, model record, paint, in steps): loads a car's model.
// In steps, each call does one stage, so that a menu goes on running, and the
// car stays hidden until the last. Returns 1 when the car is ready.
extern "C" void car_load_model(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr two_in_steps = address(0x8009B1A0), interrupted_steps = address(0x8009B1DC); // error texts
    const gpr car = ctx->r4, model_record = ctx->r5;
    const int32_t number = ctx->r6;
    const bool in_steps = ctx->r7 != 0;
    const Frame frame(rdram, ctx, 0x70);
    const auto loading = [&] { return gpr(MEM_W(0, loading_car)); };
    const auto next = [&](Stage stage) { MEM_W(0, load_stage) = stage; };

    if (in_steps && loading() == 0) {
        frame.call(unpack_stream_reset, load_stream, 0);
        MEM_W(hidden, car) = 1;
        MEM_W(0, loading_car) = int32_t(car);
        next(Begin);
    } else if (in_steps) {
        if (loading() != gpr(int32_t(car))) frame.call(fault_note_failed_check, two_in_steps);
    } else if (loading() != 0) {
        frame.call(fault_note_failed_check, interrupted_steps);
    } else {
        next(Begin);
    }

    frame.call(unpack_offer_memory, int32_t(MEM_W(0, command_arena)), unpack_work);
    switch (int32_t(MEM_W(0, load_stage))) {
    case Begin:
        frame.call(cartridge_unpacked_size, int32_t(MEM_W(packed_model, model_record))); // the size is not used
        next(Unpack);
        [[fallthrough]];
    case Unpack:
        frame.call(cartridge_unpack_file, int32_t(MEM_W(file, car)), int32_t(MEM_W(packed_model, model_record)), 0);
        frame.call(car_file_relocate, int32_t(MEM_W(file, car)), int32_t(MEM_W(file, car)));
        next(Textures);
        if (loading() != 0) break;
        [[fallthrough]];
    case Textures:
        frame.call(car_load_textures, int32_t(MEM_W(packed_textures, model_record)), ADD32(MEM_W(file, car), materials));
        next(Measure);
        if (loading() != 0) break;
        [[fallthrough]];
    case Measure:
        work_out_sizes(rdram, frame, car);
        MEM_W(record, car) = int32_t(model_record);
        frame.call(car_change_paint, car, number);
        MEM_W(hidden, car) = 0;
        MEM_W(0, loading_car) = 0;
        next(Done);
        break;
    default:
        break;
    }
    ctx->r2 = MEM_W(0, load_stage) == Done;
}

// car_load_by_model_number(car, model, paint, in steps): the same, by model number.
extern "C" void car_load_by_model_number(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    const int32_t model = ctx->r5, number = ctx->r6, in_steps = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = frame.call(car_load_model, car, address(model_records + (uint32_t(model) << record_shift)), number, in_steps);
}

// car_shadow_place_and_shape(car, light direction, cast): places its shadow on the
// ground for this frame and, when it is to be cast, finds its shape: every
// column of the outline is moved along the light down to the ground, and of its
// two shadows the one farther out counts. The light points down with z -1.
extern "C" void car_shadow_place_and_shape(uint8_t* rdram, recomp_context* ctx) {
    constexpr int pose_done = 1, shape_done = 2;
    constexpr int front_left = 7, left_side = half_columns, front_right = 19; // the columns' order
    const gpr car = ctx->r4, light = ctx->r5;
    const bool cast = ctx->r6 != 0;
    const Frame frame(rdram, ctx, 0x80);
    const auto at = [&](int field) { return ADD32(car, field); };
    const auto contact = [&](int wheel) { return at(wheel_contacts + wheel * 12); };
    if (MEM_W(ground, car) == 0) return;

    if ((MEM_W(shadow_done, car) & pose_done) == 0) {
        if (MEM_W(0, simulated) == 0) {
            frame.call(rotation_facing_direction, at(shadow_pose), at(ground_normal), at(pose));
            frame.call(vec3_copy, at(shadow_position), at(ground_point));
        } else {
            // On uneven ground, the plane through the wheels' contacts.
            const gpr up = frame.local(0x70), other = frame.local(0x64);
            frame.call(triangle_unit_normal, up, contact(0), contact(2), contact(1));
            frame.call(triangle_unit_normal, other, contact(1), contact(2), contact(3));
            frame.call(vec3_midpoint, up, up, other);
            frame.call(vec3_normalize_in_place, up);
            frame.call(rotation_facing_direction, at(shadow_pose), up, at(pose));
            frame.call(vec2_copy, at(shadow_position), at(ground_point));
            const auto height = [&](int wheel) { return load_float(rdram, contact(wheel), 8); };
            store_float(rdram, car, shadow_position + 8, (height(3) + (height(0) + height(1) + height(2))) * 0.25f);
        }
        MEM_W(shadow_done, car) = MEM_W(shadow_done, car) | pose_done;
    }
    if (!cast || (MEM_W(shadow_done, car) & shape_done) != 0) return;

    const gpr direction = frame.local(0x38);
    frame.call(vec3_rotate_back, direction, light, at(shadow_pose));
    const float light_x = load_float(rdram, direction), light_y = load_float(rdram, direction, 4);
    for (int height = 0; height < 2; ++height)
        for (int i = 0; i < columns; ++i) {
            const gpr from = at(outline + (i * 2 + height) * 12), out = at(cast_points + i * point_bytes);
            const float z = load_float(rdram, from, 8);
            const int32_t x = TRUNC_W_S(load_float(rdram, from) + light_x * z);
            const int32_t y = TRUNC_W_S(load_float(rdram, from, 4) + light_y * z);
            const bool front = i < front_left || (i >= left_side && i < front_right);
            const auto keep = [&](int field, int32_t value, bool larger) {
                const int32_t old = MEM_H(field, out);
                if (height == 0 || (larger ? old < value : value < old)) MEM_H(field, out) = value;
            };
            keep(0, x, front);
            keep(2, y, i < left_side);
        }
    MEM_W(shadow_done, car) = MEM_W(shadow_done, car) | shape_done;
}
