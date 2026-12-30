#include "game_track.h"
#include "guest_globals.h"
#include "guest_layouts.h"

#include <initializer_list>

extern "C" {
void tire_marks_setup(uint8_t*, recomp_context*); // tire marks: empty for a new track
void animation_texture_rewind(uint8_t*, recomp_context*); // animated texture: back to its first frame
void color_cycle_restart(uint8_t*, recomp_context*); // colour cycle: starts its period again
void relocate_pointer_unless_null(uint8_t*, recomp_context*); // pointer, base: relocate unless it is 0
void relocate_display_list(uint8_t*, recomp_context*); // display list, base: relocate the addresses in it
void relocate_pointer_table(uint8_t*, recomp_context*); // pointers, base, count: relocate those that are not 0
void relocate_display_list_table(uint8_t*, recomp_context*); // display lists, base, count: relocate them and what is in them
void relocate_model(uint8_t*, recomp_context*); // model, base: relocate
void relocate_model_reference(uint8_t*, recomp_context*); // model reference, base: relocate
void relocate_gate_empty(uint8_t*, recomp_context*); // gate, base: does nothing
void relocate_camera_flight_empty(uint8_t*, recomp_context*); // camera flight, base: does nothing
void relocate_cartridge_addresses(uint8_t*, recomp_context*); // file, cartridge address: relocate
void track_number_course_sound(uint8_t*, recomp_context*); // positional sound: its number among all sounds
void track_relocate_ground_course_list(uint8_t*, recomp_context*); // course list of the ground, base: relocate
void track_relocate_section_course_list(uint8_t*, recomp_context*); // course list of the sections, base: relocate
}

// Turning the offsets of a loaded file into addresses: the parts that cars and
// tracks share, then types of the track data (the others are in
// src/game_track_load.cpp). `base` is where the file was loaded. An offset of 0
// stands for "none", except where an object always has the part. Game thread.
namespace {
using namespace wdc::track;

using layout::Command, layout::Model;

// A material set. A polygon has a material number, which selects one display
// list of each kind. The three tables by material lead to the lists.
constexpr int set_up_of = 0x0, texture_of = 0x4, colors_of = 0x8, material_count = 0xC;
constexpr int set_ups = 0x10, textures = 0x18, colors = 0x20; // u32 tables of all lists; each count follows

// Display list commands with an address in the second word, and the ends.
constexpr uint32_t load_vertices = 0x04, set_texture_image = 0xFD, old_end = 0xB8, end = 0xDF;

void relocate(const Frame& frame, gpr object, gpr base, std::initializer_list<int> fields, recomp_func_t* function) {
    for (int field : fields) frame.call(function, ADD32(object, field), base);
}

// A group's three pointers, its course lists and what each of those points to.
void relocate_group(uint8_t* rdram, const Frame& frame, gpr group, gpr base, int files, recomp_func_t* relocate_list) {
    relocate(frame, group, base, {entries, files, course_lists}, relocate_pointer_unless_null);
    frame.call(relocate_pointer_table, int32_t(MEM_W(course_lists, group)), base, int32_t(MEM_W(course_count, group)));
    for (int32_t i = 0; i < int32_t(MEM_W(course_count, group)); ++i)
        frame.call(relocate_list, int32_t(AT_W(item(MEM_W(course_lists, group), i, 4))), base);
}
}

// relocate_pointer_unless_null(pointer's place, base): relocates it unless it is 0.
extern "C" void relocate_pointer_unless_null(uint8_t* rdram, recomp_context* ctx) {
    const gpr place = ctx->r4;
    wdc_require_guest_range(place, 4, 4);
    if (AT_W(place) != 0) AT_W(place) = ADD32(AT_W(place), ctx->r5);
}

// relocate_pointer(pointer's place, base): relocates it whatever it is.
extern "C" void relocate_pointer(uint8_t* rdram, recomp_context* ctx) {
    const gpr place = ctx->r4;
    wdc_require_guest_range(place, 4, 4);
    AT_W(place) = ADD32(AT_W(place), ctx->r5);
}

// relocate_display_list(display list or 0, base): relocates the addresses that its
// commands hold.
extern "C" void relocate_display_list(uint8_t* rdram, recomp_context* ctx) {
    if (ctx->r4 == 0) return;
    for (gpr command = ctx->r4;; command = ADD32(command, Command::bytes)) {
        const uint32_t kind = uint32_t(MEM_W(Command::first, command)) >> 24;
        if (kind == old_end || kind == end) return;
        if (kind == load_vertices || kind == set_texture_image) MEM_W(Command::second, command) = ADD32(MEM_W(Command::second, command), ctx->r5);
    }
}

