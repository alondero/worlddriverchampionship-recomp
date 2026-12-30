#include "game_text.h"
#include "guest_globals.h"

#include <algorithm>
#include <iterator>

extern "C" {
void glyphs_compose_letters(uint8_t*, recomp_context*); // text, string, cell width or 0: draw letters into its image
void glyphs_copy_one(uint8_t*, recomp_context*); // text, sheet, sheet row bytes, rows, image row bytes, column, x, width, gap, filler: copy a glyph
void image_set_size_and_format(uint8_t*, recomp_context*); // sprite, width, height, format
void image_set_color(uint8_t*, recomp_context*); // sprite, red, green, blue
void image_get_color(uint8_t*, recomp_context*); // sprite, u8 out[3]: its colour
void image_get_texels(uint8_t*, recomp_context*); // sprite: its image
void image_set_hires_row_height(uint8_t*, recomp_context*); // sprite, one screen line per row
void image_get_hires_row_height(uint8_t*, recomp_context*); // sprite: one screen line per row
void image_draw_part_of_width(uint8_t*, recomp_context*); // sprite, x, y, first column, width: draw part
}

// Draws strings into the images of text objects. A font is a sheet of 4-bit
// glyphs side by side and an s32 table of their first columns; a glyph ends
// where the next one starts. The sheet's first byte is two empty pixels, whose
// value fills the gaps between glyphs.
namespace {
using namespace wdc::text;
using wdc::guest::address;
using wdc::guest::Frame;

// Letter fonts have a to z, then the characters of the first string, or fewer.
constexpr int symbol_count = 33, letters = 26;

struct Letters {
    gpr columns;   // s32[glyphs + 1]
    int glyphs;
    int sheet_row; // bytes
    int image_row; // bytes
    int height;
    int space;     // the glyph whose column stands for a space, which copies none
    gpr sheet;     // s32 pointer; the Small sheet belongs to a sprite
};
constexpr int ticker_space = 49;
constexpr Letters fonts[] = {
    {globals::baby_glyph_cells, 56, 0x70, 0x50, 11, 55, globals::baby_glyph_sheet},
    {globals::small_glyph_columns, 56, 0xA0, 0x70, 16, 55, 0},
    {globals::ticker_glyph_columns, 51, 0x130, 0x98, 18, ticker_space, globals::ticker_glyph_sheet},
    {},
    {globals::game_glyph_cells, 60, 0x100, 0x68, 10, 59, globals::game_glyph_sheet},
    {globals::small_game_glyph_cells, 60, 0xA0, 0x68, 12, 59, globals::small_game_glyph_sheet},
};
constexpr int number_glyphs = 14, number_space = 13, number_sheet_row = 0x58, number_height = 16;

// The characters of these fonts overlap by two pixels.
bool uses(uint8_t* rdram, gpr text, Font font) { return MEM_W(Text::font, text) == font; }
bool overlaps(uint8_t* rdram, gpr text) { return uses(rdram, text, Game) || uses(rdram, text, SmallGame); }

// The place of a character in a string of `count`, or -1.
int find(uint8_t* rdram, gpr string, int count, uint8_t character) {
    for (int i = 0; i < count; ++i) if (MEM_BU(i, string) == character) return i;
    return -1;
}
int symbol_glyph(uint8_t* rdram, uint8_t character) {
    const int at = find(rdram, globals::glyph_symbols, symbol_count, character);
    return at < 0 ? -1 : letters + at;
}
int letter_glyph(uint8_t* rdram, uint8_t character) {
    if (character >= 'a' && character <= 'z') return character - 'a';
    if (character >= 'A' && character <= 'Z') return character - 'A';
    return symbol_glyph(rdram, character);
}

// Where each glyph starts in the sheet, s32. The ROM reads most as their low half.
constexpr int low_u16 = 2;
struct Glyph { int32_t column, width; };
Glyph glyph(uint8_t* rdram, gpr columns, int index) {
    const int32_t column = MEM_HU(index * 4 + low_u16, columns);
    return {column, uint8_t(MEM_W((index + 1) * 4, columns) - column)};
}
}

// glyphs_draw_small_character(text, character, x, y): draws one Small character straight
// from the font's sheet, with the text's shadow and, only then, its colour.
// An unknown character, or a capital letter, shows as an a.
extern "C" void glyphs_draw_small_character(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4;
    const uint8_t character = uint8_t(ctx->r5);
    const uint32_t x = uint32_t(ctx->r6), y = uint32_t(ctx->r7);
    const Frame frame(rdram, ctx, 0x40);
    if (character == ' ') return;
    wdc_require_guest_range(text, Text::bytes, 4);
    const bool lower_case = character >= 'a' && character <= 'z';
    const int index = lower_case ? character - 'a' : std::max(symbol_glyph(rdram, character), 0);
    const int32_t column = MEM_W(index * 4, globals::small_glyph_columns);
    const int32_t width = MEM_W((index + 1) * 4, globals::small_glyph_columns) - column;
    const auto draw = [&](uint32_t at_x, uint32_t at_y) {
        frame.call(image_draw_part_of_width, globals::small_glyph_sheet, at_x, at_y, column, width);
    };
    frame.call(image_set_hires_row_height, globals::small_glyph_sheet, frame.call(image_get_hires_row_height, sprite(text)) != 0);
    if (MEM_BU(Text::shadowed, text) != 0) {
        const gpr color = frame.local(0x2C);
        frame.call(image_get_color, sprite(text), color);
        frame.call(image_set_color, globals::small_glyph_sheet, 0, 0, 0);
        draw(x + 1, y + 1);
        frame.call(image_set_color, globals::small_glyph_sheet, MEM_BU(Rgb::red, color), MEM_BU(Rgb::green, color), MEM_BU(Rgb::blue, color));
    }
    draw(x, y);
}

