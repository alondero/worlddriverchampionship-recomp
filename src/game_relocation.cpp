#include "game_track.h"

#include <initializer_list>

extern "C" {
void func_80008A20(uint8_t*, recomp_context*); // tire marks: empty for a new track
void func_8002BF10(uint8_t*, recomp_context*); // animated texture: back to its first frame
void func_8002C06C(uint8_t*, recomp_context*); // colour cycle: starts its period again
void func_8002FCF0(uint8_t*, recomp_context*); // pointer, base: relocate unless it is 0
void func_8002FD1C(uint8_t*, recomp_context*); // display list, base: relocate the addresses in it
void func_8002FD78(uint8_t*, recomp_context*); // pointers, base, count: relocate those that are not 0
void func_8002FDE4(uint8_t*, recomp_context*); // display lists, base, count: relocate them and what is in them
void func_8002FE70(uint8_t*, recomp_context*); // model, base: relocate
void func_8002FED8(uint8_t*, recomp_context*); // model reference, base: relocate
void func_80031CB8(uint8_t*, recomp_context*); // gate, base: does nothing
void func_80031D68(uint8_t*, recomp_context*); // camera flight, base: does nothing
void func_80031E0C(uint8_t*, recomp_context*); // file, cartridge address: relocate
void func_800328FC(uint8_t*, recomp_context*); // positional sound: its number among all sounds
void func_80032998(uint8_t*, recomp_context*); // course list of the ground, base: relocate
void func_80034EEC(uint8_t*, recomp_context*); // course list of the sections, base: relocate
}

// Turning the offsets of a loaded file into addresses: the parts that cars and
// tracks share, then types of the track data (the others are in
// src/game_track_load.cpp). `base` is where the file was loaded. An offset of 0
// stands for "none", except where an object always has the part. Game thread.
namespace {
using namespace wdc::track;

// A model: addresses, each but the last followed by its s32 count.
constexpr int model_points = 0x00, model_polygons = 0x08, model_texture_places = 0x10, model_colors = 0x18, model_normals = 0x20;

// A material set. A polygon has a material number, which selects one display
// list of each kind. The three tables by material lead to the lists.
constexpr int set_up_of = 0x0, texture_of = 0x4, colors_of = 0x8, material_count = 0xC;
constexpr int set_ups = 0x10, textures = 0x18, colors = 0x20; // u32 tables of all lists; each count follows

// Display list commands with an address in the second word, and the ends.
constexpr uint32_t load_vertices = 0x04, set_texture_image = 0xFD, old_end = 0xB8, end = 0xDF;

constexpr int section_model = 0x08, section_props = 0x18, section_prop_count = 0x1E, section_sound_count = 0x1F, // u8 counts
    section_sounds = 0x20;
constexpr int placed_model_bytes = 0x10, sound_bytes = 0x14;

void relocate(const Frame& frame, gpr object, gpr base, std::initializer_list<int> fields, recomp_func_t* function) {
    for (int field : fields) frame.call(function, ADD32(object, field), base);
}

// A group's three pointers, its course lists and what each of those points to.
void relocate_group(uint8_t* rdram, const Frame& frame, gpr group, gpr base, int files, recomp_func_t* relocate_list) {
    relocate(frame, group, base, {entries, files, course_lists}, func_8002FCF0);
    frame.call(func_8002FD78, int32_t(MEM_W(course_lists, group)), base, int32_t(MEM_W(course_count, group)));
    for (int32_t i = 0; i < int32_t(MEM_W(course_count, group)); ++i)
        frame.call(relocate_list, int32_t(MEM_W(0, item(MEM_W(course_lists, group), i, 4))), base);
}
}

// USA func_8002FCF0(pointer's place, base): relocates it unless it is 0.
extern "C" void func_8002FCF0(uint8_t* rdram, recomp_context* ctx) {
    const gpr place = ctx->r4;
    wdc_require_guest_range(place, 4, 4);
    if (MEM_W(0, place) != 0) MEM_W(0, place) = ADD32(MEM_W(0, place), ctx->r5);
}

// USA func_8002FD08(pointer's place, base): relocates it whatever it is.
extern "C" void func_8002FD08(uint8_t* rdram, recomp_context* ctx) {
    const gpr place = ctx->r4;
    wdc_require_guest_range(place, 4, 4);
    MEM_W(0, place) = ADD32(MEM_W(0, place), ctx->r5);
}

