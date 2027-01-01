#pragma once

// The car behind the menus, at Menu::preview: see src/game_menu_preview.cpp.
// Runtime-owned guest RDRAM; game thread.
namespace wdc::menu {
struct Preview {
    // Places on the driving line, src/game_driving_line.cpp.
    static constexpr int place_bytes = 0x4C, place_position = 0x30;
    static constexpr int places = 0x00;      // one for each slot; the first leads the row
    static constexpr int target = 0xE4;      // where the camera looks
    static constexpr int camera = 0x130;     // u32
    static constexpr int angle = 0x134;      // float32 radians, only while it comes or goes
    static constexpr int shown_seconds = 0x138; // float32, counted; nothing here reads it
    static constexpr int distance = 0x13C, height = 0x140; // float32 metres
    static constexpr int sway = 0x144;       // float32 radians, while a car is shown
    static constexpr int progress = 0x148;   // float32, 0 to 1: from the slot before to `slot`
    static constexpr int slot = 0x14C;       // s32
    static constexpr int frames = 0x154;     // s32
    static constexpr int phase = 0x158;      // s32 Phase
    static constexpr int unknown_160 = 0x160; // s32[3], one for each slot, set to -1; no reader known
    static constexpr int steps = 0x16C;      // s32, of a change
    static constexpr int unknown_170 = 0x170; // s32, cleared by the reset and while away; no reader known
    static constexpr int car = 0x174;        // u32: career record of the car shown
    static constexpr int waiting = 0x178, directions = 0x1A8, capacity = 12; // u32 cars and s32 `forwards`
    static constexpr int waiting_count = 0x1D8; // s32; the first is the one being shown
    static constexpr int forwards = 0x1DC;   // s32
    static constexpr int load = 0x1E0;       // u8: `car` still has to be loaded
    static constexpr int bytes = 0x1E4;
};
enum Phase : int32_t { Arrive = 0, Change = 1, Depart = 2, Showing = 3, Away = 4 };
}
