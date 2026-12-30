#include "game_screen.h"
#include "game_text.h"
#include "guest_globals.h"
#include "guest_texts.h"

extern "C" {
void cartridge_read(uint8_t*, recomp_context*); // out, ROM start, ROM end, async: read
void cartridge_unpacked_size(uint8_t*, recomp_context*); // packed file: unpacked bytes
void heap_allocate(uint8_t*, recomp_context*); // bytes: allocate
void text_set_small(uint8_t*, recomp_context*); // text, slot, string, cell width: set in the Small font
void image_set_size_and_format(uint8_t*, recomp_context*); // image, width, height, format
void image_allocate_texels(uint8_t*, recomp_context*); // image, bytes: allocate its texels
void image_load(uint8_t*, recomp_context*); // image, ROM address: load
void image_set_color(uint8_t*, recomp_context*); // image, red, green, blue
void image_set_palette(uint8_t*, recomp_context*); // image, palette
void image_set_texels(uint8_t*, recomp_context*); // image, texels
void image_allow_palette_fade(uint8_t*, recomp_context*); // image, fading: its red is added gray and its blue scales the picture
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
}

// The pictures of the menus' two title bands, and the arrow in the upper one
// that points to the other series. src/game_menu_band.cpp fades a band from one
// picture to the next, and src/game_menu_art.cpp draws it. Game thread.
namespace {
using namespace wdc::screen;

constexpr int upper_y = 5, lower_y = 175;
constexpr int band_width = 304, band_height = 60, arrow_size = 8, ci8 = 4;

constexpr int32_t sample_picture = 0x9DA590;   // the packed picture whose size the ROM allocates

// Blue for GT2 and the pages of both series, red for GT1.
constexpr int32_t blue_rom = 0x9F9110, blue_end = 0x9F9310, red_rom = 0x9FA4A0, red_end = 0x9FA6A0;

constexpr int32_t blue_arrow = 0x9B52E0, red_arrow = 0x9B5330;

constexpr int picture_count = 56;
struct Picture { // in the table menu_pictures
    static constexpr int file = 0x0;       // s32, packed, in the ROM
    static constexpr int blue = 0x4;       // u8
    static constexpr int bytes = 8;
};
constexpr int gt1_title = 20, gt2_title = 21;  // with the arrow and the other series' name; main_title has neither
constexpr int name_slot = 14;

void load_arrow(uint8_t* rdram, const Frame& frame, int32_t rom, gpr palette) {
    frame.call(image_load, globals::arrow_sprite, rom);
    frame.call(image_set_palette, globals::arrow_sprite, int32_t(AT_W(palette)));
}
}

// title_band_allocate_art(): allocates the pictures, both palettes and the arrow.
extern "C" void title_band_allocate_art(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const auto unpacked = [&](int32_t rom) { return frame.call(cartridge_unpacked_size, rom); };
    for (int band = 0; band < 2; ++band)
        MEM_W(band * 4, globals::band_texels) = frame.call(heap_allocate, unpacked(sample_picture));
    globals::band_blue_palette(rdram) = frame.call(heap_allocate, blue_end - blue_rom);
    globals::band_red_palette(rdram) = frame.call(heap_allocate, red_end - red_rom);
    frame.call(image_allocate_texels, globals::arrow_sprite, unpacked(blue_arrow));
}

// title_band_setup(title band, lower): sets one up and loads the palettes and
// the arrow. It has no picture of its own yet.
extern "C" void title_band_setup(uint8_t* rdram, recomp_context* ctx) {
    const gpr band = ctx->r4, lower = ctx->r5;
    wdc_require_guest_range(band, TitleBand::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const auto read = [&](gpr palette, int32_t rom, int32_t end) {
        frame.call(cartridge_read, int32_t(AT_W(palette)), rom, end, 0);
    };
    read(globals::band_blue_palette, blue_rom, blue_end);
    read(globals::band_red_palette, red_rom, red_end);
    frame.call(image_load, globals::arrow_sprite, blue_arrow);
    frame.call(image_set_size_and_format, globals::arrow_sprite, arrow_size, arrow_size, ci8);
    frame.call(image_set_palette, globals::arrow_sprite, int32_t(globals::band_blue_palette(rdram)));
    frame.call(image_set_texels, band, int32_t(AT_W(globals::band_texels)));
    frame.call(image_set_size_and_format, band, band_width, band_height, ci8);
    frame.call(image_set_palette, band, int32_t(globals::band_blue_palette(rdram)));
    for (gpr image : {band, gpr(globals::arrow_sprite)}) {
        frame.call(image_set_color, band, 20, 4, 8);
        frame.call(image_allow_palette_fade, image, 1);
    }
    MEM_W(TitleBand::gray, band) = 0;
    MEM_W(TitleBand::scale, band) = 255;
    MEM_W(TitleBand::lower, band) = lower;
}

// title_band_load_picture(title band, picture): loads the picture, 0 to 55, with its
// palette. The titles of a series also get the arrow in its colour and the
// name of the other series. The ROM's check, which only prints, misses 56.
extern "C" void title_band_load_picture(uint8_t* rdram, recomp_context* ctx) {
    const gpr band = ctx->r4;
    const int32_t picture = ctx->r5;
    wdc_require_guest_range(band, TitleBand::bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    const auto lower = [&]() -> int32_t { return MEM_W(TitleBand::lower, band); };
    const gpr texels = ADD32(globals::band_texels, lower() * 4);
    wdc_require_guest_range(texels, 4, 4);
    frame.call(image_set_texels, band, int32_t(AT_W(texels)));
    MEM_W(TitleBand::y, band) = lower() != 0 ? lower_y : upper_y;
    MEM_B(TitleBand::unknown_5C, band) = 0;
    MEM_B(TitleBand::unknown_5D, band) = 0;
    if (picture > picture_count) frame.call(sdk_rmonPrintf_empty, rom_text::damn_it_jim_bad_background_index); // "Damn it Jim!!!!  Bad background index\n"
    wdc_require_guest_index(picture, picture_count);
    const gpr entry = ADD32(globals::menu_pictures, picture * Picture::bytes);
    frame.call(image_load, band, int32_t(MEM_W(Picture::file, entry)));
    frame.call(image_set_palette, band, int32_t(AT_W(MEM_BU(Picture::blue, entry) != 0 ? globals::band_blue_palette : globals::band_red_palette)));

    const gpr text = ADD32(band, TitleBand::text);
    if (picture == gt2_title) {
        load_arrow(rdram, frame, blue_arrow, globals::band_blue_palette);
        frame.call(text_set_small, text, name_slot, rom_text::gt1, 0);
        color(frame, text, light);
    } else if (picture == gt1_title) {
        load_arrow(rdram, frame, red_arrow, globals::band_red_palette);
        frame.call(text_set_small, text, name_slot, rom_text::gt2, 0);
        color(frame, text, {0xE6, 0x8A, 0x8A});
    } else if (picture == main_title) {
        load_arrow(rdram, frame, blue_arrow, globals::band_blue_palette);
    }
    MEM_W(TitleBand::shown_picture, band) = picture;
}
