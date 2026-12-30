#include "game_career.h"
#include "game_hud.h"
#include "game_menu.h"
#include "guest_call.h"
#include "guest_globals.h"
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
using wdc::menu::Menu, wdc::menu::SeparatorBar, wdc::menu::Ticker, wdc::menu::TitleBand;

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

// separator_bar_draw(bar): draws a SeparatorBar.
extern "C" void separator_bar_draw(uint8_t* rdram, recomp_context* ctx) {
    const gpr bar = ctx->r4;
    wdc_require_guest_range(bar, SeparatorBar::sprite, 4);
    const Frame frame(rdram, ctx, 0x20);
    const int32_t y = MEM_W(SeparatorBar::y, bar);
    wdc::hud::menu_fill_begin(rdram);
    frame.call(image_draw, ADD32(bar, SeparatorBar::sprite), 8, y, 0, 0);
    wdc::hud::menu_fill_end(rdram);
}

// title_band_draw(band): draws a TitleBand. The upper one also gets the arrow
// to the other series on the pages that have two, once it shows this series.
extern "C" void title_band_draw(uint8_t* rdram, recomp_context* ctx) {
    const gpr band = ctx->r4;
    wdc_require_guest_range(band, TitleBand::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const int32_t y = MEM_W(TitleBand::y, band);
    wdc::hud::menu_fill_begin(rdram);
    frame.call(image_draw_in_tiles, band, 8, y, 10, 0x98, 0xC);
    wdc::hud::menu_fill_end(rdram);

    const auto showing = [&] {
        return MEM_W(TitleBand::lower, band) == 0 && globals::career_series(rdram) == MEM_W(TitleBand::shown_series, band);
    };
    const auto arrow = [&](int32_t x) { frame.call(image_draw, globals::arrow_sprite, x, 17, 0, 0); };

    if (frame.call(career_gt1_events_offered, globals::career) && showing()) {
        const int32_t page = globals::menu_page(rdram);
        if (page == 17 || page == 19 || page == 21) {
            const int32_t x = globals::career_series(rdram) == 1 ? 0x63 : 0x58;
            arrow(x);
            frame.call(text_draw, ADD32(band, TitleBand::text), x + 16, 17);
        }
    }
    if (frame.call(career_gt1_teams_offered, globals::career) && showing()) {
        const int32_t x = selection_arrow_x(globals::menu_page(rdram));
        const int32_t step = MEM_W(TitleBand::step, band);
        if (x != 0 && step != TitleBand::Flash && step != TitleBand::Darken) arrow(x);
    }
}

// ticker_draw_news(ticker): draws a Ticker, first the fixed backing if its style
// has one. ticker_draw scrolls the text over it.
extern "C" void ticker_draw_news(uint8_t* rdram, recomp_context* ctx) {
    const gpr ticker = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    wdc::hud::menu_ticker_begin(rdram, ticker);
    if (MEM_W(Ticker::style, ticker) != 0)
        frame.call(image_draw, globals::ticker_backing, 8, MEM_W(Ticker::y, ticker) + 0x12, 0, 0);
    wdc::hud::menu_ticker_scroll(rdram);
    frame.call(ticker_draw, ticker);
    wdc::hud::menu_ticker_end(rdram);
}

// menu_draw_button_list(menu): draws every bar and its end cap, the selected bar
// last, then the optional selection flash and all labels.
extern "C" void menu_draw_button_list(uint8_t* rdram, recomp_context* ctx) {
    const gpr list = ctx->r4;
    wdc_require_guest_range(list, Menu::indents + 4, 4);
    const Frame frame(rdram, ctx, 0x40);
    const auto field = [&](int offset) -> int32_t { return MEM_W(offset, list); };
    const auto indent = [&](int32_t row) -> int32_t { return MEM_W(Menu::indents, ADD32(list, row * 4)); };
    const auto label = [&](int32_t row) { return ADD32(list, Menu::labels + row * Menu::label_bytes); };
    const auto row_y = [](int32_t row) { return row * button_pitch + button_top; };

    wdc::hud::menu_buttons_begin(rdram);
    if (field(Menu::count) <= 0) {
        MEM_B(Menu::flashing, list) = 0;
        wdc::hud::menu_buttons_end(rdram);
        return;
    }
    const auto bar = [&](int sprite, int32_t x, int32_t row) {
        frame.call(image_draw_part_of_width, ADD32(list, sprite), x, row_y(row), 0, field(Menu::width));
    };
    const auto cap = [&](int sprite, int32_t x, int32_t row) {
        frame.call(image_draw, ADD32(list, sprite), field(Menu::width) + x, row_y(row), 0, 0);
    };
    constexpr int bar_to_end = Menu::plain_end - Menu::plain_bar;
    // The ROM's row counter is a u8.
    for (uint8_t row = 0; row < field(Menu::count); ++row) {
        if (field(Menu::selected) == row) continue;
        const int sprite = MEM_BU(Menu::enabled, ADD32(list, row)) ? Menu::plain_bar : Menu::disabled_bar;
        const int32_t x = indent(row) + 8;
        bar(sprite, x, row);
        cap(sprite + bar_to_end, x, row);
    }

    const int32_t selected_x = indent(field(Menu::selected)) + 8;
    bar(Menu::selected_bar, selected_x, field(Menu::selected));
    cap(Menu::selected_end, selected_x, field(Menu::selected));
    frame.call(text_set_color, label(field(Menu::selected)), 0x03, 0x16, 0x2E);

    if (MEM_BU(Menu::flashing, list)) {
        const int32_t age = field(Menu::flash_age) + 1;
        MEM_W(Menu::flash_age, list) = age;
        if (age & 1) {
            const int32_t width = field(Menu::width);
            frame.call(image_draw_part_of_width, ADD32(list, Menu::flash), selected_x,
                       row_y(field(Menu::selected)) - 1, 0xA8 - width, width + 8);
        }
        if (field(Menu::flash_age) >= 5) {
            MEM_B(Menu::flashing, list) = 0;
            MEM_W(Menu::flash_age, list) = 0;
        }
    }
    wdc::hud::menu_buttons_end(rdram);

    for (uint8_t row = 0; row < field(Menu::count); ++row)
        frame.call(text_draw, label(row), indent(row) + 0x17, row_y(row) + 1);
}
