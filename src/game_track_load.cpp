#include "game_track.h"

#include <initializer_list>

extern "C" {
void cartridge_read(uint8_t*, recomp_context*); // out, ROM start, ROM end, bytes: read
void unpack_offer_memory(uint8_t*, recomp_context*); // start, bytes: zlib's memory
void cartridge_unpack_file(uint8_t*, recomp_context*); // out, packed file, stream or 0: unpack
void vec3_scale(uint8_t*, recomp_context*); // out, vector, factor
void vec3_normalize_in_place(uint8_t*, recomp_context*); // vector: normalize
void vec3_normalize(uint8_t*, recomp_context*); // out, vector: normalized
void vec2_add_in_place(uint8_t*, recomp_context*); // a, b: a += b, x and y
void vec2_subtract_in_place(uint8_t*, recomp_context*); // a, b: a -= b, x and y
void vec2_subtract(uint8_t*, recomp_context*); // out, a, b: a - b, x and y
void course_object_relocate(uint8_t*, recomp_context*); // freestanding object, load address: relocate
void relocate_pointer_unless_null(uint8_t*, recomp_context*); // pointer, base: relocate unless it is 0
void relocate_pointer(uint8_t*, recomp_context*); // pointer, base: relocate
void relocate_pointer_table(uint8_t*, recomp_context*); // pointers, base, count: relocate those that are not 0
void relocate_model_reference(uint8_t*, recomp_context*); // model reference, base: relocate
void relocate_material_set(uint8_t*, recomp_context*); // material set, load address: relocate
void relocate_ground_meshes(uint8_t*, recomp_context*); // ground mesh group, load address: relocate
void relocate_gates(uint8_t*, recomp_context*); // gates, load address: relocate
void relocate_camera_flights(uint8_t*, recomp_context*); // camera flights, load address: relocate
void relocate_cartridge_addresses(uint8_t*, recomp_context*); // file, cartridge address: relocate
void relocate_ground_mesh_files(uint8_t*, recomp_context*); // ground mesh group, cartridge address: relocate its files
void relocate_track_sections(uint8_t*, recomp_context*); // track section group, load address: relocate
void track_relocate_road_group(uint8_t*, recomp_context*); // road group, load address: relocate
void track_relocate_racing_line_group(uint8_t*, recomp_context*); // racing line group, load address: relocate
void track_relocate_camera_key_group(uint8_t*, recomp_context*); // camera key group, load address: relocate
void track_locate_section_files(uint8_t*, recomp_context*); // track section group, cartridge address: relocate its files
void track_locate_road_files(uint8_t*, recomp_context*); // road group, cartridge address: relocate its files
void track_locate_racing_line_files(uint8_t*, recomp_context*); // racing line group, cartridge address: relocate its files
void track_locate_camera_key_files(uint8_t*, recomp_context*); // camera key group, cartridge address: relocate its files
void track_relocate_surface(uint8_t*, recomp_context*); // surface, load address: relocate
void track_relocate_shared_data(uint8_t*, recomp_context*); // track data, load address: relocate all of it
void track_relocate_color_cycle(uint8_t*, recomp_context*); // colour cycle, load address: relocate
void track_relocate_sun_empty(uint8_t*, recomp_context*); // sun, load address: does nothing
void track_relocate_road_course_list(uint8_t*, recomp_context*); // course list of the road, load address: relocate
void track_relocate_racing_line_course_list(uint8_t*, recomp_context*); // course list of a racing line, load address: relocate
void track_relocate_camera_key_course_list(uint8_t*, recomp_context*); // course list of camera keys, load address: relocate
void track_locate_files(uint8_t*, recomp_context*); // track data, cartridge address: relocate its files
void track_load_shared_data(uint8_t*, recomp_context*); // track, track record: load
void track_relocate_animation(uint8_t*, recomp_context*); // animation, load address: relocate its times
void track_relocate_animated_texture(uint8_t*, recomp_context*); // animated texture, load address: relocate
void track_locate_animated_texture_frames(uint8_t*, recomp_context*); // animated texture, cartridge address: relocate its frames
void heap_allocate(uint8_t*, recomp_context*); // bytes: allocate
}

