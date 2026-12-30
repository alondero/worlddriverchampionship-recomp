#include "game_menu.h"
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_memory.h"

extern "C" {
void cartridge_read(uint8_t*, recomp_context*); // out, ROM start, ROM end, async: read
void cartridge_unpacked_size(uint8_t*, recomp_context*); // ROM start: unpacked bytes
void cartridge_unpack_file(uint8_t*, recomp_context*); // out, ROM start, async: read and unpack
void heap_allocate(uint8_t*, recomp_context*); // bytes: allocate
void title_band_load_picture(uint8_t*, recomp_context*); // title band, picture: load the picture
void title_band_step_change(uint8_t*, recomp_context*); // title band: one step of its change
void image_set_size_and_format(uint8_t*, recomp_context*); // sprite, width, height, format
void image_set_color(uint8_t*, recomp_context*); // sprite, red, green, blue
void image_set_palette(uint8_t*, recomp_context*); // sprite, palette
void image_set_texels(uint8_t*, recomp_context*); // sprite, image
void image_allow_palette_fade(uint8_t*, recomp_context*); // sprite, fading: its red is added gray and its blue scales the picture
}

// The menus' title bands and separator bars; src/game_menu_art.cpp draws them.
// A title band is a picture 304 by 60 with its sprite first. To change it, the
// band flashes white and goes dark; then the new picture is loaded and fades
// in. Game thread.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;
using wdc::menu::SeparatorBar, wdc::menu::TitleBand;

constexpr int first_level = 10, whitest = 200, flash_speed = 24, fade_speed = 12, brightest = 240;

constexpr int32_t bar_rom = 0xA0E1E0, gt2_palette_rom = 0xA0E200, gt1_palette_rom = 0xA0E220;
constexpr int palette_bytes = 0x20, ci4 = 3;

void color_bar(uint8_t* rdram, const Frame& frame, gpr bar) {
    const gpr palette = globals::career_series(rdram) == 1 ? globals::menu_gt2_palette : globals::menu_gt1_palette;
    frame.call(image_set_palette, ADD32(bar, SeparatorBar::sprite), int32_t(AT_W(palette)));
}
}

// title_band_choose_picture(title band, picture): the picture its next change shows.
extern "C" void title_band_choose_picture(uint8_t* rdram, recomp_context* ctx) {
    const gpr band = ctx->r4;
    wdc_require_guest_range(band, TitleBand::bytes, 4);
    MEM_W(TitleBand::next_picture, band) = ctx->r5;
}

