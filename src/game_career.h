#pragma once
#include "recomp.h"

// Career records read by menus, race setup, progression and the Controller
// Pak packer. Layout and callers: docs/cheats.md. Guest KSEG0 pointers into
// runtime-owned, word-swapped RDRAM; game thread; no pointer is retained.
namespace wdc::career {
inline constexpr uint32_t usual_career = 0x80097D00u;

struct Car {       // 20 bytes
    static constexpr int available = 0x0;   // u8
    static constexpr int companion = 0x1;   // u8, stored with `available`; unnamed in the ROM
    static constexpr int model = 0x8;       // u32
};
struct Team {      // 40 bytes
    static constexpr int bytes = 40;
    static constexpr int id = 0x0;          // u32
    static constexpr int available = 0x10;  // u8
    static constexpr int car_class = 0x14;  // u32
};
struct Track {     // 8 bytes
    static constexpr int layout = 0x0;      // u32
    static constexpr int available = 0x5;   // u8
};
struct Event {     // 112 bytes
    static constexpr int bytes = 112;
    static constexpr int available = 0x4C;  // u8
    static constexpr int id = 0x50;         // u32
};
struct Career {
    static constexpr int later_teams = 0x144;         // Team[8], ids 7 to 14
    static constexpr int later_events = 0x6E8;        // Event[8]
    static constexpr int restarts = 0x1060;           // s32, 0..9
    static constexpr int ending = 0x10FD;             // u8
    static constexpr int race_select = 0x10FE;        // u8
    static constexpr int infinite_restarts = 0x10FF;  // u8
    static constexpr int mirror_races = 0x1100;       // u8
};

// The stored class with no session-cheat view, for progression decisions.
gpr stored_team_class(uint8_t* rdram, gpr team);
}