// glyphs_compose_ticker_line(text, string): draws a Ticker line, then a gap of 40
// pixels. The middle 16 are transparent: ticker_draw draws the ticker's emblem
// there.
extern "C" void glyphs_compose_ticker_line(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4, string = ctx->r5;
    constexpr int before = 12, emblem = 16, after = 12;
    const Letters& font = fonts[Ticker];
    wdc_require_guest_range(text, Text::bytes, 4);
    const Frame frame(rdram, ctx, 0x38);
    MEM_W(Text::width, text) = 0;
    MEM_W(Text::height, text) = font.height;
    frame.call(glyphs_compose_letters, text, string, 0);
    const auto fill = [&](int offset, int pixels, bool empty) {
        const gpr sheet = globals::ticker_glyph_sheet(rdram);
        const int32_t filler = empty ? 0 : AT_BU(sheet);
        frame.call(glyphs_copy_one, text, sheet, font.sheet_row, int32_t(MEM_W(Text::height, text)), font.image_row,
            int32_t(MEM_W(ticker_space * 4, globals::ticker_glyph_columns)), uint32_t(MEM_W(Text::width, text)) + offset, 0, pixels, filler);
    };
    fill(0, before, false);
    fill(before, emblem, true);
    fill(before + emblem, after, false);
    MEM_W(Text::width, text) = MEM_W(Text::width, text) + before + emblem + after;
    frame.call(image_set_size_and_format, sprite(text), font.image_row * 2, int32_t(MEM_W(Text::height, text)), i4);
}

// glyphs_compose_letters(text, string, cell width or 0): draws a string in any font
// but Number and counts its characters and pixels. Glyphs stand one pixel
// apart, except in the Game font and before a comma. A cell width centres each
// in a cell instead, with the odd pixel on the left.
extern "C" void glyphs_compose_letters(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4, string = ctx->r5;
    const int32_t cell = int32_t(ctx->r6);
    wdc_require_guest_range(text, Text::bytes, 4);
    const int32_t face = MEM_W(Text::font, text);
    wdc_require_guest_index(face, std::size(fonts));
    const Letters& font = fonts[face];
    wdc_require_guest_index(font.glyphs - 1, letters + symbol_count + 1);
    const Frame frame(rdram, ctx, 0x90);
    MEM_W(Text::width, text) = 0;
    MEM_W(Text::height, text) = 0;
    const Glyph space{MEM_HU(font.space * 4 + low_u16, font.columns), 0};
    const gpr sheet = face == Small ? frame.call(image_get_texels, globals::small_glyph_sheet) : gpr(AT_W(font.sheet));
    MEM_W(Text::height, text) = font.height;
    const auto copy = [&](Glyph shape, int32_t gap) {
        frame.call(glyphs_copy_one, text, sheet, font.sheet_row, int32_t(MEM_W(Text::height, text)), font.image_row,
            shape.column, int32_t(MEM_W(Text::width, text)), shape.width, gap, AT_BU(sheet));
        MEM_W(Text::width, text) = MEM_W(Text::width, text) + shape.width + gap;
    };
    constexpr int following = 1; // the next character
    for (gpr at = string; AT_BU(at) != 0;) {
        MEM_W(Text::characters, text) = MEM_W(Text::characters, text) + 1;
        const int index = letter_glyph(rdram, AT_BU(at));
        Glyph shape = space;
        int32_t gap;
        if (index >= 0 && index < font.glyphs) {
            shape = glyph(rdram, font.columns, index);
            if (cell != 0) {
                const int32_t spare = cell - shape.width;
                const uint8_t left = uint8_t((spare >> 1) + (spare & 1));
                copy({shape.column, 0}, left);
                gap = uint8_t(left - (spare & 1));
            } else {
                gap = MEM_BU(following, at) == ',' || uses(rdram, text, Game) ? 0 : 1;
            }
        } else {
            gap = cell != 0 ? uint8_t(cell)
                            : uses(rdram, text, Ticker) ? 8 : 4;
        }
        copy(shape, gap);
        at = ADD32(at, 1);
        const uint8_t next = AT_BU(at);
        if (overlaps(rdram, text) && next != 0 && next != ' ') MEM_W(Text::width, text) = MEM_W(Text::width, text) - 2;
    }
    const auto format = [&](int kind) {
        frame.call(image_set_size_and_format, sprite(text), font.image_row * 2, int32_t(MEM_W(Text::height, text)), kind);
    };
    format(i4);
    if (overlaps(rdram, text)) format(ia4);
}

