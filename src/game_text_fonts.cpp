#include "game_text.h"

extern "C" {
void func_800020B0(uint8_t*, recomp_context*); // ROM start: unpacked bytes
void func_80002200(uint8_t*, recomp_context*); // out, ROM start, async: read and unpack
void func_8003C9DC(uint8_t*, recomp_context*); // bytes: allocate
void func_80051028(uint8_t*, recomp_context*); // text, x, y: draw
void func_80051330(uint8_t*, recomp_context*); // text, string: draw a ticker line into its image
void func_80051468(uint8_t*, recomp_context*); // text, string, cell width or 0: draw letters into its image
void func_80051904(uint8_t*, recomp_context*); // text, string: draw digits into its image
void func_8006C910(uint8_t*, recomp_context*); // sprite, width, height, format
void func_8006C9C4(uint8_t*, recomp_context*); // sprite, red, green, blue
void func_8006CA28(uint8_t*, recomp_context*); // sprite: its image
void func_8006CA34(uint8_t*, recomp_context*); // sprite, image
void func_8006CA58(uint8_t*, recomp_context*); // sprite, one screen line per row
void func_8006F63C(uint8_t*, recomp_context*); // format, ...: debug print
}

// The fonts and the text objects that use them. Each font has a glyph sheet
// and a number of slots, images of one line of text. A slot holds one text at
// a time: giving it to another object changes what both show.
namespace {
using namespace wdc::text;
using wdc::guest::address;
using wdc::guest::Frame;

constexpr int picture_width = 320;

struct Slots {
    gpr count;  // s32: slots allocated for this screen
    gpr images; // s32[capacity]
    int capacity;
    int image_bytes;
};
constexpr Slots baby_slots{address(0x800DF80C), address(0x800DF5F8), 30, 0x370};
constexpr Slots small_slots{address(0x800DF808), address(0x800DF690), 20, 0x700};
constexpr Slots big_number_slots{address(0x800DF814), address(0x800DF6F0), 8, 0x480};
constexpr Slots small_number_slots{address(0x800DF810), address(0x800DF710), 8, 0x100};
constexpr Slots game_slots{address(0x800DF818), address(0x800DF738), 40, 0x410};
constexpr Slots small_game_slots{address(0x800DF81C), address(0x800DF7E0), 10, 0x4E0};
constexpr gpr ticker_image = address(0x800DF6E4); // s32: the only slot
constexpr int ticker_image_bytes = 0xAB0;

// Packed glyph sheets in the cartridge.
constexpr int32_t baby_rom = 0x9B1990, small_rom = 0x9B1BB0, ticker_rom = 0x9B1250, number_rom = 0x9B1F90,
    game_rom = 0x9B2140, small_game_rom = 0x9B24A0;

int32_t allocate(const Frame& frame, int32_t bytes) { return int32_t(frame.call(func_8003C9DC, bytes)); }
int32_t allocate_sheet(const Frame& frame, int32_t rom) {
    return allocate(frame, int32_t(frame.call(func_800020B0, rom)));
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
    frame.call(func_80002200, int32_t(MEM_W(0, sheet)), rom, 0);
}

// Empties a text object and points its sprite at an image.
void begin(uint8_t* rdram, const Frame& frame, gpr text, Font font, int32_t image, bool line_per_row) {
    MEM_W(Text::font, text) = font;
    MEM_B(Text::shadowed, text) = 0;
    MEM_W(Text::characters, text) = 0;
    frame.call(func_8006CA34, sprite(text), image);
    frame.call(func_8006CA58, sprite(text), line_per_row);
}
// The ROM only prints a message for a slot this screen did not allocate, then
// uses its stale pointer.
int32_t slot_image(uint8_t* rdram, const Frame& frame, const Slots& slots, int32_t slot, uint32_t message) {
    if (slot >= int32_t(MEM_W(0, slots.count))) frame.call(func_8006F63C, address(message));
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
    frame.call(func_80051904, text, string);
}
}

// USA func_80050710(big slots, small slots): loads the number font and makes
// its slots. Only a nonzero first count loads the sheet, which both sizes use.
extern "C" void func_80050710(uint8_t* rdram, recomp_context* ctx) {
    const int32_t big = int32_t(ctx->r4), small = int32_t(ctx->r5);
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(0, big_number_slots.count) = big;
    MEM_W(0, small_number_slots.count) = small;
    if (big != 0) load_font(rdram, frame, number_sheet, number_rom, big_number_slots);
    if (small != 0) allocate_slots(rdram, frame, small_number_slots);
}

// USA func_80050810(baby, small, ticker, game, small game slots): loads each
// letter font whose count is not zero and makes its slots. The ticker always
// has one. The Small sheet also belongs to a sprite, which func_8005118C draws.
extern "C" void func_80050810(uint8_t* rdram, recomp_context* ctx) {
    const int32_t baby = int32_t(ctx->r4), small = int32_t(ctx->r5), ticker = int32_t(ctx->r6);
    const int32_t game = int32_t(ctx->r7), small_game = MEM_W(0x10, ctx->r29);
    const Frame frame(rdram, ctx, 0x38);
    MEM_W(0, baby_slots.count) = baby;
    MEM_W(0, small_slots.count) = small;
    MEM_W(0, game_slots.count) = game;
    MEM_W(0, small_game_slots.count) = small_game;
    if (baby != 0) load_font(rdram, frame, baby_sheet, baby_rom, baby_slots);
    if (small != 0) {
        frame.call(func_8006CA34, small_glyphs, allocate_sheet(frame, small_rom));
        allocate_slots(rdram, frame, small_slots);
        frame.call(func_80002200, int32_t(frame.call(func_8006CA28, small_glyphs)), small_rom, 0);
        frame.call(func_8006C910, small_glyphs, 0x140, 0x10, i4);
        frame.call(func_8006C9C4, small_glyphs, 0xAF, 0xAF, 0xAF);
        frame.call(func_8006CA58, small_glyphs, 1);
    }
    if (ticker != 0) {
        MEM_W(0, ticker_sheet) = allocate_sheet(frame, ticker_rom);
        MEM_W(0, ticker_image) = allocate(frame, ticker_image_bytes);
        frame.call(func_80002200, int32_t(MEM_W(0, ticker_sheet)), ticker_rom, 0);
    }
    if (game != 0) load_font(rdram, frame, game_sheet, game_rom, game_slots);
    if (small_game != 0) load_font(rdram, frame, small_game_sheet, small_game_rom, small_game_slots);
}

