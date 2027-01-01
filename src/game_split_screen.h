#pragma once
#include "game_camera.h"
#include "game_visibility.h"
#include "guest_globals.h"
#include <atomic>

// How two players share the picture. The SDL thread publishes the choice; the
// game thread reads it when a race loads and before each step. The layout is
// requested like the pause menu does it, and scene_apply_layout
// (src/game_scene_layout.cpp) applies it once the display allows it. Only
// globals of the game's own views are written: s32 next_scene_layout and
// next_scene_players, and a zero requested_display, which has the layout applied again.
namespace wdc::split_screen {
enum class Layout {
    Auto,       // side by side in a wide picture, otherwise stacked
    Stacked,    // one above the other, the game's NORM
    SideBySide, // the game's H-RES
    Console,    // what the game's own resolution option says; not offered
};
inline constexpr int stacked_views = 0, views_side_by_side = 1; // of scene_layout
inline std::atomic<Layout> chosen{Layout::Console};

// From 16:10 on a half beside the other is nearer to a full picture's shape than one above it.
inline int layout_for(Layout choice, float width_scale, int console) {
    if (choice == Layout::Console) return console;
    if (choice == Layout::Auto) return width_scale > 1.19f ? views_side_by_side : stacked_views;
    return choice == Layout::SideBySide ? views_side_by_side : stacked_views;
}
inline int wanted(int console) { return layout_for(chosen.load(std::memory_order_relaxed), camera::width_scale(), console); }

// Without settings, as in the checks against the ROM, split screen keeps the ROM's faults too.
inline bool as_in_rom() { return chosen.load(std::memory_order_relaxed) == Layout::Console; }

// What the last race or step used, for changes while a race runs. Game thread.
struct Followed { int layout = -1; bool detail = false; };
inline Followed followed;
inline int begin_race(int console) {
    const int layout = wanted(console);
    followed = {as_in_rom() ? -1 : layout, visibility::split_in_full()};
    return layout;
}
// A new choice, a window of another shape or other detail. The pause menu's own
// change stays until then.
inline void follow_settings(uint8_t* rdram) {
    if (globals::scene_count(rdram) != 4 || globals::scene_players(rdram) != 2 || followed.layout < 0) return;
    if (const int layout = wanted(followed.layout); layout != followed.layout) {
        followed.layout = layout;
        globals::next_scene_layout(rdram) = layout;
        globals::next_scene_players(rdram) = 2;
    }
    if (const bool detail = visibility::split_in_full(); detail != followed.detail) {
        followed.detail = detail;
        globals::requested_display(rdram) = 0;
    }
}
}