// relocate_pointer_table(pointers or 0, base, count): relocates those that are not 0.
extern "C" void relocate_pointer_table(uint8_t* rdram, recomp_context* ctx) {
    const gpr pointers = ctx->r4, base = ctx->r5;
    const int32_t count = ctx->r6;
    const Frame frame(rdram, ctx, 0x28);
    if (pointers == 0) return;
    for (int32_t i = 0; i < count; ++i) frame.call(relocate_pointer_unless_null, item(pointers, i, 4), base);
}

// relocate_display_list_table(display lists or 0, base, count): relocates the pointers and
// the lists they point to.
extern "C" void relocate_display_list_table(uint8_t* rdram, recomp_context* ctx) {
    const gpr lists = ctx->r4, base = ctx->r5;
    const int32_t count = ctx->r6;
    const Frame frame(rdram, ctx, 0x30);
    if (lists == 0) return;
    for (int32_t i = 0; i < count; ++i) {
        const gpr list = item(lists, i, 4);
        frame.call(relocate_pointer_unless_null, list, base);
        frame.call(relocate_display_list, int32_t(AT_W(list)), base);
    }
}

// relocate_model(model, base): relocates its arrays.
extern "C" void relocate_model(uint8_t* rdram, recomp_context* ctx) {
    const gpr model = ctx->r4, base = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    relocate(frame, model, base, {Model::polygons, Model::points, Model::colors, Model::normals, Model::texture_places}, relocate_pointer);
}

// relocate_model_reference(place of a model's address or 0, base): relocates both.
extern "C" void relocate_model_reference(uint8_t* rdram, recomp_context* ctx) {
    const gpr reference = ctx->r4, base = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    if (reference == 0) return;
    frame.call(relocate_pointer, reference, base);
    frame.call(relocate_model, int32_t(AT_W(reference)), base);
}