// glyphs_compose_number(text, string): draws a number, and counts its characters
// and pixels. Each glyph but the last of a word runs a pixel into the next,
// and is overwritten there.
extern "C" void glyphs_compose_number(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4;
    wdc_require_guest_range(text, Text::bytes, 4);
    const Frame frame(rdram, ctx, 0x58);
    MEM_W(Text::width, text) = 0;
    const gpr sheet = globals::number_glyph_sheet(rdram);
    MEM_W(Text::height, text) = number_height;
    const Glyph space{MEM_HU(number_space * 4 + low_u16, globals::number_glyph_columns), 0};
    for (gpr at = ctx->r5; AT_BU(at) != 0;) {
        MEM_W(Text::characters, text) = MEM_W(Text::characters, text) + 1;
        const int index = find(rdram, globals::glyph_digits, number_glyphs, AT_BU(at));
        const bool known = index >= 0;
        const Glyph shape = known ? glyph(rdram, globals::number_glyph_columns, index) : space;
        const int32_t gap = known ? 1 : 4;
        frame.call(glyphs_copy_one, text, sheet, number_sheet_row, number_height, int32_t(MEM_W(Text::image_row, text)),
            shape.column, int32_t(MEM_W(Text::width, text)), shape.width, gap, AT_BU(sheet));
        at = ADD32(at, 1);
        const uint8_t next = AT_BU(at);
        const int32_t overlap = next != 0 && next != ' ' ? 2 : 0;
        MEM_W(Text::width, text) = MEM_W(Text::width, text) + shape.width + gap - overlap;
    }
    frame.call(image_set_size_and_format, sprite(text), uint32_t(MEM_W(Text::image_row, text)) * 2, number_height, ia4);
}

// glyphs_copy_one(text, sheet, sheet row bytes, rows, image row bytes, first
// column, x, width, gap, filler): copies a glyph into the text's image at x
// and fills the gap after it. Columns are 4-bit pixels, the high half of a
// byte first. Where the overlapping fonts meet, the first column keeps the
// last glyph's pixels too.
extern "C" void glyphs_copy_one(uint8_t* rdram, recomp_context* ctx) {
    // The arguments on the stack.
    constexpr int image_row_at = 0x10, column_at = 0x14, x_at = 0x18, width_at = 0x1C, gap_at = 0x20;
    constexpr int filler_at = 0x27; // u8, the low byte of its word
    const gpr text = ctx->r4, stack = ctx->r29;
    const uint32_t sheet = uint32_t(ctx->r5), sheet_row = uint32_t(ctx->r6);
    const uint32_t rows = uint32_t(ctx->r7), image_row = MEM_W(image_row_at, stack);
    const uint32_t column = MEM_W(column_at, stack), x = MEM_W(x_at, stack);
    const uint32_t width = MEM_W(width_at, stack), gap = MEM_W(gap_at, stack);
    const uint8_t filler = MEM_BU(filler_at, stack) & 0xF;
    const Frame frame(rdram, ctx, 0x68);
    const uint32_t image = uint32_t(frame.call(image_get_texels, sprite(text)));
    const auto low_half = [](uint32_t pixel) { return (pixel & 1) != 0; };
    const auto byte = [](uint32_t line, uint32_t pixel) { return address(line + uint32_t(int32_t(pixel) >> 1)); };
    const auto pixel = [&](uint32_t line, uint32_t at) -> uint8_t {
        const uint8_t pair = AT_BU(byte(line, at));
        return low_half(at) ? pair & 0xF : pair >> 4;
    };
    const auto put = [&](uint32_t line, uint32_t at, uint8_t value) {
        const uint8_t pair = AT_BU(byte(line, at));
        AT_B(byte(line, at)) = int8_t(low_half(at) ? (pair & 0xF0) | value : (pair & 0xF) | value << 4);
    };
    for (uint32_t row = 0; row < rows; ++row) {
        const uint32_t from = sheet + row * sheet_row, to = image + row * image_row;
        for (uint32_t i = 0; i < width; ++i) {
            const bool meets = i == 0 && overlaps(rdram, text) && MEM_W(Text::width, text) != 0;
            put(to, x + i, pixel(from, column + i) | (meets ? pixel(to, x) : 0));
        }
        for (uint32_t i = 0; i < gap; ++i) put(to, x + width + i, filler);
    }
}

// text_copy_name_12(out, name): copies at most 12 characters and ends them.
extern "C" void text_copy_name_12(uint8_t* rdram, recomp_context* ctx) {
    const gpr out = ctx->r4, name = ctx->r5;
    constexpr int longest = 12;
    int length = 0;
    for (; length < longest && MEM_BU(length, name) != 0; ++length) MEM_B(length, out) = MEM_BU(length, name);
    MEM_B(length, out) = 0;
}
