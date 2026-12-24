#pragma once
#include "game_menu.h"

// The details panel at the bottom right of a menu page (Menu::details). It
// slides up over the picture's lower edge and scrolls its texts behind a
// frame. src/game_details_texts.cpp fills it, src/game_details_draw.cpp draws
// it. Runtime-owned guest RDRAM, game thread; y counts lines of the picture.
namespace wdc::menu {
struct Details {
    // Images, see src/game_image.cpp.
    static constexpr int frame_line = 0x00;  // I4, 304 x 1
    static constexpr int rating = 0x20;      // I4, 64 x 2: ten marks, one every 6 pixels
    static constexpr int background = 0x40;  // I4, 192 x 22
    static constexpr int scroll_button = 0x60, scroll_shade = 0x80; // 8 x 16, and its I4 shape to darken it
    static constexpr int helmet = 0xA0, logo = 0xC0; // RGBA16, 32 x 32, the team's
    static constexpr int logo_backing = 0xE0; // I4, 32 x 32
    static constexpr int gold_cup = 0x100, silver_cup = 0x120, bronze_cup = 0x140; // RGBA16, 32 x 31
    static constexpr int portrait = 0x160;   // CI8, 32 x 64: a face of the team
    static constexpr int flag = 0x180;       // CI8, 32 x 24: the team's country
    static constexpr int name_bar = 0x1A0, name_outline = 0x1C0; // I4, 160 x 10

    static constexpr int texts = 0x248;      // 25 text objects
    static constexpr int text_y = 0x7C0;     // s32: line 0 of the texts; it follows `scroll`
    static constexpr int panel_y = 0x7C4;    // s32: 184 open, 241 or so closed
    static constexpr int last_scroll = 0x7C8, scroll = 0x7CC; // s32 text lines of 7
    static constexpr int text_count = 0x7D0; // s32, for coloring and clearing them
    static constexpr int motion = 0x7D8;     // s32, a Motion
    static constexpr int points_width = 0x7DC; // s32: the career page's widest number
    static constexpr int bytes = 0x7E0;
};
enum Motion { closing, opening, resting };

inline gpr details_text(gpr panel, int index) { return ADD32(panel, Details::texts + index * Menu::label_bytes); }
}