// relocate_material_set(material set, base): relocates it. A list that several
// materials use is relocated once, through the tables of all lists.
extern "C" void relocate_material_set(uint8_t* rdram, recomp_context* ctx) {
    const gpr set = ctx->r4, base = ctx->r5;
    wdc_require_guest_range(set, materials_bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    const auto table = [&](int field, int count, recomp_func_t* relocate_table) {
        frame.call(relocate_pointer_unless_null, ADD32(set, field), base);
        frame.call(relocate_table, int32_t(MEM_W(field, set)), base, int32_t(MEM_W(count, set)));
    };
    for (int by_material : {set_up_of, texture_of, colors_of}) table(by_material, material_count, relocate_pointer_table);
    for (int lists : {set_ups, textures, colors}) table(lists, lists + 4, relocate_display_list_table);
}

// relocate_ground_meshes(ground mesh group, base): relocates it.
extern "C" void relocate_ground_meshes(uint8_t* rdram, recomp_context* ctx) {
    const gpr group = ctx->r4, base = ctx->r5;
    wdc_require_guest_range(group, ground_files + 4, 4);
    const Frame frame(rdram, ctx, 0x28);
    relocate_group(rdram, frame, group, base, ground_files, track_relocate_ground_course_list);
}

// relocate_track_sections(track section group, base): relocates it.
extern "C" void relocate_track_sections(uint8_t* rdram, recomp_context* ctx) {
    const gpr group = ctx->r4, base = ctx->r5;
    wdc_require_guest_range(group, section_files + 4, 4);
    const Frame frame(rdram, ctx, 0x28);
    relocate_group(rdram, frame, group, base, section_files, track_relocate_section_course_list);
}

// relocate_gate_empty(gate, base): a gate holds no pointers.
extern "C" void relocate_gate_empty(uint8_t*, recomp_context*) {
}

// relocate_gates(gates, base): relocates them. The first word, the course's
// first gate, is set later.
extern "C" void relocate_gates(uint8_t* rdram, recomp_context* ctx) {
    constexpr int array = gates - first_gate, count = gate_count - first_gate;
    const gpr group = ctx->r4, base = ctx->r5;
    wdc_require_guest_range(group, count + 4, 4);
    const Frame frame(rdram, ctx, 0x28);
    frame.call(relocate_pointer_unless_null, ADD32(group, array), base);
    for (int32_t i = 0; i < int32_t(MEM_W(count, group)); ++i) frame.call(relocate_gate_empty);
}

// relocate_camera_flight_empty(camera flight, base): a flight holds no pointers.
extern "C" void relocate_camera_flight_empty(uint8_t*, recomp_context*) {
}

// relocate_camera_flights(camera flights, base): relocates them.
extern "C" void relocate_camera_flights(uint8_t* rdram, recomp_context* ctx) {
    constexpr int count = flight_count - flights;
    const gpr group = ctx->r4, base = ctx->r5;
    wdc_require_guest_range(group, count + 4, 4);
    const Frame frame(rdram, ctx, 0x28);
    frame.call(relocate_pointer_unless_null, group, base);
    for (int32_t i = 0; i < int32_t(MEM_W(count, group)); ++i) frame.call(relocate_camera_flight_empty);
}

// relocate_cartridge_addresses(file, cartridge address): relocates the addresses of the
// packed file and of its table by course.
extern "C" void relocate_cartridge_addresses(uint8_t* rdram, recomp_context* ctx) {
    const gpr file = ctx->r4, rom = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    relocate(frame, file, rom, {file_rom, file_course_table}, relocate_pointer);
}

// relocate_ground_mesh_files(ground mesh group, cartridge address): relocates its files.
extern "C" void relocate_ground_mesh_files(uint8_t* rdram, recomp_context* ctx) {
    const gpr group = ctx->r4, rom = ctx->r5;
    wdc_require_guest_range(group, ground_files + 4, 4);
    const Frame frame(rdram, ctx, 0x28);
    for (int32_t i = 0; i < int32_t(MEM_W(entry_count, group)); ++i)
        frame.call(relocate_cartridge_addresses, item(MEM_W(ground_files, group), i, file_bytes), rom);
}

// relocate_track_section(track section, base): relocates its model, its props and
// its sounds.
extern "C" void relocate_track_section(uint8_t* rdram, recomp_context* ctx) {
    const gpr section = ctx->r4, base = ctx->r5;
    wdc_require_guest_range(section, Section::sounds + 4, 4);
    const Frame frame(rdram, ctx, 0x28);
    relocate(frame, section, base, {Section::props, Section::sounds}, relocate_pointer);
    for (int32_t i = 0; i < int32_t(MEM_BU(Section::prop_count, section)); ++i)
        frame.call(relocate_model_reference, item(MEM_W(Section::props, section), i, PlacedModel::bytes), base);
    for (int32_t i = 0; i < int32_t(MEM_BU(Section::sound_count, section)); ++i)
        frame.call(track_number_course_sound, item(MEM_W(Section::sounds, section), i, CourseSound::bytes));
    frame.call(relocate_model_reference, ADD32(section, Section::model), base);
}

// track_ready_empty(track): does nothing when the game starts.
extern "C" void track_ready_empty(uint8_t*, recomp_context*) {
}

// track_restart_moving_parts(track): puts what moves on a track back to its start: the
// tire marks, the animated textures and the colour cycles.
extern "C" void track_restart_moving_parts(uint8_t* rdram, recomp_context* ctx) {
    const gpr track = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(tire_marks_setup, ADD32(track, tire_marks));
    // The ROM looks the track up again instead of using its argument.
    const auto each = [&](int array, int count, int bytes, recomp_func_t* reset) {
        const auto shared_data = [&] { return gpr(MEM_W(data, globals::track)); };
        for (int32_t i = 0; i < int32_t(MEM_W(count, shared_data())); ++i)
            frame.call(reset, item(MEM_W(array, shared_data()), i, bytes));
    };
    each(animated_textures, animated_texture_count, animated_texture_bytes, animation_texture_rewind);
    each(color_cycles, color_cycle_count, color_cycle_bytes, color_cycle_restart);
}

// color_cycle_restart(colour cycle): starts its period again. color_cycle_apply_palette turns
// the colours of a palette in a circle whenever the period has passed.
extern "C" void color_cycle_restart(uint8_t* rdram, recomp_context* ctx) {
    constexpr int seconds_passed = 0x8; // float32
    wdc_require_guest_range(ctx->r4, color_cycle_bytes, 4);
    store_float(rdram, ctx->r4, seconds_passed, 0.0f);
}
