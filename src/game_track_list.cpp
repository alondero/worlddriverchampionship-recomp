#include "game_visibility.h"
#include "guest_memory.h"
#include "scene_commands.h"

extern "C" {
void func_8001A0C0(uint8_t*, recomp_context*); // vector, vector: subtract in place
void func_8001A74C(uint8_t*, recomp_context*); // out float[3], fixed s32[3]
void func_8001A8E8(uint8_t*, recomp_context*); // out matrix, camera, scale bits: prop facing
void func_8001FBB0(uint8_t*, recomp_context*); // positional sound source
void func_80022D84(uint8_t*, recomp_context*); // prepares the view volume
void func_80022E34(uint8_t*, recomp_context*); // corners, position, count: nonzero when outside it
void func_800230D4(uint8_t*, recomp_context*); // draws one section
void func_8002CF30(uint8_t*, recomp_context*); // matrix: arena copy
void func_80071580(uint8_t*, recomp_context*); // out matrix, x, y, z scale bits
}

// USA func_8002343C(): lists the track sections around the viewer, drops the
// ones outside the view and draws the rest, farthest first. Game thread.
// Sections are game-owned nodes with u32 next/previous links at +0/+4, in
// word-swapped RDRAM. They live until the track is unloaded; no pointer to one
// is kept here after the call, except in the list.
//
// The list is the port's 1024-entry one at 807F2880, not the ROM's at
// 800B2880, which has no room for longer draw distances. It holds u32 section
// addresses, is rebuilt in every call and read by the car draw in the same
// frame. It can go back once draw distance no longer needs more than 64 entries.
//
// The loader joins a course's sections in a ring, so a link is never broken in
// the ROM's tracks. If one is, a null link that ends a walk leaves an empty
// entry, which every pass skips as in the ROM. The ROM would read through any
// other bad link; the port stops with a message before it does.
namespace {
using wdc::guest::address;

constexpr gpr draw_track = address(0x8007DF70);
constexpr gpr active_scene = address(0x8007E570), views = address(0x8007E574);
constexpr gpr camera_path = address(0x8007E594);
constexpr gpr section_scale = address(0x8007E924), prop_scale = address(0x8007E928);
constexpr gpr section_count = address(0x8007E920);
constexpr gpr camera = address(0x8007ED6C), view_matrix = address(0x8007ED68);
constexpr gpr track = address(0x800821B0), course = address(0x800821B8);
constexpr gpr matrix = address(0x800B2980);
constexpr uint32_t section_bytes = 0x24;
constexpr uint32_t scale = 0x3D000000; // float32 1/32

gpr entry(int index) { return address(wdc::visibility::track_section_list + uint32_t(index) * 4); }
// The section at an index of the list, or 0 if it was left out.
gpr listed(uint8_t* rdram, int index) {
    const gpr section = MEM_W(0, entry(index));
    if (section != 0) wdc_require_guest_range(section, section_bytes, 4);
    return section;
}

// The section under the viewer: that of a recorded camera path or of the followed car.
gpr current_section(uint8_t* rdram, gpr scene) {
    gpr path = 0;
    uint32_t point = 0;
    if (const gpr recorded = MEM_W(0, camera_path); MEM_W(0x1400, scene) == 1 && recorded != 0) {
        const gpr step = ADD32(recorded, MEM_W(0, course) * 4 + 0x24);
        path = MEM_W(MEM_HU(0, step) * 4, MEM_W(0x4C, MEM_W(0, track)));
        point = MEM_HU(2, step);
    } else {
        const gpr car = MEM_W(0x2E0, scene);
        path = MEM_W(0x3C4, car);
        if (path != 0) point = MEM_W(0x3C8, car);
    }
    uint32_t section = 0;
    if (path != 0) {
        section = MEM_HU(0x3E, ADD32(path, point * 24)) & 0x8FFF;
        if (section & 0x8000) section = MEM_HU(0, ADD32(MEM_W(0x20, path), (section & 0xFFF) * 2));
        if (section == 0xFFFF) return 0;
    }
    return MEM_W(0, ADD32(MEM_W(0x34, MEM_W(0, track)), section * 4));
}

// Shorter for a four-way screen, and in coarser steps for a secondary view.
int range(uint8_t* rdram, gpr scene, int authored) {
    if (MEM_W(0, views) == 4) {
        if (authored >= 2) --authored;
        if (authored >= 8) --authored;
        return authored;
    }
    if (MEM_W(0x7C, scene) == 0) return authored;
    return authored >> 3 < 2 ? 2 : authored >> 3;
}
}