// USA func_8002FD1C(display list or 0, base): relocates the addresses that its
// commands hold.
extern "C" void func_8002FD1C(uint8_t* rdram, recomp_context* ctx) {
    if (ctx->r4 == 0) return;
    for (gpr command = ctx->r4;; command = ADD32(command, 8)) {
        const uint32_t kind = uint32_t(MEM_W(0, command)) >> 24;
        if (kind == old_end || kind == end) return;
        if (kind == load_vertices || kind == set_texture_image) MEM_W(4, command) = ADD32(MEM_W(4, command), ctx->r5);
    }
}

// USA func_8002FD78(pointers or 0, base, count): relocates those that are not 0.
extern "C" void func_8002FD78(uint8_t* rdram, recomp_context* ctx) {
    const gpr pointers = ctx->r4, base = ctx->r5;
    const int32_t count = ctx->r6;
    const Frame frame(rdram, ctx, 0x28);
    if (pointers == 0) return;
    for (int32_t i = 0; i < count; ++i) frame.call(func_8002FCF0, item(pointers, i, 4), base);
}

// USA func_8002FDE4(display lists or 0, base, count): relocates the pointers and
// the lists they point to.
extern "C" void func_8002FDE4(uint8_t* rdram, recomp_context* ctx) {
    const gpr lists = ctx->r4, base = ctx->r5;
    const int32_t count = ctx->r6;
    const Frame frame(rdram, ctx, 0x30);
    if (lists == 0) return;
    for (int32_t i = 0; i < count; ++i) {
        const gpr list = item(lists, i, 4);
        frame.call(func_8002FCF0, list, base);
        frame.call(func_8002FD1C, int32_t(MEM_W(0, list)), base);
    }
}

// USA func_8002FE70(model, base): relocates its arrays.
extern "C" void func_8002FE70(uint8_t* rdram, recomp_context* ctx) {
    const gpr model = ctx->r4, base = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    relocate(frame, model, base, {model_polygons, model_points, model_colors, model_normals, model_texture_places}, func_8002FD08);
}

// USA func_8002FED8(place of a model's address or 0, base): relocates both.
extern "C" void func_8002FED8(uint8_t* rdram, recomp_context* ctx) {
    const gpr reference = ctx->r4, base = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    if (reference == 0) return;
    frame.call(func_8002FD08, reference, base);
    frame.call(func_8002FE70, int32_t(MEM_W(0, reference)), base);
}

// USA func_80031B00(material set, base): relocates it. A list that several
// materials use is relocated once, through the tables of all lists.
extern "C" void func_80031B00(uint8_t* rdram, recomp_context* ctx) {
    const gpr set = ctx->r4, base = ctx->r5;
    wdc_require_guest_range(set, materials_bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    const auto table = [&](int field, int count, recomp_func_t* relocate_table) {
        frame.call(func_8002FCF0, ADD32(set, field), base);
        frame.call(relocate_table, int32_t(MEM_W(field, set)), base, int32_t(MEM_W(count, set)));
    };
    for (int by_material : {set_up_of, texture_of, colors_of}) table(by_material, material_count, func_8002FD78);
    for (int lists : {set_ups, textures, colors}) table(lists, lists + 4, func_8002FDE4);
}

// USA func_80031BFC(ground mesh group, base): relocates it.
extern "C" void func_80031BFC(uint8_t* rdram, recomp_context* ctx) {
    const gpr group = ctx->r4, base = ctx->r5;
    wdc_require_guest_range(group, 0x14, 4);
    const Frame frame(rdram, ctx, 0x28);
    relocate_group(rdram, frame, group, base, 0x10, func_80032998);
}

// USA func_80031FC8(track section group, base): relocates it.
extern "C" void func_80031FC8(uint8_t* rdram, recomp_context* ctx) {
    const gpr group = ctx->r4, base = ctx->r5;
    wdc_require_guest_range(group, 0x14, 4);
    const Frame frame(rdram, ctx, 0x28);
    relocate_group(rdram, frame, group, base, 0x10, func_80034EEC);
}

// USA func_80031CB8(gate, base): a gate holds no pointers.
extern "C" void func_80031CB8(uint8_t*, recomp_context*) {
}

// USA func_80031CD0(gates, base): relocates them. The first word, the course's
// first gate, is set later.
extern "C" void func_80031CD0(uint8_t* rdram, recomp_context* ctx) {
    constexpr int array = gates - first_gate, count = gate_count - first_gate;
    const gpr group = ctx->r4, base = ctx->r5;
    wdc_require_guest_range(group, count + 4, 4);
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_8002FCF0, ADD32(group, array), base);
    for (int32_t i = 0; i < int32_t(MEM_W(count, group)); ++i) frame.call(func_80031CB8);
}