// Loading the shared data of a track, to which src/game_track_course.cpp adds
// one course. Every pointer in it is stored as an offset: from the start of the
// data for what is in memory, from the end of the packed file for what stays
// in the cartridge. Each type of object has its own functions for that, though
// most of them do the same.
namespace {
using namespace wdc::track;

constexpr uint32_t track_records = 0x80090950;     // by track number
constexpr int record_bytes = 0x44, record_rom = 0x14; // cartridge address of the shared data
constexpr gpr command_arena = address(0x8007ED50); // drawing's memory, free while a track loads
constexpr int unpack_work = 0x20000;
constexpr gpr sun_position = address(0x800B3840);  // float32[3], from the viewer
constexpr float sun_distance = 500.0f;
constexpr int sun_direction = 0x10;                // float32[3], which way its light falls
constexpr float light_lowering = 1.8f;

constexpr int section_files = 0x10, key_files = 0x10; // the group fields that the header does not name

// An animation, the first part of an animated texture or joint.
constexpr int frame_count = 0x00, frame_times = 0x14;
// An animated texture reads a frame's texels and colours over those in memory.
constexpr int texels = 0x20, colors = 0x24, texel_frames = 0x28, color_frames = 0x2C; // u32; the last two: tables of cartridge addresses

constexpr int cycle_colors = 0x0C;

// Course sounds have the numbers after those of the cars.
constexpr int first_course_sound = 0x7B;

void relocate_all(const Frame& frame, gpr object, gpr base, std::initializer_list<int> fields, recomp_func_t* relocate = relocate_pointer_unless_null) {
    for (int field : fields) frame.call(relocate, ADD32(object, field), base);
}
// Calls visit(item, base) for each item of a table that `object` holds. Both
// fields are read again every time.
void relocate_each(uint8_t* rdram, const Frame& frame, gpr object, int table, int count, int bytes, recomp_func_t* visit, gpr base) {
    for (int32_t i = 0; i < int32_t(MEM_W(count, object)); ++i) frame.call(visit, item(MEM_W(table, object), i, bytes), base);
}
// A group's three tables, and the list of numbers of every course.
void relocate_group(uint8_t* rdram, recomp_context* ctx, int files, recomp_func_t* relocate_list) {
    const gpr group = ctx->r4, base = ctx->r5;
    wdc_require_guest_range(group, files + 4, 4);
    const Frame frame(rdram, ctx, 0x28);
    relocate_all(frame, group, base, {entries, files, course_lists});
    frame.call(relocate_pointer_table, int32_t(MEM_W(course_lists, group)), base, int32_t(MEM_W(course_count, group)));
    for (int32_t i = 0; i < int32_t(MEM_W(course_count, group)); ++i) {
        const gpr list = item(MEM_W(course_lists, group), i, 4);
        wdc_require_guest_range(list, 4, 4);
        frame.call(relocate_list, int32_t(MEM_W(0, list)), base);
    }
}
void relocate_list(uint8_t* rdram, recomp_context* ctx) {
    const gpr list = ctx->r4, base = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(relocate_pointer, ADD32(list, list_numbers), base);
}
void relocate_files(uint8_t* rdram, recomp_context* ctx, int files) {
    const gpr group = ctx->r4, rom = ctx->r5;
    wdc_require_guest_range(group, files + 4, 4);
    const Frame frame(rdram, ctx, 0x28);
    relocate_each(rdram, frame, group, files, entry_count, file_bytes, relocate_cartridge_addresses, rom);
}
}

// track_relocate_road_group(road group, load address): relocates the group's tables.
extern "C" void track_relocate_road_group(uint8_t* rdram, recomp_context* ctx) {
    relocate_group(rdram, ctx, road_files, track_relocate_road_course_list);
}

