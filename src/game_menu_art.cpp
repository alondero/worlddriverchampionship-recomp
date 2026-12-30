#include "game_career.h"
#include "game_hud.h"
#include "guest_call.h"
#include "guest_memory.h"

extern "C" {
void ticker_draw(uint8_t*, recomp_context*); // ticker scrolling pass
void text_set_color(uint8_t*, recomp_context*); // text, red, green, blue
void text_draw(uint8_t*, recomp_context*); // text, x, y
void career_gt1_events_offered(uint8_t*, recomp_context*); // career -> any GT1 event available
void career_gt1_teams_offered(uint8_t*, recomp_context*); // career -> any GT1 team available
void image_draw(uint8_t*, recomp_context*); // sprite, x, y, flip x, flip y
void image_draw_part_of_width(uint8_t*, recomp_context*); // sprite, x, y, source x, width
void image_draw_in_tiles(uint8_t*, recomp_context*); // sprite, x, y, mode, width, height
}

// Recovered menu-art drawers: title band, separator bar, news ticker and the
// vertical button list. All run on the game thread inside menu renderer
// menu_run_frame. wdc::hud brackets mark the art that may reach wide output edges;
// text and overlays stay outside them.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;

constexpr gpr ticker_backing = address(0x800DF588);
constexpr gpr arrow_sprite = address(0x800DF5C0);
constexpr gpr selected_series = address(0x80099AF0); // s32
constexpr gpr current_page = address(0x80099828);    // s32

struct Buttons {
    static constexpr int labels = 0x1560;    // text objects, stride 56
    static constexpr int highlighted = 0x1790; // u8[]
    static constexpr int flash_age = 0x179C;
    static constexpr int selected = 0x17A0;
    static constexpr int count = 0x17A8;
    static constexpr int flashing = 0x17AE;  // u8
    static constexpr int width = 0x17B0;
    static constexpr int indents = 0x17B4;   // s32[]
};
constexpr int button_top = 0x41, button_pitch = 11;

// Page-specific x position of the car-selection arrow, or zero for none.
int selection_arrow_x(int32_t page) {
    switch (page) {
    case 7: return 0x98;
    case 8: return 0xA2;
    case 28: case 31: case 37: return 0x68;
    default: return 0;
    }
}
}

// separator_bar_draw(bar): +4 is the s32 y position, +0x10 the sprite.
extern "C" void separator_bar_draw(uint8_t* rdram, recomp_context* ctx) {
    const gpr bar = ctx->r4;
    wdc_require_guest_range(bar, 0x10, 4);
    const Frame frame(rdram, ctx, 0x20);
    const int32_t y = MEM_W(0x4, bar);
    wdc::hud::menu_fill_begin(rdram);
    frame.call(image_draw, ADD32(bar, 0x10), 8, y, 0, 0);
    wdc::hud::menu_fill_end(rdram);
}

// title_band_draw(band): +0 is the band sprite, +0x20 the title text, +0x58
// the s32 y position, +0x60 the s32 selection, +0x74 a busy flag and +0x78
// the series this band shows.
extern "C" void title_band_draw(uint8_t* rdram, recomp_context* ctx) {
    const gpr band = ctx->r4;
    wdc_require_guest_range(band, 0x7C, 4);
    const Frame frame(rdram, ctx, 0x20);
    const int32_t y = MEM_W(0x58, band);
    wdc::hud::menu_fill_begin(rdram);
    frame.call(image_draw_in_tiles, band, 8, y, 10, 0x98, 0xC);
    wdc::hud::menu_fill_end(rdram);

    const auto showing = [&] {
        return MEM_W(0x74, band) == 0 && MEM_W(0, selected_series) == MEM_W(0x78, band);
    };
    const auto arrow = [&](int32_t x) { frame.call(image_draw, arrow_sprite, x, 17, 0, 0); };

    if (frame.call(career_gt1_events_offered, address(wdc::career::usual_career)) && showing()) {
        const int32_t page = MEM_W(0, current_page);
        if (page == 17 || page == 19 || page == 21) {
            const int32_t x = MEM_W(0, selected_series) == 1 ? 0x63 : 0x58;
            arrow(x);
            frame.call(text_draw, ADD32(band, 0x20), x + 16, 17);
        }
    }
    if (frame.call(career_gt1_teams_offered, address(wdc::career::usual_career)) && showing()) {
        const int32_t x = selection_arrow_x(MEM_W(0, current_page));
        const int32_t selection = MEM_W(0x60, band);
        if (x != 0 && selection != 0 && selection != 1) arrow(x);
    }
}