// USA func_80031D68(camera flight, base): a flight holds no pointers.
extern "C" void func_80031D68(uint8_t*, recomp_context*) {
}

// USA func_80031D80(camera flights, base): relocates them.
extern "C" void func_80031D80(uint8_t* rdram, recomp_context* ctx) {
    constexpr int count = flight_count - flights;
    const gpr group = ctx->r4, base = ctx->r5;
    wdc_require_guest_range(group, count + 4, 4);
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_8002FCF0, group, base);
    for (int32_t i = 0; i < int32_t(MEM_W(count, group)); ++i) frame.call(func_80031D68);
}

// USA func_80031E0C(file, cartridge address): relocates the addresses of the
// packed file and of its table by course.
extern "C" void func_80031E0C(uint8_t* rdram, recomp_context* ctx) {
    const gpr file = ctx->r4, rom = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    relocate(frame, file, rom, {file_rom, file_course_table}, func_8002FD08);
}

// USA func_80031E50(ground mesh group, cartridge address): relocates its files.
extern "C" void func_80031E50(uint8_t* rdram, recomp_context* ctx) {
    constexpr int files = 0x10;
    const gpr group = ctx->r4, rom = ctx->r5;
    wdc_require_guest_range(group, files + 4, 4);
    const Frame frame(rdram, ctx, 0x28);
    for (int32_t i = 0; i < int32_t(MEM_W(entry_count, group)); ++i)
        frame.call(func_80031E0C, item(MEM_W(files, group), i, file_bytes), rom);
}

// USA func_80031ED0(track section, base): relocates its model, its props and
// its sounds.
extern "C" void func_80031ED0(uint8_t* rdram, recomp_context* ctx) {
    const gpr section = ctx->r4, base = ctx->r5;
    wdc_require_guest_range(section, section_sounds + 4, 4);
    const Frame frame(rdram, ctx, 0x28);
    relocate(frame, section, base, {section_props, section_sounds}, func_8002FD08);
    for (int32_t i = 0; i < int32_t(MEM_BU(section_prop_count, section)); ++i)
        frame.call(func_8002FED8, item(MEM_W(section_props, section), i, placed_model_bytes), base);
    for (int32_t i = 0; i < int32_t(MEM_BU(section_sound_count, section)); ++i)
        frame.call(func_800328FC, item(MEM_W(section_sounds, section), i, sound_bytes));
    frame.call(func_8002FED8, ADD32(section, section_model), base);
}

// USA func_80031A00(track): does nothing when the game starts.
extern "C" void func_80031A00(uint8_t*, recomp_context*) {
}

// USA func_80031A14(track): puts what moves on a track back to its start: the
// tire marks, the animated textures and the colour cycles.
extern "C" void func_80031A14(uint8_t* rdram, recomp_context* ctx) {
    constexpr int tire_marks = 0x10;
    const gpr track = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_80008A20, ADD32(track, tire_marks));
    // The ROM looks the track up again instead of using its argument.
    const auto each = [&](int array, int count, int bytes, recomp_func_t* reset) {
        const auto shared_data = [&] { return gpr(MEM_W(data, state)); };
        for (int32_t i = 0; i < int32_t(MEM_W(count, shared_data())); ++i)
            frame.call(reset, item(MEM_W(array, shared_data()), i, bytes));
    };
    each(animated_textures, animated_texture_count, animated_texture_bytes, func_8002BF10);
    each(color_cycles, color_cycle_count, color_cycle_bytes, func_8002C06C);
}

// USA func_8002C06C(colour cycle): starts its period again. func_8002BF30 turns
// the colours of a palette in a circle whenever the period has passed.
extern "C" void func_8002C06C(uint8_t* rdram, recomp_context* ctx) {
    constexpr int seconds_passed = 0x8; // float32
    wdc_require_guest_range(ctx->r4, color_cycle_bytes, 4);
    store_float(rdram, ctx->r4, seconds_passed, 0.0f);
}