// track_relocate_racing_line_group(racing line group, load address): the same.
extern "C" void track_relocate_racing_line_group(uint8_t* rdram, recomp_context* ctx) {
    relocate_group(rdram, ctx, racing_files, track_relocate_racing_line_course_list);
}

// track_relocate_camera_key_group(camera key group, load address): the same.
extern "C" void track_relocate_camera_key_group(uint8_t* rdram, recomp_context* ctx) {
    relocate_group(rdram, ctx, key_files, track_relocate_camera_key_course_list);
}

// track_locate_section_files(track section group, cartridge address): turns the
// addresses of the group's files into cartridge addresses.
extern "C" void track_locate_section_files(uint8_t* rdram, recomp_context* ctx) {
    relocate_files(rdram, ctx, section_files);
}

// track_locate_road_files(road group, cartridge address): the same.
extern "C" void track_locate_road_files(uint8_t* rdram, recomp_context* ctx) {
    relocate_files(rdram, ctx, road_files);
}

// track_locate_racing_line_files(racing line group, cartridge address): the same.
extern "C" void track_locate_racing_line_files(uint8_t* rdram, recomp_context* ctx) {
    relocate_files(rdram, ctx, racing_files);
}

// track_locate_camera_key_files(camera key group, cartridge address): the same.
extern "C" void track_locate_camera_key_files(uint8_t* rdram, recomp_context* ctx) {
    relocate_files(rdram, ctx, key_files);
}

// track_relocate_surface(surface, load address): relocates its texture and colours.
extern "C" void track_relocate_surface(uint8_t* rdram, recomp_context* ctx) {
    const gpr surface = ctx->r4, base = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    relocate_all(frame, surface, base, {0, 4}, relocate_pointer);
}

// track_relocate_shared_data(track data, load address): makes the shared data usable:
// turns every offset into a pointer. The corners of the fog picture are moved
// apart, to three times their distance, so that it covers all of the world.
extern "C" void track_relocate_shared_data(uint8_t* rdram, recomp_context* ctx) {
    const gpr shared_data = ctx->r4, base = ctx->r5;
    wdc_require_guest_range(shared_data, data_bytes, 4);
    const Frame frame(rdram, ctx, 0x30);
    const auto part = [&](int field) { return ADD32(shared_data, field); };
    const auto table = [&](int field, int count, int bytes, recomp_func_t* relocate) {
        frame.call(relocate_pointer_unless_null, part(field), base);
        relocate_each(rdram, frame, shared_data, field, count, bytes, relocate, base);
    };
    for (int i = 0; i < materials_count; ++i) frame.call(relocate_material_set, part(materials + i * materials_bytes), base);
    frame.call(relocate_model_reference, part(sky), base);
    frame.call(relocate_ground_meshes, part(ground), base);
    frame.call(relocate_track_sections, part(sections), base);
    frame.call(track_relocate_road_group, part(road), base);
    for (int i = 0; i < racing_line_count; ++i) frame.call(track_relocate_racing_line_group, part(racing_lines + i * racing_line_bytes), base);
    frame.call(track_relocate_camera_key_group, part(camera_keys), base);
    frame.call(relocate_gates, part(first_gate), base);
    frame.call(relocate_camera_flights, part(flights), base);
    table(surfaces, surface_count, surface_bytes, track_relocate_surface);
    table(animated_textures, animated_texture_count, animated_texture_bytes, track_relocate_animated_texture);
    table(objects, object_count, object_bytes, course_object_relocate);

    frame.call(relocate_pointer_unless_null, part(fog_picture), base);
    const gpr apart = frame.local(0x24); // [2]
    for (int corners : {fog_corners, fog_pixels})
        for (int i = 0; i < 2; ++i) {
            const gpr corner = part(corners + i * 12), opposite = ADD32(corner, 2 * 12);
            frame.call(vec2_subtract, apart, opposite, corner);
            frame.call(vec2_add_in_place, opposite, apart);
            frame.call(vec2_subtract_in_place, corner, apart);
        }

    frame.call(relocate_pointer_unless_null, part(suns), base);
    for (int32_t i = 0; i < int32_t(MEM_W(sun_count, shared_data)); ++i) frame.call(track_relocate_sun_empty);
    table(color_cycles, color_cycle_count, color_cycle_bytes, track_relocate_color_cycle);
}