// ticker_draw_news(ticker): +0x14 is the s32 y position and +0x20 selects
// the fixed backing. ticker_draw scrolls the text over it.
extern "C" void ticker_draw_news(uint8_t* rdram, recomp_context* ctx) {
    const gpr ticker = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    wdc::hud::menu_ticker_begin(rdram, ticker);
    if (MEM_W(0x20, ticker) != 0)
        frame.call(image_draw, ticker_backing, 8, MEM_W(0x14, ticker) + 0x12, 0, 0);
    wdc::hud::menu_ticker_scroll(rdram);
    frame.call(ticker_draw, ticker);
    wdc::hud::menu_ticker_end(rdram);
}

// menu_draw_button_list(list): draws every bar and its end cap, the selected bar
// last, then the optional selection flash and all labels.
extern "C" void menu_draw_button_list(uint8_t* rdram, recomp_context* ctx) {
    const gpr list = ctx->r4;
    wdc_require_guest_range(list, 0x17B8, 4);
    const Frame frame(rdram, ctx, 0x40);
    const auto field = [&](int offset) -> int32_t { return MEM_W(offset, list); };
    const auto indent = [&](int32_t row) -> int32_t { return MEM_W(Buttons::indents, ADD32(list, row * 4)); };
    const auto label = [&](int32_t row) { return ADD32(list, Buttons::labels + row * 56); };
    const auto row_y = [](int32_t row) { return row * button_pitch + button_top; };

    wdc::hud::menu_buttons_begin(rdram);
    if (field(Buttons::count) <= 0) {
        MEM_B(Buttons::flashing, list) = 0;
        wdc::hud::menu_buttons_end(rdram);
        return;
    }
    const auto bar = [&](int sprite, int32_t x, int32_t row) {
        frame.call(image_draw_part_of_width, ADD32(list, sprite), x, row_y(row), 0, field(Buttons::width));
    };
    const auto cap = [&](int sprite, int32_t x, int32_t row) {
        frame.call(image_draw, ADD32(list, sprite), field(Buttons::width) + x, row_y(row), 0, 0);
    };
    // The ROM's row counter is a u8.
    for (uint8_t row = 0; row < field(Buttons::count); ++row) {
        if (field(Buttons::selected) == row) continue;
        const int sprite = MEM_BU(Buttons::highlighted, ADD32(list, row)) ? 0x00 : 0x80;
        const int32_t x = indent(row) + 8;
        bar(sprite, x, row);
        cap(sprite + 0x20, x, row);
    }

    const int32_t selected_x = indent(field(Buttons::selected)) + 8;
    bar(0x40, selected_x, field(Buttons::selected));
    cap(0x60, selected_x, field(Buttons::selected));
    frame.call(text_set_color, label(field(Buttons::selected)), 0x03, 0x16, 0x2E);

    if (MEM_BU(Buttons::flashing, list)) {
        const int32_t age = field(Buttons::flash_age) + 1;
        MEM_W(Buttons::flash_age, list) = age;
        if (age & 1) {
            const int32_t width = field(Buttons::width);
            frame.call(image_draw_part_of_width, ADD32(list, 0xC0), selected_x,
                       row_y(field(Buttons::selected)) - 1, 0xA8 - width, width + 8);
        }
        if (field(Buttons::flash_age) >= 5) {
            MEM_B(Buttons::flashing, list) = 0;
            MEM_W(Buttons::flash_age, list) = 0;
        }
    }
    wdc::hud::menu_buttons_end(rdram);

    for (uint8_t row = 0; row < field(Buttons::count); ++row)
        frame.call(text_draw, label(row), indent(row) + 0x17, row_y(row) + 1);
}
