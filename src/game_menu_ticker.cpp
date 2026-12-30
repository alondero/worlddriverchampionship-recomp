#include "game_screen.h"
#include "game_text.h"
#include "guest_globals.h"
#include "guest_texts.h"

extern "C" {
void cartridge_read(uint8_t*, recomp_context*); // out, ROM start, ROM end, async: read
void cartridge_unpacked_size(uint8_t*, recomp_context*); // packed file: unpacked bytes
void cartridge_unpack_file(uint8_t*, recomp_context*); // out, packed file, async: read and unpack
void heap_allocate(uint8_t*, recomp_context*); // bytes: allocate
void ticker_copy_name(uint8_t*, recomp_context*); // out, string: copy
void ticker_show_text(uint8_t*, recomp_context*); // ticker, string, style: show
void ticker_color_by_series(uint8_t*, recomp_context*); // ticker: take the colours of the series
void ticker_slide_step(uint8_t*, recomp_context*); // ticker: one step of its slide
void text_set_baby(uint8_t*, recomp_context*); // text, slot, string: set in the Baby font
void text_set_ticker(uint8_t*, recomp_context*); // text, string: set in the Ticker font
void text_font_check_empty(uint8_t*, recomp_context*); // text: nothing
void text_draw(uint8_t*, recomp_context*); // text, x, y: draw
void image_set_size_and_format(uint8_t*, recomp_context*); // image, width, height, format
void image_set_color(uint8_t*, recomp_context*); // image, red, green, blue
void image_get_texels(uint8_t*, recomp_context*); // image: its texels
void image_set_texels(uint8_t*, recomp_context*); // image, texels
void image_draw(uint8_t*, recomp_context*); // image, x, y, flip x, flip y: draw
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
}

// The menus' tickers, IFaceScrollBar in the ROM's messages: a line of text
// that runs across the picture without end, in as many copies as fill it. A
// ticker can hold the names of its page's lines, and slides out of sight below
// to change from one to another. src/game_menu_art.cpp draws the backing and
// clips the window; src/game_menu_transitions.cpp starts the slides. Game thread.
namespace {
using namespace wdc::screen;
using wdc::text::i4;

struct Ticker {
    static constexpr int speed = 0x0;      // s32, pixels for each update
    static constexpr int copies = 0x4, drawn = 0x8; // s32: how many fill the window, how many to draw
    static constexpr int offset = 0xC;     // s32: pixels moved, from minus the text's width to 0
    static constexpr int slide = 0x10;     // s32 Slide
    static constexpr int y = 0x14, resting_y = 0x18; // s32
    static constexpr int direction = 0x1C; // s32: 0 runs to the left, 1 to the right
    static constexpr int style = 0x20;     // s32 Style
    static constexpr int text = 0x24;
    static constexpr int names = 0x5C, name_bytes = 20, name_count = 10; // strings, one for each line of the page
    static constexpr int next_name = 0x124; // s32
    static constexpr int follows = 0x128;  // u8: it names the selected line
    static constexpr int stripe = 0x12C;   // image, a slanted stripe over the end of every copy
    static constexpr int bytes = 0x150;
};
enum Slide : int32_t {
    Still = 0,
    // Only two uncalled functions, at 8004F780 and 8004F798, set these, with a
    // speed of 16. When fewer copies are drawn than fill the window they stand
    // at its right end, in a ticker that runs to the right or to the left.
    RightEnd = 1, RightEndLeftwards = 2,
    Out = 3, In = 4, Change = 5,
};
enum Style : int32_t { Plain = 0, Striped = 2 }; // the second in the Ticker font and on a backing, `with_emblem` elsewhere
constexpr int below = 44;                 // pixels from its place to out of sight
constexpr int slide_speed = 4, change_speed = 7;
constexpr int window = 312, baby_slot = 19;

constexpr int32_t stripe_rom = 0x9B2890, backing_rom = 0x9B27F0, backing_end = stripe_rom;
constexpr Color gt2_text{78, 111, 178}, gt2_backing{10, 20, 56}, gt1_text{200, 120, 90}, gt1_backing{5, 5, 5};

gpr ticker_argument(recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Ticker::bytes, 4);
    return ctx->r4;
}
int32_t text_width(const Frame& frame, gpr ticker) {
    return int32_t(frame.call(text_pixel_width, ADD32(ticker, Ticker::text)));
}
void tint(const Frame& frame, gpr image, Color value) {
    frame.call(image_set_color, image, value.red, value.green, value.blue);
}
void set_backing_color(const Frame& frame, Color value) { tint(frame, globals::ticker_backing, value); }

// Sets the text in the style's font. True for the two styles there are.
bool set_text(const Frame& frame, gpr ticker, gpr string, int32_t style) {
    const gpr text = ADD32(ticker, Ticker::text);
    if (style == Plain) frame.call(text_set_baby, text, baby_slot, string);
    else if (style == Striped) frame.call(text_set_ticker, text, string);
    else return false;
    return true;
}
}