// track_relocate_color_cycle(colour cycle, load address): relocates its colours.
extern "C" void track_relocate_color_cycle(uint8_t* rdram, recomp_context* ctx) {
    const gpr cycle = ctx->r4, base = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(relocate_pointer_unless_null, ADD32(cycle, cycle_colors), base);
}

// track_number_course_sound(sound source, load address): a course sound's u8 number
// counts from the first course sound; this makes it one of all sounds.
extern "C" void track_number_course_sound(uint8_t* rdram, recomp_context* ctx) {
    const gpr source = ctx->r4;
    wdc_require_guest_range(source, 1);
    MEM_B(0, source) = MEM_BU(0, source) + first_course_sound;
}

// track_relocate_sun_empty(sun, load address): nothing in a sun needs relocating.
extern "C" void track_relocate_sun_empty(uint8_t*, recomp_context*) {
}

// track_relocate_ground_mesh(ground mesh, load address): relocates its triangles,
// vertices, links and shared places.
extern "C" void track_relocate_ground_mesh(uint8_t* rdram, recomp_context* ctx) {
    const gpr mesh = ctx->r4, base = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    relocate_all(frame, mesh, base, {triangles, vertices, links, shared_places}, relocate_pointer);
}

// track_relocate_ground_course_list(course list of ground meshes, load address): relocates its
// numbers, unless it has none.
extern "C" void track_relocate_ground_course_list(uint8_t* rdram, recomp_context* ctx) {
    const gpr list = ctx->r4, base = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(relocate_pointer_unless_null, ADD32(list, list_numbers), base);
}

// track_relocate_section_course_list(course list of track sections, load address): relocates its numbers.
extern "C" void track_relocate_section_course_list(uint8_t* rdram, recomp_context* ctx) {
    relocate_list(rdram, ctx);
}

// track_relocate_road_course_list(course list of the road, load address): the same.
extern "C" void track_relocate_road_course_list(uint8_t* rdram, recomp_context* ctx) {
    relocate_list(rdram, ctx);
}

// track_relocate_racing_line_course_list(course list of a racing line, load address): the same.
extern "C" void track_relocate_racing_line_course_list(uint8_t* rdram, recomp_context* ctx) {
    relocate_list(rdram, ctx);
}

// track_relocate_camera_key_course_list(course list of camera keys, load address): the same.
extern "C" void track_relocate_camera_key_course_list(uint8_t* rdram, recomp_context* ctx) {
    relocate_list(rdram, ctx);
}