// title_band_start_change(title band, at once): starts its change. At once loads the
// new picture and only fades it in.
extern "C" void title_band_start_change(uint8_t* rdram, recomp_context* ctx) {
    const gpr band = ctx->r4;
    const bool at_once = uint8_t(ctx->r5) != 0;
    wdc_require_guest_range(band, TitleBand::bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(TitleBand::gray, band) = first_level;
    MEM_W(TitleBand::scale, band) = at_once ? first_level : whitest;
    MEM_W(TitleBand::step, band) = at_once ? TitleBand::FadeIn : TitleBand::Flash;
    frame.call(image_allow_palette_fade, band, 1);
    frame.call(image_allow_palette_fade, globals::arrow_sprite, 1);
    if (at_once) frame.call(title_band_load_picture, band, int32_t(MEM_W(TitleBand::next_picture, band)));
}

// title_band_update(title band): updates it while it changes.
extern "C" void title_band_update(uint8_t* rdram, recomp_context* ctx) {
    const gpr band = ctx->r4;
    wdc_require_guest_range(band, TitleBand::bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(TitleBand::step, band) != TitleBand::Done) frame.call(title_band_step_change, band);
}

// title_band_step_change(title band): one step of its change. The upper band
// shades the arrow to the other series too, and notes the series it shows.
extern "C" void title_band_step_change(uint8_t* rdram, recomp_context* ctx) {
    const gpr band = ctx->r4;
    wdc_require_guest_range(band, TitleBand::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const auto level = [&](int field) -> int32_t { return MEM_W(field, band); };
    const auto change = [&](int field, int32_t by) { MEM_W(field, band) = level(field) + by; };
    const auto shade = [&] {
        const auto set = [&](gpr sprite) {
            const uint8_t gray = uint8_t(level(TitleBand::gray));
            frame.call(image_set_color, sprite, gray, gray, uint8_t(level(TitleBand::scale)));
        };
        set(band);
        if (MEM_W(TitleBand::lower, band) == 0) set(globals::arrow_sprite);
    };
    switch (level(TitleBand::step)) {
    case TitleBand::Flash:
        change(TitleBand::gray, flash_speed);
        if (level(TitleBand::gray) > whitest) MEM_W(TitleBand::gray, band) = whitest;
        shade();
        if (level(TitleBand::gray) >= whitest) MEM_W(TitleBand::step, band) = TitleBand::Darken;
        break;
    case TitleBand::Darken:
        change(TitleBand::gray, -fade_speed);
        change(TitleBand::scale, -fade_speed);
        if (level(TitleBand::gray) < 0) MEM_W(TitleBand::gray, band) = 0;
        if (level(TitleBand::scale) < 0) MEM_W(TitleBand::scale, band) = 0;
        shade();
        if (level(TitleBand::gray) <= 0) {
            MEM_W(TitleBand::step, band) = TitleBand::FadeIn;
            frame.call(title_band_load_picture, band, int32_t(MEM_W(TitleBand::next_picture, band)));
        }
        break;
    case TitleBand::FadeIn:
        if (MEM_W(TitleBand::lower, band) == 0) MEM_W(TitleBand::shown_series, band) = globals::career_series(rdram);
        change(TitleBand::scale, fade_speed);
        if (level(TitleBand::scale) > brightest) MEM_W(TitleBand::scale, band) = brightest;
        shade();
        if (level(TitleBand::scale) >= brightest) {
            MEM_W(TitleBand::step, band) = TitleBand::Done;
            frame.call(image_allow_palette_fade, band, 0);
            frame.call(image_allow_palette_fade, globals::arrow_sprite, 0);
        }
        break;
    }
}

// separator_bar_load_art(): loads the image of the separator bars and the 16
// colours of each series.
extern "C" void separator_bar_load_art(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    globals::menu_bar_image(rdram) = frame.call(heap_allocate, int32_t(frame.call(cartridge_unpacked_size, bar_rom)));
    globals::menu_gt2_palette(rdram) = frame.call(heap_allocate, palette_bytes);
    globals::menu_gt1_palette(rdram) = frame.call(heap_allocate, palette_bytes);
    frame.call(cartridge_unpack_file, int32_t(globals::menu_bar_image(rdram)), bar_rom, 0);
    frame.call(cartridge_read, int32_t(globals::menu_gt2_palette(rdram)), gt2_palette_rom, gt2_palette_rom + palette_bytes, 0);
    frame.call(cartridge_read, int32_t(globals::menu_gt1_palette(rdram)), gt1_palette_rom, gt1_palette_rom + palette_bytes, 0);
}

// separator_bar_recolor(bar): takes the colours of the selected series.
extern "C" void separator_bar_recolor(uint8_t* rdram, recomp_context* ctx) {
    const gpr bar = ctx->r4;
    wdc_require_guest_range(bar, SeparatorBar::bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    if (globals::career_series(rdram) == MEM_W(SeparatorBar::series, bar)) return;
    color_bar(rdram, frame, bar);
    MEM_W(SeparatorBar::series, bar) = globals::career_series(rdram);
}

// separator_bar_setup(bar, y): sets up a separator bar, 304 by 5 pixels.
extern "C" void separator_bar_setup(uint8_t* rdram, recomp_context* ctx) {
    const gpr bar = ctx->r4, y = ctx->r5;
    wdc_require_guest_range(bar, SeparatorBar::bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(SeparatorBar::y, bar) = y;
    MEM_B(SeparatorBar::unknown_8, bar) = 0;
    MEM_B(SeparatorBar::unknown_9, bar) = 0;
    frame.call(image_set_texels, ADD32(bar, SeparatorBar::sprite), int32_t(globals::menu_bar_image(rdram)));
    frame.call(image_set_size_and_format, ADD32(bar, SeparatorBar::sprite), 0x130, 5, ci4);
    color_bar(rdram, frame, bar);
    MEM_W(SeparatorBar::series, bar) = globals::career_series(rdram);
}
