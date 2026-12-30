#include "game_screen.h"
#include "game_text.h"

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

struct Band {
    static constexpr int sprite = 0, text = 0x20; // the name beside the arrow
    static constexpr int y = 0x58;             // s32
    static constexpr int unknown_5C = 0x5C;    // u8[2], cleared; purpose unknown
    static constexpr int gray = 0x64, scale = 0x68; // s32, 0 to 255: added to the picture, its brightness
    static constexpr int shown_picture = 0x6C; // s32, nothing reads it
    static constexpr int lower = 0x74;         // s32: the band at the bottom of the screen
    static constexpr int bytes = 0x7C;
};
constexpr int upper_y = 5, lower_y = 175;
constexpr int band_width = 304, band_height = 60, arrow_size = 8, ci8 = 4;

// Texels for the upper and the lower band, u32[2], room for any picture.
constexpr gpr band_texels = address(0x800DF5B8);
constexpr int32_t sample_picture = 0x9DA590;   // the packed picture whose size the ROM allocates

// Blue for GT2 and the pages of both series, red for GT1.
constexpr gpr blue_palette = address(0x800DF5B0), red_palette = address(0x800DF5B4); // u32
constexpr int32_t blue_rom = 0x9F9110, blue_end = 0x9F9310, red_rom = 0x9FA4A0, red_end = 0x9FA6A0;

constexpr gpr arrow = address(0x800DF5C0);     // image
constexpr int32_t blue_arrow = 0x9B52E0, red_arrow = 0x9B5330;

// The table of pictures: s32 packed file, u8 whether it is blue.
constexpr gpr pictures = address(0x80094FA0);
constexpr int picture_count = 56, picture_bytes = 8;
constexpr int gt1_title = 20, gt2_title = 21;  // with the arrow and the other series' name; main_title has neither
constexpr gpr gt1_name = address(0x8009DE88), gt2_name = address(0x8009DE8C); // "GT1", "GT2"
constexpr int name_slot = 14;

void load_arrow(uint8_t* rdram, const Frame& frame, int32_t rom, gpr palette) {
    frame.call(image_load, arrow, rom);
    frame.call(image_set_palette, arrow, int32_t(MEM_W(0, palette)));
}
}

// title_band_allocate_art(): allocates the pictures, both palettes and the arrow.
extern "C" void title_band_allocate_art(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const auto unpacked = [&](int32_t rom) { return frame.call(cartridge_unpacked_size, rom); };
    for (int band = 0; band < 2; ++band)
        MEM_W(band * 4, band_texels) = frame.call(heap_allocate, unpacked(sample_picture));
    MEM_W(0, blue_palette) = frame.call(heap_allocate, blue_end - blue_rom);
    MEM_W(0, red_palette) = frame.call(heap_allocate, red_end - red_rom);
    frame.call(image_allocate_texels, arrow, unpacked(blue_arrow));
}

// title_band_setup(title band, lower): sets one up and loads the palettes and
// the arrow. It has no picture of its own yet.
extern "C" void title_band_setup(uint8_t* rdram, recomp_context* ctx) {
    const gpr band = ctx->r4, lower = ctx->r5;
    wdc_require_guest_range(band, Band::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const auto read = [&](gpr palette, int32_t rom, int32_t end) {
        frame.call(cartridge_read, int32_t(MEM_W(0, palette)), rom, end, 0);
    };
    read(blue_palette, blue_rom, blue_end);
    read(red_palette, red_rom, red_end);
    frame.call(image_load, arrow, blue_arrow);
    frame.call(image_set_size_and_format, arrow, arrow_size, arrow_size, ci8);
    frame.call(image_set_palette, arrow, int32_t(MEM_W(0, blue_palette)));
    frame.call(image_set_texels, band, int32_t(MEM_W(0, band_texels)));
    frame.call(image_set_size_and_format, band, band_width, band_height, ci8);
    frame.call(image_set_palette, band, int32_t(MEM_W(0, blue_palette)));
    for (gpr image : {band, arrow}) {
        frame.call(image_set_color, band, 20, 4, 8);
        frame.call(image_allow_palette_fade, image, 1);
    }
    MEM_W(Band::gray, band) = 0;
    MEM_W(Band::scale, band) = 255;
    MEM_W(Band::lower, band) = lower;
}

// title_band_load_picture(title band, picture): loads the picture, 0 to 55, with its
// palette. The titles of a series also get the arrow in its colour and the
// name of the other series. The ROM's check, which only prints, misses 56.
extern "C" void title_band_load_picture(uint8_t* rdram, recomp_context* ctx) {
    const gpr band = ctx->r4;
    const int32_t picture = ctx->r5;
    wdc_require_guest_range(band, Band::bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    const auto lower = [&]() -> int32_t { return MEM_W(Band::lower, band); };
    const gpr texels = ADD32(band_texels, lower() * 4);
    wdc_require_guest_range(texels, 4, 4);
    frame.call(image_set_texels, band, int32_t(MEM_W(0, texels)));
    MEM_W(Band::y, band) = lower() != 0 ? lower_y : upper_y;
    MEM_B(Band::unknown_5C, band) = 0;
    MEM_B(Band::unknown_5C + 1, band) = 0;
    if (picture > picture_count) frame.call(sdk_rmonPrintf_empty, address(0x8009DE60)); // "Damn it Jim!!!!  Bad background index\n"
    wdc_require_guest_index(picture, picture_count);
    const gpr entry = ADD32(pictures, picture * picture_bytes);
    frame.call(image_load, band, int32_t(MEM_W(0, entry)));
    frame.call(image_set_palette, band, int32_t(MEM_W(0, MEM_BU(4, entry) != 0 ? blue_palette : red_palette)));

    const gpr text = ADD32(band, Band::text);
    if (picture == gt2_title) {
        load_arrow(rdram, frame, blue_arrow, blue_palette);
        frame.call(text_set_small, text, name_slot, gt1_name, 0);
        color(frame, text, light);
    } else if (picture == gt1_title) {
        load_arrow(rdram, frame, red_arrow, red_palette);
        frame.call(text_set_small, text, name_slot, gt2_name, 0);
        color(frame, text, {0xE6, 0x8A, 0x8A});
    } else if (picture == main_title) {
        load_arrow(rdram, frame, blue_arrow, blue_palette);
    }
    MEM_W(Band::shown_picture, band) = picture;
}
