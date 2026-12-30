#pragma once
#include "guest_call.h"
#include "guest_memory.h"

extern "C" {
void cartridge_read(uint8_t*, recomp_context*); // out, ROM start, ROM end, bytes: read
void cartridge_unpacked_size(uint8_t*, recomp_context*); // packed file: how many bytes it unpacks to
void cartridge_unpack_file(uint8_t*, recomp_context*); // out, packed file, stream or 0: unpack
void relocate_pointer(uint8_t*, recomp_context*); // pointer, base: relocate
}

// The loaded track. The cartridge holds a packed file for each track with what
// all its courses share, and after it small files for what each course uses.
// Offsets inside a file become pointers when it loads. Metres; game thread.
namespace wdc::track {
using guest::address, guest::Frame, guest::load_float, guest::store_float;

// The track's state, 0xE784 bytes at track.
inline constexpr int data = 0x0, room = 0x4;          // u32 shared data, s32 bytes reserved for it
inline constexpr int loaded_course = 0x8, course = 0xC; // s32, -1 before a course is chosen
inline constexpr int tire_marks = 0x10;               // src/game_tire_mark_strips.cpp
inline constexpr int light = 0xDF58;                  // float32[3], unit vector the cars' highlights use
inline constexpr int map = 0xDF70;                    // see src/game_track_map.cpp
inline constexpr int map_middle = 0xE770, map_scale = 0xE778; // float32[2]: minus the middle, pixels in a metre
inline constexpr int reversed = 0xE780;               // s32

// Shared data. Course files are put behind it.
inline constexpr int shared_bytes = 0x00;             // s32, its size
inline constexpr int sky = 0x0C;
inline constexpr int ground = 0x20, sections = 0x34, road = 0x4C;  // groups, see below
inline constexpr int racing_lines = 0x68, racing_line_bytes = 0x18; // [4], the last for target speed events
inline constexpr int racing_line_count = 4;
inline constexpr int camera_keys = 0xC8;
inline constexpr int first_gate = 0xDC, gates = 0xE0, gate_count = 0xE4;
inline constexpr int flights = 0xE8, flight_count = 0xEC;
inline constexpr int materials = 0xF4, materials_bytes = 0x28, materials_count = 3; // near, sky, far; see src/game_relocation.cpp
inline constexpr int animated_textures = 0x16C, animated_texture_count = 0x170, animated_texture_bytes = 0x30;
inline constexpr int grid = 0x174, reverse_grid = 0x234, grid_slots = 8, grid_slot_bytes = 0x18; // float32[2][3] each
inline constexpr int suns = 0x2F4, sun_count = 0x2F8;
inline constexpr int objects = 0x2FC, object_count = 0x300;
inline constexpr int surfaces = 0x304, surface_count = 0x308, surface_bytes = 0x0C;
// Fog: a picture from above of how much each place dims, laid over the track by
// two triangles that share corners.
inline constexpr int fog_corners = 0x30C, fog_pixels = 0x33C; // float32[4][3] each: in the world, in the picture
inline constexpr int fog_picture = 0x36C, fog_picture_width = 0x370, fog_picture_height = 0x374; // u32, s32, s32
inline constexpr int fog_color = 0x378;               // u8[3]
inline constexpr int color_cycle_count = 0x37C, color_cycles = 0x380, color_cycle_bytes = 0x10;
inline constexpr int data_bytes = 0x384;

// A group is a set of numbered objects, of which each course uses some. Then
// come where to find their files and, for the kinds that form a ring, the
// first object of the course; the order differs by kind.
inline constexpr int entries = 0x0, entry_count = 0x4;    // u32 table by number, 0 when not loaded; s32
inline constexpr int course_lists = 0x8, course_count = 0xC; // u32 table: {s32 count, u32 u16 numbers}
inline constexpr int list_count = 0x0, list_numbers = 0x4;
inline constexpr int ground_files = 0x10, section_files = 0x10, first_section = 0x14, key_files = 0x10;
// A file: cartridge address, that of a table with a part for each course, and
// where the object starts in the unpacked file.
inline constexpr int file_rom = 0x0, file_course_table = 0x4, file_object = 0x8, file_bytes = 0x0C;

inline constexpr int next = 0x0, previous = 0x4;          // u32 links of a ring

// A road piece, see src/game_driving_line.cpp. The section of a segment with the
// top bit is an index into the piece's `drawn_sections` instead, in 12 bits.
inline constexpr int road_first = 0x10, road_length = 0x14, road_files = 0x18; // group fields
inline constexpr int segment_count = 0x08, piece_length = 0x0C, piece_start = 0x10;
inline constexpr int piece_camera_keys = 0x14;        // u16 for each course: the trackside camera key
inline constexpr int drawn_section_count = 0x1C, drawn_sections = 0x20; // s32; u32, u16[] section numbers
inline constexpr int wall_lists = 0x24, nodes = 0x28, node_bytes = 0x18;
inline constexpr int node_length = 0x0C;              // float32, of the segment that starts at the node
inline constexpr int node_walls = 0x14, node_section = 0x16; // u16 of the segment that starts at the node

inline constexpr int racing_first = 0x10, racing_files = 0x14; // racing line group fields

// Ground mesh, see src/game_ground_probe.cpp.
inline constexpr int triangles = 0x0, triangle_count = 0x4, vertices = 0x8, vertex_count = 0xC, links = 0x10;
inline constexpr int shared_places = 0x18, shared_place_count = 0x1C;
inline constexpr int vertex_bytes = 0x14, vertex_place = 0x10;

// A place on the road: u16 piece, u16 segment. In a vertex, `shared` instead
// of the piece means that courses differ, and the second number selects one of
// the mesh's places for this course.
inline constexpr int place_piece = 0, place_segment = 2, shared = 0xFFFF;

inline gpr item(gpr table, int64_t index, int bytes) { return ADD32(table, uint32_t(index) * uint32_t(bytes)); }

// The field of `base` that holds a pointer to at least `bytes`.
inline gpr pointer(uint8_t* rdram, gpr base, int field, uint32_t bytes = 4) {
    wdc_require_guest_range(ADD32(base, field), 4, 4);
    const gpr at = MEM_W(field, base);
    wdc_require_guest_range(at, bytes, 4);
    return at;
}
// The entry for an object of a group, and the object.
inline gpr entry(uint8_t* rdram, gpr group, int32_t number) {
    const gpr at = item(MEM_W(entries, group), number, 4);
    wdc_require_guest_range(at, 4, 4);
    return at;
}

// A drawn section, a member of a ring. Its props are not drawn in a mirror.
struct Section {
    static constexpr int next = 0x0, previous = 0x4;  // u32
    static constexpr int model = 0x08;                // u32
    static constexpr int position = 0x0C;             // s32[3], 16.16
    static constexpr int props = 0x18;                // u32, PlacedModel[]
    static constexpr int sections_ahead = 0x1C, sections_behind = 0x1D; // u8, how many a car on this one sees
    static constexpr int prop_count = 0x1E, sound_count = 0x1F; // u8
    static constexpr int sounds = 0x20;               // u32, CourseSound[]
    static constexpr int bytes = 0x24;
};
struct PlacedModel {
    static constexpr int model = 0x0;                 // u32
    static constexpr int position = 0x4;              // s32[3], 16.16
    static constexpr int bytes = 0x10;
};
// The rest of a sound is in src/game_sound_voices.cpp.
struct CourseSound {
    static constexpr int number = 0x0;                // u8
    static constexpr int position = 0x8;              // float32[3]
    static constexpr int bytes = 0x14;
};

// A gate across the road, a member of a ring; src/game_race_progress.cpp has the rest.
struct Gate {
    static constexpr int next = 0x0, previous = 0x4;  // u32
    static constexpr int end = 0x08, other_end = 0x14; // float32[3]
    static constexpr int not_on = 0x28;               // u16, a bit for each course
    static constexpr int bytes = 0x2C;
};

// A flight of the camera over the track.
struct Flight {
    static constexpr int from = 0x00, to = 0x0C, direction = 0x18; // float32[3]; which way it looks
    static constexpr int places = 0x24, place_bytes = 4; // for each course, the place on the road below
    static constexpr int not_on = 0x34;               // u16, a bit for each course
    static constexpr int bytes = 0x38;
};

// A key of a trackside camera, see src/game_scene_camera.cpp. A path has one
// point more than segments. A path that aims has two halves, where the camera
// is and what it looks at; one that rolls ends with the angle.
struct CameraKey {
    static constexpr int flags = 0x0;
    static constexpr int path = 0x4;                  // u32
    static constexpr int speed = 0x8;                 // float32, seconds in the file; 0 without a time
    static constexpr int bytes = 0xC;
};
struct CameraPath {
    static constexpr int segments = 0x0, points = 0x4;
    static constexpr int point_length = 0x0C;         // float32, to the next point; before it the float32[3] position
    static constexpr int point_bytes = 0x10;
};

// A freestanding object, see src/game_course_objects.cpp.
struct CourseObject {
    static constexpr int model = 0x00;                // u32
    static constexpr int root_joint = 0x10;           // u32, 0 without one
    static constexpr int animations = 0x14, animation_count = 0x18; // u32, JointAnimation[]
    static constexpr int root_animation = 0x20;       // u32, the one that moves the whole object, or 0
    static constexpr int sound = 0x24;                // u32, CourseSound, 0 without one
    static constexpr int bytes = 0x28;
};
// A clock (src/game_animation.cpp), then the joint it moves and its keys.
struct JointAnimation {
    static constexpr int key_count = 0x00, key = 0x04;
    static constexpr int fraction = 0x08;             // float32, of the way to the next key
    static constexpr int joint = 0x18, keys = 0x1C;   // u32
    static constexpr int bytes = 0x20;
};
// A key has the fields up to `scale` too.
struct Joint {
    static constexpr int position = 0x00, angles = 0x0C, pivot = 0x18; // float32[3]
    static constexpr int scale = 0x24;                // float32
    static constexpr int key_bytes = 0x28;
    static constexpr int children = 0x28, child_count = 0x2C; // u32 table of joints
    static constexpr int groups = 0x30, group_count = 0x34; // u32, PointGroup[]
    static constexpr int bytes = 0x38;
};
// Points of the model that a joint moves.
struct PointGroup {
    static constexpr int first = 0x0, count = 0x2;    // u16
    static constexpr int size = 0x4;                  // float32
    static constexpr int bytes = 0x8;
};

// How the files of a group's objects are loaded.
struct Kind {
    int files;                      // group field
    recomp_func_t* relocate;        // object, load address
    int first = -1;                 // group field, for objects that form a ring
    int table = -1, table_count = -1, table_item = 0; // object fields and bytes of an item: what differs by course
};
// Loads the objects `course` uses, one after another from `free` on, and
// returns what is free then. All other entries become 0. A ring runs in the
// order of the course's list.
inline int32_t load_objects(uint8_t* rdram, const Frame& frame, gpr group, int32_t free, int32_t course, const Kind& kind) {
    const auto list = [&] { return pointer(rdram, pointer(rdram, group, course_lists), int(uint32_t(course) * 4), 8); };
    const auto number_at = [&](int32_t i) {
        const gpr at = item(MEM_W(list_numbers, list()), i, 2);
        wdc_require_guest_range(at, 2, 2);
        return int32_t(AT_HU(at));
    };
    for (int32_t i = 0; i < int32_t(MEM_W(entry_count, group)); ++i) AT_W(entry(rdram, group, i)) = 0;
    gpr last = 0;
    for (int32_t i = 0; i < int32_t(MEM_W(list_count, list())); ++i) {
        const int32_t number = number_at(i);
        const auto file = [&] {
            const gpr at = item(MEM_W(kind.files, group), number, file_bytes);
            wdc_require_guest_range(at, file_bytes, 4);
            return at;
        };
        const auto object = [&] { return gpr(AT_W(entry(rdram, group, number))); };
        const int32_t bytes = frame.call(cartridge_unpacked_size, int32_t(MEM_W(file_rom, file())));
        frame.call(cartridge_unpack_file, free, int32_t(MEM_W(file_rom, file())), 0);
        AT_W(entry(rdram, group, number)) = MEM_W(file_object, file());
        frame.call(relocate_pointer, entry(rdram, group, number), free);
        frame.call(kind.relocate, object(), free);
        free = ADD32(free, bytes);
        if (kind.first >= 0) {
            if (last != 0) {
                MEM_W(next, last) = object();
                MEM_W(previous, object()) = last;
            }
            last = object();
        }
        if (kind.table >= 0) {
            const int32_t length = uint32_t(MEM_W(kind.table_count, object())) * kind.table_item;
            const int32_t start = uint32_t(MEM_W(file_course_table, file())) + uint32_t(course) * uint32_t(length);
            frame.call(cartridge_read, int32_t(MEM_W(kind.table, object())), start, int32_t(ADD32(start, length)), length);
        }
    }
    if (kind.first >= 0) {
        const gpr first = AT_W(entry(rdram, group, number_at(0)));
        MEM_W(kind.first, group) = first;
        if (last != 0) {
            MEM_W(next, last) = first;
            MEM_W(previous, first) = last;
        }
    }
    return free;
}

// Turns every link of a ring around, with visit(object) before and after(object)
// behind that.
template <typename Visit, typename After>
void reverse_ring(uint8_t* rdram, gpr first, Visit visit, After after) {
    if (first == 0) return;
    gpr at = first;
    do {
        visit(at);
        wdc_require_guest_range(at, previous + 4, 4);
        const gpr following = MEM_W(next, at);
        MEM_W(next, at) = MEM_W(previous, at);
        MEM_W(previous, at) = following;
        after(at);
        at = following;
    } while (at != first);
}
template <typename Visit>
void reverse_ring(uint8_t* rdram, gpr first, Visit visit) {
    reverse_ring(rdram, first, visit, [](gpr) {});
}
}