// USA func_80050B28(text): its sprite.
extern "C" void func_80050B28(uint8_t*, recomp_context* ctx) {
    ctx->r2 = sprite(ctx->r4);
}

// USA func_80050B34(text): its number of characters.
extern "C" void func_80050B34(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4;
    wdc_require_guest_range(text, Text::bytes, 4);
    ctx->r2 = MEM_W(Text::characters, text);
}

// USA func_80050B40(text, slot, string): sets a text in the Baby font.
extern "C" void func_80050B40(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4, string = ctx->r6;
    const int32_t slot = int32_t(ctx->r5);
    wdc_require_guest_range(text, Text::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    begin(rdram, frame, text, Baby, slot_image(rdram, frame, baby_slots, slot, 0x8009DF10), true);
    frame.call(func_80051468, text, string, 0);
}

// USA func_80050BDC(text, slot, string, cell width): sets a text in the Small
// font. A cell width other than 0 centres every character in such a cell.
extern "C" void func_80050BDC(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4, string = ctx->r6;
    const int32_t slot = int32_t(ctx->r5), cell = int32_t(ctx->r7);
    wdc_require_guest_range(text, Text::bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    begin(rdram, frame, text, Small, slot_image(rdram, frame, small_slots, slot, 0x8009DF40), true);
    frame.call(func_80051468, text, string, cell);
}

// USA func_80050C7C(text, string): sets a text in the Ticker font's only slot.
extern "C" void func_80050C7C(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4, string = ctx->r5;
    wdc_require_guest_range(text, Text::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    begin(rdram, frame, text, Ticker, MEM_W(0, ticker_image), false);
    frame.call(func_80051330, text, string);
}

// USA func_80050CDC(text, slot, string): sets a number of up to 32 pixels.
extern "C" void func_80050CDC(uint8_t* rdram, recomp_context* ctx) {
    set_number(rdram, ctx, small_number_slots, 0x10, 0x8009DF74);
}

// USA func_80050D80(text, slot, string): sets a number of up to 144 pixels.
extern "C" void func_80050D80(uint8_t* rdram, recomp_context* ctx) {
    set_number(rdram, ctx, big_number_slots, 0x48, 0x8009DF94);
}

// USA func_80050E24(text, slot, string): sets a text in the Game font.
extern "C" void func_80050E24(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4, string = ctx->r6;
    const int32_t slot = int32_t(ctx->r5);
    wdc_require_guest_range(text, Text::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    begin(rdram, frame, text, Game, slot_image(rdram, frame, game_slots, slot, 0x8009DFB0), false);
    frame.call(func_80051468, text, string, 0);
}

// USA func_80050EC4(text, slot, string): sets a text in the Small Game font.
extern "C" void func_80050EC4(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4, string = ctx->r6;
    const int32_t slot = int32_t(ctx->r5);
    wdc_require_guest_range(text, Text::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    begin(rdram, frame, text, SmallGame, slot_image(rdram, frame, small_game_slots, slot, 0x8009DFE0), true);
    frame.call(func_80051468, text, string, 0);
}

// USA func_80050F64(text): its width in pixels.
extern "C" void func_80050F64(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4;
    wdc_require_guest_range(text, Text::bytes, 4);
    ctx->r2 = MEM_W(Text::width, text);
}

// USA func_80050F70(text): nothing. The ROM compares the font with 0 to 3 and
// returns either way.
extern "C" void func_80050F70(uint8_t*, recomp_context*) {
}

// USA func_80050FC4(text, red, green, blue): sets its colour.
extern "C" void func_80050FC4(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4;
    const uint8_t red = uint8_t(ctx->r5), green = uint8_t(ctx->r6), blue = uint8_t(ctx->r7);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8006C9C4, sprite(text), red, green, blue);
}

// USA func_80051010(text, shadowed): draws it with a black shadow or without.
extern "C" void func_80051010(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4;
    wdc_require_guest_range(text, Text::bytes, 4);
    MEM_B(Text::shadowed, text) = int8_t(ctx->r5);
}

// USA func_80051114(text, y, centre): draws it centred on a column, or on the
// picture when that is 0.
extern "C" void func_80051114(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4, y = ctx->r5;
    const int32_t centre = int32_t(ctx->r6);
    wdc_require_guest_range(text, Text::bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    const int32_t width = MEM_W(Text::width, text);
    const int32_t x = centre == 0 ? int32_t(uint32_t(picture_width) - uint32_t(width)) >> 1
                                  : int32_t(uint32_t(centre) - uint32_t(width >> 1));
    frame.call(func_80051028, text, x, y);
}

// USA func_80051164(text, right, y): draws it so that it ends at a column.
extern "C" void func_80051164(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4, y = ctx->r6;
    const uint32_t right = uint32_t(ctx->r5);
    wdc_require_guest_range(text, Text::bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80051028, text, right - uint32_t(MEM_W(Text::width, text)), y);
}
