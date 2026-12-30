#include "game_text.h"
#include "guest_globals.h"
#include "guest_texts.h"

extern "C" {
void cartridge_unpacked_size(uint8_t*, recomp_context*); // ROM start: unpacked bytes
void cartridge_unpack_file(uint8_t*, recomp_context*); // out, ROM start, async: read and unpack
void heap_allocate(uint8_t*, recomp_context*); // bytes: allocate
void text_draw(uint8_t*, recomp_context*); // text, x, y: draw
void glyphs_compose_ticker_line(uint8_t*, recomp_context*); // text, string: draw a ticker line into its image
void glyphs_compose_letters(uint8_t*, recomp_context*); // text, string, cell width or 0: draw letters into its image
void glyphs_compose_number(uint8_t*, recomp_context*); // text, string: draw digits into its image
void image_set_size_and_format(uint8_t*, recomp_context*); // sprite, width, height, format
void image_set_color(uint8_t*, recomp_context*); // sprite, red, green, blue
void image_get_texels(uint8_t*, recomp_context*); // sprite: its image
void image_set_texels(uint8_t*, recomp_context*); // sprite, image
void image_set_hires_row_height(uint8_t*, recomp_context*); // sprite, one screen line per row
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
}

// The fonts and the text objects that use them. Each font has a glyph sheet
// and a number of slots, images of one line of text. A slot holds one text at
// a time: giving it to another object changes what both show.
namespace {
using namespace wdc::text;
using wdc::guest::argument;
using wdc::guest::address;
using wdc::guest::Frame;

constexpr int picture_width = 320;

struct Slots {
    gpr count;  // s32: slots allocated for this screen
    gpr images; // s32[capacity]
    int capacity;
    int image_bytes;
};
constexpr Slots baby_slots{globals::baby_glyph_image_count, globals::baby_glyph_images, 30, 0x370};
constexpr Slots small_slots{globals::small_glyph_image_count, globals::small_glyph_images, 20, 0x700};
constexpr Slots big_number_slots{globals::big_number_glyph_image_count, globals::big_number_glyph_images, 8, 0x480};
constexpr Slots small_number_slots{globals::small_number_glyph_image_count, globals::small_number_glyph_images, 8, 0x100};
constexpr Slots game_slots{globals::game_glyph_image_count, globals::game_glyph_images, 40, 0x410};
constexpr Slots small_game_slots{globals::small_game_glyph_image_count, globals::small_game_glyph_images, 10, 0x4E0};
constexpr int ticker_image_bytes = 0xAB0;

// Packed glyph sheets in the cartridge.
constexpr int32_t baby_rom = 0x9B1990, small_rom = 0x9B1BB0, ticker_rom = 0x9B1250, number_rom = 0x9B1F90,
    game_rom = 0x9B2140, small_game_rom = 0x9B24A0;

int32_t allocate(const Frame& frame, int32_t bytes) { return int32_t(frame.call(heap_allocate, bytes)); }
int32_t allocate_sheet(const Frame& frame, int32_t rom) {
    return allocate(frame, int32_t(frame.call(cartridge_unpacked_size, rom)));
}
void allocate_slots(uint8_t* rdram, const Frame& frame, const Slots& slots) {
    for (int32_t i = 0; i < int32_t(MEM_W(0, slots.count)); ++i) {
        wdc_require_guest_index(i, slots.capacity);
        MEM_W(i * 4, slots.images) = allocate(frame, slots.image_bytes);
    }
}
void load_font(uint8_t* rdram, const Frame& frame, gpr sheet, int32_t rom, const Slots& slots) {
    MEM_W(0, sheet) = allocate_sheet(frame, rom);
    allocate_slots(rdram, frame, slots);
    frame.call(cartridge_unpack_file, int32_t(MEM_W(0, sheet)), rom, 0);
}

// Empties a text object and points its sprite at an image.
void begin(uint8_t* rdram, const Frame& frame, gpr text, Font font, int32_t image, bool line_per_row) {
    MEM_W(Text::font, text) = font;
    MEM_B(Text::shadowed, text) = 0;
    MEM_W(Text::characters, text) = 0;
    frame.call(image_set_texels, sprite(text), image);
    frame.call(image_set_hires_row_height, sprite(text), line_per_row);
}
// The ROM only prints a message for a slot this screen did not allocate, then
// uses its stale pointer.
int32_t slot_image(uint8_t* rdram, const Frame& frame, const Slots& slots, int32_t slot, uint32_t message) {
    if (slot >= int32_t(MEM_W(0, slots.count))) frame.call(sdk_rmonPrintf_empty, address(message));
    wdc_require_guest_index(slot, slots.capacity);
    return MEM_W(slot * 4, slots.images);
}
void set_number(uint8_t* rdram, recomp_context* ctx, const Slots& slots, int row_bytes, uint32_t message) {
    const gpr text = ctx->r4, string = ctx->r6;
    const int32_t slot = int32_t(ctx->r5);
    wdc_require_guest_range(text, Text::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const int32_t image = slot_image(rdram, frame, slots, slot, message);
    MEM_W(Text::image_row, text) = row_bytes;
    begin(rdram, frame, text, Number, image, false);
    frame.call(glyphs_compose_number, text, string);
}
}

// font_load_numbers(big slots, small slots): loads the number font and makes
// its slots. Only a nonzero first count loads the sheet, which both sizes use.
extern "C" void font_load_numbers(uint8_t* rdram, recomp_context* ctx) {
    const int32_t big = int32_t(ctx->r4), small = int32_t(ctx->r5);
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(0, big_number_slots.count) = big;
    MEM_W(0, small_number_slots.count) = small;
    if (big != 0) load_font(rdram, frame, globals::number_glyph_sheet, number_rom, big_number_slots);
    if (small != 0) allocate_slots(rdram, frame, small_number_slots);
}

// font_load_letters(baby, small, ticker, game, small game slots): loads each
// letter font whose count is not zero and makes its slots. The ticker always
// has one. The Small sheet also belongs to a sprite, which glyphs_draw_small_character draws.
extern "C" void font_load_letters(uint8_t* rdram, recomp_context* ctx) {
    const int32_t baby = int32_t(ctx->r4), small = int32_t(ctx->r5), ticker = int32_t(ctx->r6);
    const int32_t game = int32_t(ctx->r7), small_game = argument(rdram, ctx, 5);
    const Frame frame(rdram, ctx, 0x38);
    MEM_W(0, baby_slots.count) = baby;
    MEM_W(0, small_slots.count) = small;
    MEM_W(0, game_slots.count) = game;
    MEM_W(0, small_game_slots.count) = small_game;
    if (baby != 0) load_font(rdram, frame, globals::baby_glyph_sheet, baby_rom, baby_slots);
    if (small != 0) {
        frame.call(image_set_texels, globals::small_glyph_sheet, allocate_sheet(frame, small_rom));
        allocate_slots(rdram, frame, small_slots);
        frame.call(cartridge_unpack_file, int32_t(frame.call(image_get_texels, globals::small_glyph_sheet)), small_rom, 0);
        frame.call(image_set_size_and_format, globals::small_glyph_sheet, 0x140, 0x10, i4);
        frame.call(image_set_color, globals::small_glyph_sheet, 0xAF, 0xAF, 0xAF);
        frame.call(image_set_hires_row_height, globals::small_glyph_sheet, 1);
    }
    if (ticker != 0) {
        globals::ticker_glyph_sheet(rdram) = allocate_sheet(frame, ticker_rom);
        globals::ticker_glyph_image(rdram) = allocate(frame, ticker_image_bytes);
        frame.call(cartridge_unpack_file, int32_t(globals::ticker_glyph_sheet(rdram)), ticker_rom, 0);
    }
    if (game != 0) load_font(rdram, frame, globals::game_glyph_sheet, game_rom, game_slots);
    if (small_game != 0) load_font(rdram, frame, globals::small_game_glyph_sheet, small_game_rom, small_game_slots);
}

// text_sprite(text): its sprite.
extern "C" void text_sprite(uint8_t*, recomp_context* ctx) {
    ctx->r2 = sprite(ctx->r4);
}

// text_character_count(text): its number of characters.
extern "C" void text_character_count(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4;
    wdc_require_guest_range(text, Text::bytes, 4);
    ctx->r2 = MEM_W(Text::characters, text);
}

// text_set_baby(text, slot, string): sets a text in the Baby font.
extern "C" void text_set_baby(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4, string = ctx->r6;
    const int32_t slot = int32_t(ctx->r5);
    wdc_require_guest_range(text, Text::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    begin(rdram, frame, text, Baby, slot_image(rdram, frame, baby_slots, slot, rom_text::danger_jimmy_joe_baby_buffer_exceeded.address), true);
    frame.call(glyphs_compose_letters, text, string, 0);
}

// text_set_small(text, slot, string, cell width): sets a text in the Small
// font. A cell width other than 0 centres every character in such a cell.
extern "C" void text_set_small(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4, string = ctx->r6;
    const int32_t slot = int32_t(ctx->r5), cell = int32_t(ctx->r7);
    wdc_require_guest_range(text, Text::bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    begin(rdram, frame, text, Small, slot_image(rdram, frame, small_slots, slot, rom_text::danger_will_robinson_small_buffer_exceeded.address), true);
    frame.call(glyphs_compose_letters, text, string, cell);
}

// text_set_ticker(text, string): sets a text in the Ticker font's only slot.
extern "C" void text_set_ticker(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4, string = ctx->r5;
    wdc_require_guest_range(text, Text::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    begin(rdram, frame, text, Ticker, globals::ticker_glyph_image(rdram), false);
    frame.call(glyphs_compose_ticker_line, text, string);
}

// text_set_small_number(text, slot, string): sets a number of up to 32 pixels.
extern "C" void text_set_small_number(uint8_t* rdram, recomp_context* ctx) {
    set_number(rdram, ctx, small_number_slots, 0x10, rom_text::num_small_buffer_exceeded.address);
}

// text_set_big_number(text, slot, string): sets a number of up to 144 pixels.
extern "C" void text_set_big_number(uint8_t* rdram, recomp_context* ctx) {
    set_number(rdram, ctx, big_number_slots, 0x48, rom_text::num_big_buffer_exceeded.address);
}

// text_set_game(text, slot, string): sets a text in the Game font.
extern "C" void text_set_game(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4, string = ctx->r6;
    const int32_t slot = int32_t(ctx->r5);
    wdc_require_guest_range(text, Text::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    begin(rdram, frame, text, Game, slot_image(rdram, frame, game_slots, slot, rom_text::warning_game_font_buffer_exceeedededded.address), false);
    frame.call(glyphs_compose_letters, text, string, 0);
}

// text_set_small_game(text, slot, string): sets a text in the Small Game font.
extern "C" void text_set_small_game(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4, string = ctx->r6;
    const int32_t slot = int32_t(ctx->r5);
    wdc_require_guest_range(text, Text::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    begin(rdram, frame, text, SmallGame, slot_image(rdram, frame, small_game_slots, slot, rom_text::warning_game_small_font_buffer_exceeded.address), true);
    frame.call(glyphs_compose_letters, text, string, 0);
}

// text_pixel_width(text): its width in pixels.
extern "C" void text_pixel_width(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4;
    wdc_require_guest_range(text, Text::bytes, 4);
    ctx->r2 = MEM_W(Text::width, text);
}

// text_font_check_empty(text): nothing. The ROM compares the font with 0 to 3 and
// returns either way.
extern "C" void text_font_check_empty(uint8_t*, recomp_context*) {
}

// text_set_color(text, red, green, blue): sets its colour.
extern "C" void text_set_color(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4;
    const uint8_t red = uint8_t(ctx->r5), green = uint8_t(ctx->r6), blue = uint8_t(ctx->r7);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(image_set_color, sprite(text), red, green, blue);
}

// text_set_shadow(text, shadowed): draws it with a black shadow or without.
extern "C" void text_set_shadow(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4;
    wdc_require_guest_range(text, Text::bytes, 4);
    MEM_B(Text::shadowed, text) = int8_t(ctx->r5);
}

// text_draw_centered(text, y, centre): draws it centred on a column, or on the
// picture when that is 0.
extern "C" void text_draw_centered(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4, y = ctx->r5;
    const int32_t centre = int32_t(ctx->r6);
    wdc_require_guest_range(text, Text::bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    const int32_t width = MEM_W(Text::width, text);
    const int32_t x = centre == 0 ? int32_t(uint32_t(picture_width) - uint32_t(width)) >> 1
                                  : int32_t(uint32_t(centre) - uint32_t(width >> 1));
    frame.call(text_draw, text, x, y);
}

// text_draw_right_aligned(text, right, y): draws it so that it ends at a column.
extern "C" void text_draw_right_aligned(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4, y = ctx->r6;
    const uint32_t right = uint32_t(ctx->r5);
    wdc_require_guest_range(text, Text::bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(text_draw, text, right - uint32_t(MEM_W(Text::width, text)), y);
}