// ticker_copy_name(out, string): copies a string of up to 255 characters.
extern "C" void ticker_copy_name(uint8_t* rdram, recomp_context* ctx) {
    const gpr out = ctx->r4;
    gpr from = ctx->r5;
    uint8_t length = 0;
    for (int character; (character = MEM_BU(0, from)) != 0; from = ADD32(from, 1)) MEM_B(length++, out) = int8_t(character);
    MEM_B(length, out) = 0;
}

// ticker_load_art(): allocates and loads the stripe and the backing.
extern "C" void ticker_load_art(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const auto allocate = [&](gpr bytes) { return frame.call(heap_allocate, bytes); };
    globals::ticker_stripe_texels(rdram) = allocate(frame.call(cartridge_unpacked_size, stripe_rom));
    frame.call(image_set_texels, globals::ticker_backing, allocate(backing_end - backing_rom));
    frame.call(cartridge_unpack_file, int32_t(globals::ticker_stripe_texels(rdram)), stripe_rom, 0);
    frame.call(cartridge_read, frame.call(image_get_texels, globals::ticker_backing), backing_rom, backing_end, 0);
    frame.call(image_set_size_and_format, globals::ticker_backing, 304, 1, i4);
    set_backing_color(frame, gt2_backing);
}

// ticker_setup(ticker, string, style, direction, y): sets one up. The
// string must not be empty: the width of its text divides the window's.
extern "C" void ticker_setup(uint8_t* rdram, recomp_context* ctx) {
    const gpr ticker = ticker_argument(ctx), string = ctx->r5;
    const int32_t style = ctx->r6, direction = ctx->r7, y = wdc::guest::argument(rdram, ctx, 5);
    const Frame frame(rdram, ctx, 0x30);
    MEM_W(Ticker::speed, ticker) = 1;
    MEM_W(Ticker::direction, ticker) = direction;
    MEM_W(Ticker::y, ticker) = y;
    MEM_W(Ticker::resting_y, ticker) = y;
    MEM_W(Ticker::style, ticker) = style;
    if (set_text(frame, ticker, string, style)) {
        const gpr stripe = ADD32(ticker, Ticker::stripe);
        frame.call(image_set_texels, stripe, int32_t(globals::ticker_stripe_texels(rdram)));
        frame.call(image_set_size_and_format, stripe, 16, 18, i4);
    }
    frame.call(ticker_color_by_series, ticker);
    MEM_W(Ticker::copies, ticker) = window / text_width(frame, ticker) + 2;
    MEM_W(Ticker::offset, ticker) = -text_width(frame, ticker);
    MEM_B(Ticker::follows, ticker) = 0;
}

// ticker_follow_selected_line(ticker, on): whether it names the menu's selected line.
extern "C" void ticker_follow_selected_line(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(Ticker::follows, ticker_argument(ctx)) = int8_t(ctx->r5);
}

// ticker_follows_line(ticker): whether it does.
extern "C" void ticker_follows_line(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(Ticker::follows, ticker_argument(ctx));
}

// ticker_name_line(ticker, string, line): the name of a line. It has room for
// 19 characters; a longer one is cut by the next name.
extern "C" void ticker_name_line(uint8_t* rdram, recomp_context* ctx) {
    const gpr ticker = ticker_argument(ctx), string = ctx->r5;
    const int32_t line = ctx->r6;
    wdc_require_guest_index(line, Ticker::name_count);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(ticker_copy_name, ADD32(ticker, Ticker::names + line * Ticker::name_bytes), string);
}

// ticker_show_text(ticker, string, style): shows another text from now on.
extern "C" void ticker_show_text(uint8_t* rdram, recomp_context* ctx) {
    const gpr ticker = ticker_argument(ctx), string = ctx->r5;
    const int32_t style = ctx->r6;
    const Frame frame(rdram, ctx, 0x20);
    MEM_W(Ticker::style, ticker) = style;
    set_text(frame, ticker, string, style);
    frame.call(ticker_color_by_series, ticker);
    MEM_W(Ticker::offset, ticker) = -text_width(frame, ticker);
    MEM_W(Ticker::copies, ticker) = text_width(frame, ticker) != 0 ? window / text_width(frame, ticker) + 2 : 10;
    MEM_W(Ticker::drawn, ticker) = MEM_W(Ticker::copies, ticker);
}

// ticker_change_to_line(ticker, line): slides out and comes back with that name.
extern "C" void ticker_change_to_line(uint8_t* rdram, recomp_context* ctx) {
    const gpr ticker = ticker_argument(ctx);
    MEM_W(Ticker::speed, ticker) = 1;
    MEM_W(Ticker::next_name, ticker) = ctx->r5;
    MEM_W(Ticker::slide, ticker) = Change;
}

