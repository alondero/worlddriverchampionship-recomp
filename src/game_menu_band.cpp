#include "guest_call.h"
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

struct Band {
    static constexpr int step = 0x60;       // s32 Step
    static constexpr int gray = 0x64, scale = 0x68; // s32, 0 to 255: added to the picture, its brightness
    static constexpr int next_picture = 0x70; // s32 index into the table at 80094FA0
    static constexpr int lower = 0x74;      // s32: the band at the bottom, which has no arrow
    static constexpr int shown_series = 0x78;
    static constexpr int bytes = 0x7C;
};
enum Step : int32_t { Flash, Darken, FadeIn, Done };
constexpr int first_level = 10, whitest = 200, flash_speed = 24, fade_speed = 12, brightest = 240;

struct Bar {
    static constexpr int series = 0, y = 4, sprite = 0x10;
    static constexpr int unknown_8 = 8;  // u8[2], cleared; purpose unknown
    static constexpr int bytes = 0x30;
};
constexpr gpr arrow_sprite = address(0x800DF5C0);
constexpr gpr selected_series = address(0x80099AF0);  // s32: 1 is GT2
constexpr gpr bar_image = address(0x800DF5E4), gt2_palette = address(0x800DF5E8), gt1_palette = address(0x800DF5EC);
constexpr int32_t bar_rom = 0xA0E1E0, gt2_palette_rom = 0xA0E200, gt1_palette_rom = 0xA0E220;
constexpr int palette_bytes = 0x20, ci4 = 3;

void color_bar(uint8_t* rdram, const Frame& frame, gpr bar) {
    const gpr palette = MEM_W(0, selected_series) == 1 ? gt2_palette : gt1_palette;
    frame.call(image_set_palette, ADD32(bar, Bar::sprite), int32_t(MEM_W(0, palette)));
}
}

// title_band_choose_picture(title band, picture): the picture its next change shows.
extern "C" void title_band_choose_picture(uint8_t* rdram, recomp_context* ctx) {
    const gpr band = ctx->r4;
    wdc_require_guest_range(band, Band::bytes, 4);
    MEM_W(Band::next_picture, band) = ctx->r5;
}

// title_band_start_change(title band, at once): starts its change. At once loads the
// new picture and only fades it in.
extern "C" void title_band_start_change(uint8_t* rdram, recomp_context* ctx) {
    const gpr band = ctx->r4;
    const bool at_once = uint8_t(ctx->r5) != 0;
    wdc_require_guest_range(band, Band::bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(Band::gray, band) = first_level;
    MEM_W(Band::scale, band) = at_once ? first_level : whitest;
    MEM_W(Band::step, band) = at_once ? FadeIn : Flash;
    frame.call(image_allow_palette_fade, band, 1);
    frame.call(image_allow_palette_fade, arrow_sprite, 1);
    if (at_once) frame.call(title_band_load_picture, band, int32_t(MEM_W(Band::next_picture, band)));
}

// title_band_update(title band): updates it while it changes.
extern "C" void title_band_update(uint8_t* rdram, recomp_context* ctx) {
    const gpr band = ctx->r4;
    wdc_require_guest_range(band, Band::bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(Band::step, band) != Done) frame.call(title_band_step_change, band);
}

// title_band_step_change(title band): one step of its change. The upper band
// shades the arrow to the other series too, and notes the series it shows.
extern "C" void title_band_step_change(uint8_t* rdram, recomp_context* ctx) {
    const gpr band = ctx->r4;
    wdc_require_guest_range(band, Band::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const auto level = [&](int field) -> int32_t { return MEM_W(field, band); };
    const auto change = [&](int field, int32_t by) { MEM_W(field, band) = level(field) + by; };
    const auto shade = [&] {
        const auto set = [&](gpr sprite) {
            const uint8_t gray = uint8_t(level(Band::gray));
            frame.call(image_set_color, sprite, gray, gray, uint8_t(level(Band::scale)));
        };
        set(band);
        if (MEM_W(Band::lower, band) == 0) set(arrow_sprite);
    };
    switch (level(Band::step)) {
    case Flash:
        change(Band::gray, flash_speed);
        if (level(Band::gray) > whitest) MEM_W(Band::gray, band) = whitest;
        shade();
        if (level(Band::gray) >= whitest) MEM_W(Band::step, band) = Darken;
        break;
    case Darken:
        change(Band::gray, -fade_speed);
        change(Band::scale, -fade_speed);
        if (level(Band::gray) < 0) MEM_W(Band::gray, band) = 0;
        if (level(Band::scale) < 0) MEM_W(Band::scale, band) = 0;
        shade();
        if (level(Band::gray) <= 0) {
            MEM_W(Band::step, band) = FadeIn;
            frame.call(title_band_load_picture, band, int32_t(MEM_W(Band::next_picture, band)));
        }
        break;
    case FadeIn:
        if (MEM_W(Band::lower, band) == 0) MEM_W(Band::shown_series, band) = MEM_W(0, selected_series);
        change(Band::scale, fade_speed);
        if (level(Band::scale) > brightest) MEM_W(Band::scale, band) = brightest;
        shade();
        if (level(Band::scale) >= brightest) {
            MEM_W(Band::step, band) = Done;
            frame.call(image_allow_palette_fade, band, 0);
            frame.call(image_allow_palette_fade, arrow_sprite, 0);
        }
        break;
    }
}

// separator_bar_load_art(): loads the image of the separator bars and the 16
// colours of each series.
extern "C" void separator_bar_load_art(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0, bar_image) = frame.call(heap_allocate, int32_t(frame.call(cartridge_unpacked_size, bar_rom)));
    MEM_W(0, gt2_palette) = frame.call(heap_allocate, palette_bytes);
    MEM_W(0, gt1_palette) = frame.call(heap_allocate, palette_bytes);
    frame.call(cartridge_unpack_file, int32_t(MEM_W(0, bar_image)), bar_rom, 0);
    frame.call(cartridge_read, int32_t(MEM_W(0, gt2_palette)), gt2_palette_rom, gt2_palette_rom + palette_bytes, 0);
    frame.call(cartridge_read, int32_t(MEM_W(0, gt1_palette)), gt1_palette_rom, gt1_palette_rom + palette_bytes, 0);
}

// separator_bar_recolor(bar): takes the colours of the selected series.
extern "C" void separator_bar_recolor(uint8_t* rdram, recomp_context* ctx) {
    const gpr bar = ctx->r4;
    wdc_require_guest_range(bar, Bar::bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0, selected_series) == MEM_W(Bar::series, bar)) return;
    color_bar(rdram, frame, bar);
    MEM_W(Bar::series, bar) = MEM_W(0, selected_series);
}

// separator_bar_setup(bar, y): sets up a separator bar, 304 by 5 pixels.
extern "C" void separator_bar_setup(uint8_t* rdram, recomp_context* ctx) {
    const gpr bar = ctx->r4, y = ctx->r5;
    wdc_require_guest_range(bar, Bar::bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(Bar::y, bar) = y;
    MEM_B(Bar::unknown_8, bar) = 0;
    MEM_B(Bar::unknown_8 + 1, bar) = 0;
    frame.call(image_set_texels, ADD32(bar, Bar::sprite), int32_t(MEM_W(0, bar_image)));
    frame.call(image_set_size_and_format, ADD32(bar, Bar::sprite), 0x130, 5, ci4);
    color_bar(rdram, frame, bar);
    MEM_W(Bar::series, bar) = MEM_W(0, selected_series);
}