extern "C" void func_8002343C(uint8_t* rdram, recomp_context* ctx) {
    if (MEM_W(0, draw_track) == 0) return;
    const wdc::guest::Frame frame(rdram, ctx, 0x98);
    const gpr start = current_section(rdram, MEM_W(0, active_scene));
    if (start == 0) return;
    wdc_require_guest_range(start, section_bytes, 4);

    frame.call(func_80071580, matrix, scale, scale, scale);
    frame.call(func_8001A0C0, matrix + 0x30, ADD32(MEM_W(0, camera), 0x30));
    MEM_W(0, section_scale) = int32_t(frame.call(func_8002CF30, matrix));
    frame.call(func_8001A8E8, matrix, int32_t(MEM_W(0, camera)), scale);
    MEM_W(0, prop_scale) = int32_t(frame.call(func_8002CF30, matrix));

    const gpr scene = MEM_W(0, active_scene);
    int ahead = range(rdram, scene, MEM_BU(0x1C, start)), behind = range(rdram, scene, MEM_BU(0x1D, start));
    wdc::visibility::extend_sections(rdram, uint32_t(start), ahead, behind);

    // This section and those ahead of it, then those behind.
    int count = 0;
    MEM_W(0, entry(count++)) = int32_t(start);
    const auto walk = [&](int link, int steps) {
        gpr node = start;
        for (int i = 0; i < steps; ++i) {
            wdc_require_guest_range(node, section_bytes, 4);
            MEM_W(0, entry(count++)) = int32_t(node = MEM_W(link, node));
        }
    };
    walk(0, ahead);
    walk(4, behind);
    MEM_W(0, section_count) = count;

    if (MEM_W(0x7C, scene) == 0) {
        for (int i = int32_t(MEM_W(0, section_count)) - 1; i >= 0; --i) {
            const gpr section = listed(rdram, i);
            if (section == 0) continue;
            const gpr first = MEM_W(0x20, section), last = ADD32(first, MEM_BU(0x1F, section) * 20);
            for (gpr sound = first; sound != last; sound = ADD32(sound, 20)) frame.call(func_8001FBB0, sound);
        }
    }

    // The current section always stays.
    frame.call(func_80022D84);
    const gpr position = frame.local(0x40);
    for (int i = int32_t(MEM_W(0, section_count)) - 1; i > 0; --i) {
        const gpr section = listed(rdram, i);
        if (section == 0) continue;
        frame.call(func_8001A74C, position, ADD32(section, 0xC));
        // The model's last eight vertices, 6 bytes each, are its bounding box.
        const gpr model = MEM_W(8, section);
        const gpr corners = ADD32(MEM_W(0, model), int32_t(MEM_W(4, model)) * 6 - 0x30);
        if (frame.call(func_80022E34, corners, position, 8) != 0) MEM_W(0, entry(i)) = 0;
    }

    wdc::scene::command(rdram, 0x0403F870, uint32_t(MEM_W(0, view_matrix)) & 0xFFFFFF);
    for (int i = int32_t(MEM_W(0, section_count)) - 1; i >= 0; --i)
        if (const gpr section = listed(rdram, i); section != 0) frame.call(func_800230D4, section);
}
