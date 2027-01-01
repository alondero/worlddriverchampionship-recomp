#include "game_visibility.h"
#include "game_depth_sort.h"
#include "race_globals.h"
#include "recomp.h"
#include "guest_entries.h"
#include "guest_globals.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <limits>

namespace {
static_assert(globals::depth_sort_tails.address + wdc::depth_sort::max_buckets * sizeof(uint32_t) <=
    globals::track_section_list.address);

std::atomic<unsigned> policy{1};
unsigned settings() { return policy.load(std::memory_order_relaxed); }
bool node_valid(uint32_t address) {
    return address >= wdc::guest::program_start && address <= wdc::guest::ram_end - 0x24 && !(address & 3);
}
}
float wdc::visibility::distance_scale() {
    const unsigned distance = settings() & 0xffu;
    return distance == wdc::visibility::unlimited_draw_distance
        ? wdc::visibility::unlimited_draw_distance_scale : float(distance);
}
void wdc::visibility::configure(bool full_cars, bool full_track, int distance) {
    if (distance != wdc::visibility::unlimited_draw_distance) distance = std::clamp(distance, 1, 8);
    policy.store(unsigned(distance) |
        (full_cars ? 0x100u : 0u) | (full_track ? 0x200u : 0u), std::memory_order_relaxed);
}

// scene_draw_cars (src/game_scene_objects.cpp) asks before its car loop.
// The menu keeps three preview cars staged outside the original 4:3 camera;
// widening that camera exposes their shadows (and bodies at ultrawide).
// Title (44) and main menu (0) have no car preview. Suppress their draw loop
// explicitly, retaining the ROM's list finalization and all simulation updates.
// Game render thread, before BOSS submission. Read-only, game-owned u32 guest
// words in word-swapped RDRAM: frame_callback is the render callback dispatched by
// game_dispatch_scenes (set by frame_callback_set); active_scene is the active scene; menu_screen_page
// is menu 80092EE8 + 1928, the current page returned by screen_page.
// Only menu renderer menu_run_frame's primary scene scenes uses this policy.
// That scene storage is reused by races, so the callback guard is essential.
// Other renderers/scenes/pages
// (including transitions) retain the ROM count, so stale menu state is harmless.
// Fixed addresses are inside 8 MiB RDRAM; no pointers are dereferenced/retained.
// Remove when the guest menu owns explicit preview visibility.
bool wdc::visibility::hide_menu_cars(uint8_t* rdram) {
    if (uint32_t(globals::frame_callback(rdram)) != entry::menu_run_frame) return false;
    if (uint32_t(globals::active_scene(rdram)) != globals::scenes.address) return false;
    const int32_t page = globals::menu_screen_page(rdram);
    return page == 0 || page == 44;
}

// frame_arena_allocate (src/game_arena.cpp) asks before allocating its command
// arena on the scene-loading thread, after the prior scene's graphics drain.
// `bytes` is the arena size the scene requested and later publishes. The
// result is a KSEG0 base with `bytes` doubled, or 0 to use the ROM's
// allocator with `bytes` unchanged. The original 4 MiB heap has no bounds check. A larger arena there can push race effects
// into the framebuffers, where RDP writeback corrupts their guest pointers.
// Use a port-owned, 16-byte-aligned slice of the Expansion Pak area, inside
// both BOSS DMA range and the 8 MiB RDRAM image. It lasts until scene
// teardown. Original distance and other arena sizes use the ROM allocator.
uint32_t wdc::visibility::reserve_command_arena(uint32_t& bytes) {
    constexpr uint32_t base = globals::large_command_arena.address;
    static_assert(base + 0xC0000u <= globals::depth_sort_tails.address);
    const bool split = bytes == 0x60000u && split_in_full(); // only a race for two asks for that much
    if (((settings() & 0xffu) == 1 && !full_mirror() && !split) || (bytes != 0x40000u && bytes != 0x60000u)) return 0;
    bytes *= 2;
    return base;
}

// The same for the two arenas of polygon packets, one for each buffered frame.
// `bytes` is the size of one. More polygons take more packets: Unlimited with
// small faces and eight cars filled the ROM's 0x3C000 bytes on New Zealand,
// Sydney, Zurich and Black Forest, and whole models were left out. The result is
// the first of two doubled arenas, next to each other below the command arena.
// Without a reservation packet_fits() still keeps a full arena safe.
uint32_t wdc::visibility::reserve_packet_arenas(uint32_t& bytes) {
    constexpr uint32_t stock = 0x3C000u;
    static_assert(globals::long_visibility_lists.address + 2 * 2 * stock <= globals::large_command_arena.address);
    if ((!small_track_faces() && !small_car_faces() && !full_mirror() && !split_in_full()) || bytes != stock) return 0;
    bytes *= 2;
    return globals::long_visibility_lists.address;
}

