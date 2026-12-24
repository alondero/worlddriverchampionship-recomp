#pragma once
#include "guest_call.h"
#include "guest_memory.h"

// Text objects, shared by src/game_text_fonts.cpp and src/game_text_glyphs.cpp.
// A text object owns no pixels: setting its string draws the glyphs into the
// 4-bit image of one slot of its font, which its sprite then shows as a whole.
// Game thread only.
namespace wdc::text {

struct Text {
    static constexpr int image_row = 0;   // s32: bytes in a row, number texts only
    static constexpr int characters = 4;  // s32
    static constexpr int width = 8, height = 0xC; // s32, pixels in use
    static constexpr int shadowed = 0x10; // u8
    static constexpr int sprite = 0x14, font = 0x34; // s32 Font
    static constexpr int bytes = 0x38;
};

// The game's debug messages call them baby, small, num, game and game small.
enum Font : int32_t { Baby, Small, Ticker, Number, Game, SmallGame };

inline constexpr gpr baby_sheet = guest::address(0x800DF5F0), ticker_sheet = guest::address(0x800DF6E0),
    number_sheet = guest::address(0x800DF6E8), game_sheet = guest::address(0x800DF730),
    small_game_sheet = guest::address(0x800DF7D8); // s32 pointers to 4-bit glyph sheets
inline constexpr gpr small_glyphs = guest::address(0x800DF670); // sprite: the Small font's sheet
inline constexpr int i4 = 1, ia4 = 2; // sprite formats

inline gpr sprite(gpr text) { return ADD32(text, Text::sprite); }
}