// track_locate_files(track data, cartridge address): makes cartridge addresses
// of those that count from the end of the packed shared data.
extern "C" void track_locate_files(uint8_t* rdram, recomp_context* ctx) {
    const gpr shared_data = ctx->r4, rom = ctx->r5;
    wdc_require_guest_range(shared_data, data_bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    frame.call(relocate_ground_mesh_files, ADD32(shared_data, ground), rom);
    frame.call(track_locate_section_files, ADD32(shared_data, sections), rom);
    frame.call(track_locate_road_files, ADD32(shared_data, road), rom);
    for (int i = 0; i < racing_line_count; ++i)
        frame.call(track_locate_racing_line_files, ADD32(shared_data, racing_lines + i * racing_line_bytes), rom);
    frame.call(track_locate_camera_key_files, ADD32(shared_data, camera_keys), rom);
    relocate_each(rdram, frame, shared_data, animated_textures, animated_texture_count, animated_texture_bytes, track_locate_animated_texture_frames, rom);
}

// track_load_shared_data(track, track record): loads a track's shared data. No
// course is chosen yet. Unpacking borrows the memory for display lists.
extern "C" void track_load_shared_data(uint8_t* rdram, recomp_context* ctx) {
    const gpr track = ctx->r4, record = ctx->r5;
    wdc_require_guest_range(track, reversed + 4, 4);
    wdc_require_guest_range(record, record_bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const auto memory = [&] { return int32_t(MEM_W(data, track)); };
    MEM_W(loaded_course, track) = -1;
    MEM_W(course, track) = -1;
    frame.call(unpack_offer_memory, int32_t(MEM_W(0, command_arena)), unpack_work);

    // The packed file starts with its own size, and the other files follow it
    // at an even address.
    constexpr int header = 8;
    const int32_t file = MEM_W(record_rom, record);
    frame.call(cartridge_read, memory(), file, file + header, header);
    const uint32_t packed = MEM_W(0, pointer(rdram, track, data));
    const int32_t other_files = uint32_t(MEM_W(record_rom, record)) + ((packed + 1) & ~1u);
    frame.call(cartridge_unpack_file, memory(), int32_t(MEM_W(record_rom, record)), 0);
    frame.call(track_relocate_shared_data, memory(), memory());
    frame.call(track_locate_files, memory(), other_files);

    const auto direction = [&] { return ADD32(MEM_W(suns, pointer(rdram, track, data, data_bytes)), sun_direction); };
    frame.call(vec3_scale, sun_position, direction(), -sun_distance);
    const gpr to_cars = ADD32(track, light);
    frame.call(vec3_normalize, to_cars, direction());
    store_float(rdram, to_cars, 8, load_float(rdram, to_cars, 8) - light_lowering);
    frame.call(vec3_normalize_in_place, to_cars);
    MEM_W(reversed, track) = 0;
}

// track_load_by_number(track, track number): loads that track.
extern "C" void track_load_by_number(uint8_t* rdram, recomp_context* ctx) {
    const gpr track = ctx->r4;
    const uint32_t number = uint32_t(ctx->r5);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(track_load_shared_data, track, address(track_records + number * record_bytes));
}

// track_reserve_memory(track, bytes): allocates the memory for the track's data
// and the files of a course.
extern "C" void track_reserve_memory(uint8_t* rdram, recomp_context* ctx) {
    const gpr track = ctx->r4;
    const int32_t bytes = ctx->r5;
    wdc_require_guest_range(track, room + 4, 4);
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(data, track) = frame.call(heap_allocate, bytes);
    MEM_W(room, track) = bytes;
}

// track_relocate_animation(animation, load address): relocates the times of its
// frames. The ROM also counts through the frames, without doing anything.
extern "C" void track_relocate_animation(uint8_t* rdram, recomp_context* ctx) {
    const gpr animation = ctx->r4, base = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(relocate_pointer_unless_null, ADD32(animation, frame_times), base);
}

// track_relocate_animated_texture(animated texture, load address): relocates its times, the
// texels and colours it replaces, and the tables of its frames.
extern "C" void track_relocate_animated_texture(uint8_t* rdram, recomp_context* ctx) {
    const gpr texture = ctx->r4, base = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(track_relocate_animation, texture, base);
    relocate_all(frame, texture, base, {texels, colors, texel_frames, color_frames});
}

// track_locate_animated_texture_frames(animated texture, cartridge address): makes cartridge
// addresses of its frames. A texture may animate only its texels or colours.
extern "C" void track_locate_animated_texture_frames(uint8_t* rdram, recomp_context* ctx) {
    const gpr texture = ctx->r4, rom = ctx->r5;
    wdc_require_guest_range(texture, animated_texture_bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    for (int frames : {texel_frames, color_frames})
        if (MEM_W(frames, texture) != 0) relocate_each(rdram, frame, texture, frames, frame_count, 4, relocate_pointer, rom);
}