// ticker_move(ticker): moves it for one update of the menus.
extern "C" void ticker_move(uint8_t* rdram, recomp_context* ctx) {
    const gpr ticker = ticker_argument(ctx);
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(Ticker::offset, ticker) = MEM_W(Ticker::offset, ticker) + MEM_W(Ticker::speed, ticker);
    if (MEM_W(Ticker::slide, ticker) != Still) frame.call(ticker_slide_step, ticker);
    if (int32_t(MEM_W(Ticker::offset, ticker)) <= 0) return;
    const int32_t width = text_width(frame, ticker);
    MEM_W(Ticker::offset, ticker) = MEM_W(Ticker::offset, ticker) - width;
}

// ticker_slide_out(ticker): slides it out.
extern "C" void ticker_slide_out(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(Ticker::slide, ticker_argument(ctx)) = Out;
}

// ticker_slide_in(ticker): slides it in.
extern "C" void ticker_slide_in(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(Ticker::slide, ticker_argument(ctx)) = In;
}

// ticker_color_by_series(ticker): takes the colours of the open series: blue for
// GT2, orange for GT1. The backing is one image for all tickers.
extern "C" void ticker_color_by_series(uint8_t* rdram, recomp_context* ctx) {
    const gpr ticker = ticker_argument(ctx);
    const Frame frame(rdram, ctx, 0x18);
    const bool gt2 = globals::career_series(rdram) == 1;
    const Color value = gt2 ? gt2_text : gt1_text;
    tint(frame, ADD32(ticker, Ticker::stripe), value);
    color(frame, ADD32(ticker, Ticker::text), value);
    set_backing_color(frame, gt2 ? gt2_backing : gt1_backing);
}

// ticker_draw(ticker): draws the copies side by side, each with the
// stripe over its end. It leans the other way in a ticker that runs to the right.
extern "C" void ticker_draw(uint8_t* rdram, recomp_context* ctx) {
    const gpr ticker = ticker_argument(ctx), text = ADD32(ticker, Ticker::text);
    const Frame frame(rdram, ctx, 0x48);
    const auto get = [&](int field) -> int32_t { return MEM_W(field, ticker); };
    if (get(Ticker::copies) == 0) return;
    const int32_t width = text_width(frame, ticker);
    frame.call(text_font_check_empty, text);
    const int32_t y = get(Ticker::style) == Striped ? get(Ticker::y) : get(Ticker::y) + 20;
    const bool leftwards = get(Ticker::direction) == 0;
    // The ROM's counter is a u8.
    for (uint8_t copy = 0; copy < get(Ticker::drawn); ++copy) {
        uint32_t x = uint32_t(width) * copy;
        x += leftwards ? -uint32_t(width) - uint32_t(get(Ticker::offset)) : uint32_t(get(Ticker::offset));
        if (get(Ticker::slide) == (leftwards ? RightEndLeftwards : RightEnd))
            x += uint32_t(get(Ticker::copies) - get(Ticker::drawn)) * uint32_t(width);
        frame.call(text_draw, text, x, y);
        if (get(Ticker::style) != Plain)
            frame.call(image_draw, ADD32(ticker, Ticker::stripe), x + uint32_t(width) - 28, y, int(get(Ticker::direction) == 1), 0);
    }
}

// ticker_slide_step(ticker): one step of its slide. To change its text it goes
// out faster, and comes back at the usual speed.
extern "C" void ticker_slide_step(uint8_t* rdram, recomp_context* ctx) {
    const gpr ticker = ticker_argument(ctx);
    const Frame frame(rdram, ctx, 0x18);
    const auto set = [&](int field, int32_t value) { MEM_W(field, ticker) = value; };
    const int32_t y = MEM_W(Ticker::y, ticker), resting = MEM_W(Ticker::resting_y, ticker);
    const bool in_sight = y < resting + below;
    switch (int32_t(MEM_W(Ticker::slide, ticker))) {
    case Out:
        if (in_sight) set(Ticker::y, y + slide_speed);
        else set(Ticker::slide, Still);
        break;
    case In:
        if (resting < y) {
            set(Ticker::y, y - slide_speed);
        } else {
            set(Ticker::y, resting);
            set(Ticker::slide, Still);
        }
        break;
    case Change:
        if (in_sight) {
            set(Ticker::y, y + change_speed);
        } else {
            const gpr name = ADD32(ticker, Ticker::names + uint32_t(MEM_W(Ticker::next_name, ticker)) * Ticker::name_bytes);
            frame.call(ticker_show_text, ticker, name, int32_t(MEM_W(Ticker::style, ticker)));
            set(Ticker::slide, In);
        }
        break;
    default:
        frame.call(sdk_rmonPrintf_empty, rom_text::error_ifacescrollbar_m_transition); // "error--IFaceScrollBar::m_Transition\n"
        break;
    }
}