// car_queue_draw (src/game_car_draw.cpp): the size its detail thresholds are
// compared with. Only the comparison changes; the car keeps its own size.
float wdc::visibility::car_detail_size(float size) {
    return settings() & 0x100u ? std::numeric_limits<float>::infinity() : size;
}
// course_object_draw (src/game_scene_objects.cpp): scale only the cutoff, in
// square world units; the measured distance is unchanged.
float wdc::visibility::scenery_cutoff(float squared) {
    const float scale = distance_scale();
    return squared * (scale * scale);
}
// tire_mark_draw (src/game_scene_sky.cpp) and smoke_queue_car
// (src/game_smoke_draw.cpp): the ROM draws tire marks and smoke within 128 units.
// `squared` is the sum of three s16 squares, which fits u32 but not s32. At the
// original distance it is compared signed, as in the ROM.
bool wdc::visibility::effect_too_far(int32_t squared) {
    constexpr int32_t farthest = 128;
    const float scale = distance_scale();
    if (scale == 1.0f) return squared > farthest * farthest;
    const uint32_t reach = uint32_t(farthest * scale); // at most 8192
    return uint32_t(squared) > reach * reach;
}
// polygon_sort_into_buckets and polygon_clip_and_add, and for cars car_faces_to_packets and the
// reflections: the ROM leaves out faces below a few square quarter pixels. A
// thing made of small faces, such as a lamp, then appears face by face
// at the distance where they pass that size, whatever the far limits are. Any
// choice to see further or in full detail draws them; see polygon::shows().
bool wdc::visibility::small_track_faces() {
    return (settings() & 0xffu) != 1 || (settings() & 0x200u);
}
bool wdc::visibility::small_car_faces() {
    return (settings() & 0xffu) != 1 || (settings() & 0x100u);
}
// track_section_draw (src/game_track_section.cpp) and course_object_draw
// (src/game_scene_objects.cpp): the detail index after multiplayer/mode
// remapping; 0 is the nearest.
int32_t wdc::visibility::track_detail(int32_t level) {
    return settings() & 0x200u ? 0 : level;
}

// track_list_visible_sections (src/game_track_list.cpp) asks before it builds its list.
// `start` is the current track section; ahead/behind are the authored section
// counts around it. Nodes are game-owned for this render call, with big-endian
// u32 next/previous links at +0/+4 accessed through word-swapped RDRAM
// helpers. Read only on the guest thread; never retain a pointer. The list at
// track_section_list holds 1024 pointers inside the 8 MiB RDRAM image.
// Validate the original walk before extending it, avoid duplicate/invalid
// links, and never exceed that bounded capacity. Invalid original input leaves
// the counts untouched; a bad extension stops at the last valid node.
void wdc::visibility::extend_sections(uint8_t* rdram, uint32_t start, int& ahead, int& behind) {
    const int scale = int(settings() & 0xffu);
    if (scale == 1) return;
    constexpr int capacity = wdc::visibility::max_track_sections;
    if (ahead < 0 || behind < 0 || ahead >= capacity || behind >= capacity || ahead + behind >= capacity) return;
    if (!node_valid(start)) return;
    std::array<uint32_t, capacity> seen{};
    int count = 1;
    seen[0] = start;
    auto step = [&](uint32_t& node, int offset) {
        const uint32_t next = uint32_t(MEM_W(offset, int32_t(node)));
        if (!node_valid(next) || count == capacity ||
            std::find(seen.begin(), seen.begin() + count, next) != seen.begin() + count) return false;
        seen[count++] = next;
        node = next;
        return true;
    };
    uint32_t front = start, back = start;
    for (int i = 0; i < ahead; ++i) if (!step(front, 0)) return;
    for (int i = 0; i < behind; ++i) if (!step(back, 4)) return;
    const bool unlimited = scale == wdc::visibility::unlimited_draw_distance;
    const int forward_target = unlimited ? capacity - 1 : ahead * scale;
    const int backward_target = unlimited ? capacity - 1 : behind * scale;
    int forward = ahead, backward = behind;
    bool more_front = true, more_back = true;
    // Alternate extensions so a long forward range cannot consume all slots.
    while (count < capacity && (more_front || more_back)) {
        more_front = more_front && forward < forward_target && step(front, 0);
        if (more_front) ++forward;
        more_back = more_back && backward < backward_target && step(back, 4);
        if (more_back) ++backward;
    }
    ahead = forward;
    behind = backward;
}
