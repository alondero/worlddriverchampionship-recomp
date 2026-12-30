#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_texts.h"
#include "guest_memory.h"
#include "race_timebase.h"
#include <algorithm>
#include <concepts>

extern "C" {
void cartridge_unpacked_size(uint8_t*, recomp_context*); // ROM start: unpacked bytes
void cartridge_unpack_file(uint8_t*, recomp_context*); // out, ROM start, async: read and unpack
void draw_memory_display_list(uint8_t*, recomp_context*); // command count: arena display list
void heap_allocate(uint8_t*, recomp_context*); // bytes: allocate
void image_load_part_to_tmem(uint8_t*, recomp_context*); // image, width, rows, left, first row: list that loads that part
void image_setup_rgba16(uint8_t*, recomp_context*); // image, width, rows, S mask bits: list that sets up RGBA16
void image_setup_ci4(uint8_t*, recomp_context*); // image, width, rows, S mask bits: list that sets up CI4
void image_setup_ci8(uint8_t*, recomp_context*); // image, width, rows, S mask bits: list that sets up CI8
void image_setup_i4(uint8_t*, recomp_context*); // image, width, rows, S mask bits: list that sets up I4
void image_setup_ia4(uint8_t*, recomp_context*); // image, width, rows, S mask bits: list that sets up IA4
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
}

// 2D images, the ROM's IFaceTexture: menu art, texts and stamps. Each draw
// links short display lists from the frame's arena into its command list: one
// sets the RDP up for the format, one loads the texels, and one draws them as
// texture rectangles. Texels are stored from the bottom row up. Game thread.
namespace {
using layout::Command;
using wdc::guest::argument;
using wdc::guest::address;
using wdc::guest::Frame;

// An image, 0x20 bytes. `texels` and `palette` are RAM addresses.
constexpr int texels = 0x0, width = 0x4, height = 0x8, capacity = 0xC, format = 0x10,
    red = 0x14, green = 0x15, blue = 0x16, // u8, for I4 and IA4
    fading = 0x17,                         // u8, for CI4 and CI8, see `set_up_palette`
    palette = 0x18,                        // RGBA16
    single_lines = 0x1C;                   // u8: in H-RES a row of texels is one line, not two
constexpr int image_bytes = 0x1D;          // the last three of the 0x20 are unused
constexpr int out_red = 0, out_green = 1, out_blue = 2; // u8, of a color given to a caller
enum Format { rgba16, i4, ia4, ci4, ci8 };

constexpr int unchecked_bytes = 0x4740; // an image of this size is loaded into less without a warning

// Display list commands. E1 and F1 carry the two texture words of a rectangle.
constexpr uint32_t call_list = 0x0E000000, end_list = 0xDF000000, triangle_kind = 0xDE000000,
    half_1 = 0xE1000000, half_2 = 0xF1000000, texture_rectangle = 0xE4000000, texture_rectangle_flip = 0xE5000000,
    load_sync = 0xE6000000, pipe_sync = 0xE7000000, tile_sync = 0xE8000000, load_palette = 0xF0000000,
    set_tile_size = 0xF2000000, load_tile = 0xF4000000, set_tile = 0xF5000000, primitive_color = 0xFA000000,
    environment_color = 0xFB000000, set_combine = 0xFC000000, set_texture_image = 0xFD000000;
constexpr uint32_t cycle_type = 0xE3000A01, texture_perspective = 0xE3000C00, texture_lod = 0xE3000F00,
    palette_type = 0xE3001001, texture_filter = 0xE3001201, alpha_compare = 0xE2001E01, render_mode = 0xE200001C;
// Format and texel size, for set_tile and set_texture_image.
constexpr uint32_t as_rgba16 = 0x100000, as_ci4 = 0x400000, as_ci8 = 0x480000, as_ia4 = 0x600000, as_i4 = 0x800000;
constexpr uint32_t palette_rgba16 = 0x8000;
// Render modes: blended with coverage (G_RM_XLU_SURF, G_RM_CLD_SURF), or replacing the picture.
constexpr uint32_t translucent = 0x00504240, cloud = 0x00504340, replace = 0x0F0A4000;
// BOSS's own command: the RDP opcode of the triangles that follow, here shaded and textured.
constexpr uint32_t shaded_textured = 0x0E00;
constexpr uint32_t load_tile_7 = 0x07000000;

struct List {
    uint8_t* rdram;
    gpr at;
    void operator()(uint32_t first, uint32_t second = 0) {
        MEM_W(Command::first, at) = first;
        MEM_W(Command::second, at) = second;
        at = ADD32(at, Command::bytes);
    }
    // For a second word that the ROM works out after it wrote the first.
    template <std::invocable Second>
    void operator()(uint32_t first, Second second) {
        MEM_W(Command::first, at) = first;
        MEM_W(Command::second, at) = uint32_t(second());
        at = ADD32(at, Command::bytes);
    }
};

gpr checked(gpr image) {
    wdc_require_guest_range(image, image_bytes, 4);
    return image;
}

// Two 12-bit coordinates in quarter pixels or quarter texels.
constexpr uint32_t pair(uint32_t x, uint32_t y) { return (x & 0xFFF) << 12 | (y & 0xFFF); }
constexpr uint32_t corner(int32_t x, int32_t y) { return pair(uint32_t(x) * 4, uint32_t(y) * 4); }

void run(uint8_t* rdram, gpr list) {
    const gpr command = globals::frame_commands(rdram);
    globals::frame_commands(rdram) = int32_t(ADD32(command, Command::bytes));
    MEM_W(Command::first, command) = call_list;
    MEM_W(Command::second, command) = uint32_t(list) & 0xFFFFFF;
}
// Takes the next command before `build` makes the list that the command calls.
void run_built(uint8_t* rdram, auto build) {
    const gpr command = globals::frame_commands(rdram);
    globals::frame_commands(rdram) = int32_t(ADD32(command, Command::bytes));
    MEM_W(Command::first, command) = call_list;
    MEM_W(Command::second, command) = uint32_t(build()) & 0xFFFFFF;
}

// H-RES: y counts lines of the normal picture, so it doubles, and so do the
// rows of an image that is not made for it.
struct Lines { int32_t of_y, of_row; };
Lines lines(uint8_t* rdram, gpr image) {
    if (globals::high_resolution(rdram) == 0) return {1, 1};
    return {2, MEM_BU(single_lines, image) == 0 ? 2 : 1};
}
// Texture steps for each pixel. The tiles double S and T, so 0x200 is one texel.
constexpr uint32_t steps(int32_t lines_of_row) { return 0x02000000 | (lines_of_row == 2 ? 0x100 : 0x200); }

// All of an image: the last arguments of its set-up and its load.
gpr set_up_all(uint8_t* rdram, const Frame& frame, recomp_func_t* builder, gpr image, int mask) {
    return frame.call(builder, image, MEM_W(width, image), MEM_W(height, image), mask);
}
gpr load_all(uint8_t* rdram, const Frame& frame, gpr image) {
    return frame.call(image_load_part_to_tmem, image, MEM_W(width, image), MEM_W(height, image), 0, 0);
}

// T of the top line. The tiles mirror T every 64 rows, so from 128 - rows on
// it runs down from the last row that was loaded to the first.
uint32_t top_t(int32_t rows) { return uint32_t(0x80 - rows) * 0x10; }

// gSPScisTextureRectangle: cuts what is left of or above the picture. The step
// is one texel per pixel in S and `lines_of_row` lines per row in T.
void clipped_rectangle(List& list, int32_t x, int32_t y, int32_t right, int32_t bottom, uint32_t s, auto t,
    int32_t lines_of_row) {
    const auto quarters = [](int32_t value) { return int32_t(int16_t(uint32_t(value) * 4)); };
    const auto edge = [&](int32_t value) { return uint32_t(std::max(quarters(value), 0)); };
    list(texture_rectangle | pair(edge(right), edge(bottom)), pair(edge(x), edge(y)));
    const int32_t cut_s = std::min(quarters(x) * 0x200 >> 7, 0);
    // Like the macro, this tests y before it is reduced to 16 bits.
    const int32_t cut_t = int32_t(uint32_t(y) * 4) < 0 ? std::min(quarters(y) * (0x200 / lines_of_row) >> 7, 0) : 0;
    list(half_1, [&] { return (s - uint32_t(cut_s)) << 16 | ((t() - uint32_t(cut_t)) & 0xFFFF); });
    list(half_2, steps(lines_of_row));
}

// The end of every set-up list: tile 0 holds the image from the start of TMEM,
// mirrored in S every 2^mask texels and in T every 64.
void set_up_tile(List& list, uint32_t kind, int32_t tile_width, int32_t rows, int32_t words, uint32_t mask) {
    constexpr uint32_t mirror_t = 1 << 18, mask_t = 6 << 14, double_t = 0xF << 10, mirror_s = 1 << 8, double_s = 0xF;
    list(texture_perspective, 0);
    list(tile_sync);
    list(set_tile | kind | (uint32_t(words) & 0x1FF) << 9,
        mirror_t | mask_t | double_t | mirror_s | (mask & 0xF) << 4 | double_s);
    list(set_tile_size, pair(uint32_t(tile_width) * 0x10, uint32_t(rows) * 0x10));
    list(end_list);
}
}

// image_set_size_and_format(image, width, height, format): sizes in texels.
extern "C" void image_set_size_and_format(uint8_t* rdram, recomp_context* ctx) {
    const gpr image = checked(ctx->r4);
    MEM_W(width, image) = ctx->r5;
    MEM_W(height, image) = ctx->r6;
    MEM_W(format, image) = ctx->r7;
    MEM_B(fading, image) = 0;
}

// image_allocate_texels(image, bytes): allocates its texels.
extern "C" void image_allocate_texels(uint8_t* rdram, recomp_context* ctx) {
    const gpr image = checked(ctx->r4), bytes = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(capacity, image) = bytes;
    MEM_W(texels, image) = frame.call(heap_allocate, bytes);
}

// image_load(image, ROM address): loads packed texels into its memory.
// It only prints a warning when they do not fit.
extern "C" void image_load(uint8_t* rdram, recomp_context* ctx) {
    const gpr image = checked(ctx->r4), source = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    const auto bytes = [&] { return int32_t(frame.call(cartridge_unpacked_size, source)); };
    if (const int32_t needed = bytes(); int32_t(MEM_W(capacity, image)) < needed && bytes() != unchecked_bytes)
        frame.call(sdk_rmonPrintf_empty, rom_text::warning_image_too_large_ifacetexture_load);
    frame.call(cartridge_unpack_file, MEM_W(texels, image), source, 0);
}

// image_set_color(image, red, green, blue): 0 to 255 each.
extern "C" void image_set_color(uint8_t* rdram, recomp_context* ctx) {
    const gpr image = checked(ctx->r4);
    MEM_B(red, image) = ctx->r5;
    MEM_B(green, image) = ctx->r6;
    MEM_B(blue, image) = ctx->r7;
}

// image_get_color(image, u8 out[3]): its color.
extern "C" void image_get_color(uint8_t* rdram, recomp_context* ctx) {
    const gpr image = checked(ctx->r4), out = ctx->r5;
    wdc_require_guest_range(out, 3);
    MEM_B(out_red, out) = MEM_BU(red, image);
    MEM_B(out_green, out) = MEM_BU(green, image);
    MEM_B(out_blue, out) = MEM_BU(blue, image);
}

// image_set_palette(image, palette): 16 or 256 RGBA16 colors.
extern "C" void image_set_palette(uint8_t* rdram, recomp_context* ctx) { MEM_W(palette, checked(ctx->r4)) = ctx->r5; }

// image_get_texels(image): its texels.
extern "C" void image_get_texels(uint8_t* rdram, recomp_context* ctx) { ctx->r2 = MEM_W(texels, checked(ctx->r4)); }

// image_set_texels(image, texels).
extern "C" void image_set_texels(uint8_t* rdram, recomp_context* ctx) { MEM_W(texels, checked(ctx->r4)) = ctx->r5; }

// image_allow_palette_fade(image, fading): palette images only. The color's red is
// then a gray added to the picture, and its blue scales the picture.
extern "C" void image_allow_palette_fade(uint8_t* rdram, recomp_context* ctx) { MEM_B(fading, checked(ctx->r4)) = ctx->r5; }

// image_set_hires_row_height(image, single lines): whether an H-RES picture shows each
// row of texels on one line. Otherwise it uses two, so the size stays the same.
extern "C" void image_set_hires_row_height(uint8_t* rdram, recomp_context* ctx) { MEM_B(single_lines, checked(ctx->r4)) = ctx->r5; }

// image_get_hires_row_height(image): what image_set_hires_row_height set.
extern "C" void image_get_hires_row_height(uint8_t* rdram, recomp_context* ctx) { ctx->r2 = MEM_BU(single_lines, checked(ctx->r4)); }

// image_draw_upright_line(image, x, y, width, height): fills a rectangle with an I4
// image turned a quarter, for upright lines. It ignores `single_lines`.
extern "C" void image_draw_upright_line(uint8_t* rdram, recomp_context* ctx) {
    const gpr image = checked(ctx->r4);
    const uint32_t x = ctx->r5, y = ctx->r6, across = ctx->r7, down = argument(rdram, ctx, 5);
    const Frame frame(rdram, ctx, 0x38);
    run_built(rdram, [&] { return load_all(rdram, frame, image); });
    run_built(rdram, [&] { return set_up_all(rdram, frame, image_setup_i4, image, 8); });
    List list{rdram, frame.call(draw_memory_display_list, 8)};
    run(rdram, list.at);
    const uint32_t scale = globals::high_resolution(rdram) != 0 ? 2 : 1;
    list(texture_rectangle_flip | corner(x + across, (y + down) * scale), corner(x, y * scale));
    list(half_1, [&] { return top_t(MEM_W(height, image)) & 0xFFFF; });
    list(half_2, steps(scale));
    list(end_list);
}

// image_draw(image, x, y, flip x, flip y): draws it all. It must fit
// TMEM and lie inside the picture, because nothing here clips it.
extern "C" void image_draw(uint8_t* rdram, recomp_context* ctx) {
    const gpr image = checked(ctx->r4);
    const uint32_t x = ctx->r5, y = ctx->r6;
    const bool flip_x = uint8_t(ctx->r7) != 0, flip_y = uint8_t(argument(rdram, ctx, 5)) != 0;
    const Frame frame(rdram, ctx, 0x40);
    constexpr recomp_func_t* set_ups[] = {image_setup_rgba16, image_setup_i4, image_setup_ia4, image_setup_ci4, image_setup_ci8};
    const uint32_t kind = MEM_W(format, image);
    if (kind <= ci8) run_built(rdram, [&] { return set_up_all(rdram, frame, set_ups[kind], image, 9); });
    run_built(rdram, [&] { return load_all(rdram, frame, image); });
    List list{rdram, frame.call(draw_memory_display_list, 0xC)};
    run(rdram, list.at);
    const Lines scale = lines(rdram, image);
    list(texture_rectangle | corner(x + MEM_W(width, image), y * scale.of_y + MEM_W(height, image) * scale.of_row),
        corner(x, y * scale.of_y));
    list(half_1, [&] {
        // S repeats every 1024 texels, so from 1024 - width on it runs backwards.
        const uint32_t s = flip_x ? uint32_t(0x400 - MEM_W(width, image)) * 0x10 : 0;
        return s << 16 | ((flip_y ? 0 : top_t(MEM_W(height, image))) & 0xFFFF);
    });
    list(half_2, steps(scale.of_row));
    list(pipe_sync);
    list(end_list);
}

// image_draw_part_of_width(image, x, y, first column, width): draws those columns of
// an I4 or CI4 image, clipped to the picture. A CI4 image is always drawn as
// if in H-RES with doubled rows; other formats only print an error.
extern "C" void image_draw_part_of_width(uint8_t* rdram, recomp_context* ctx) {
    const gpr image = checked(ctx->r4);
    const uint32_t x = ctx->r5, y = ctx->r6, first = ctx->r7, columns = argument(rdram, ctx, 5);
    const Frame frame(rdram, ctx, 0x60);
    const int32_t kind = MEM_W(format, image);
    if (kind != i4 && kind != ci4) {
        frame.call(sdk_rmonPrintf_empty, rom_text::not_implemented_ifacetexture_displaysection);
        return;
    }
    run_built(rdram, [&] { return load_all(rdram, frame, image); });
    run_built(rdram, [&] {
        return kind == i4 ? set_up_all(rdram, frame, image_setup_i4, image, 9) : set_up_all(rdram, frame, image_setup_ci4, image, 8);
    });
    List list{rdram, frame.call(draw_memory_display_list, 8)};
    run(rdram, list.at);
    const Lines scale = kind == i4 ? lines(rdram, image) : Lines{2, 2};
    const uint32_t top = y * scale.of_y;
    clipped_rectangle(list, x, top, x + columns, top + MEM_W(height, image) * scale.of_row, first * 0x10,
        [&] { return top_t(MEM_W(height, image)); }, scale.of_row);
    list(end_list);
}

// image_draw_in_tiles(image, x, y, count, tile width, tile height): draws the
// first `count` tiles of an image too big for TMEM, clipped to the picture.
// Tiles go right and then down, from the image's top left. One tile alone may
// be any part of the width.
extern "C" void image_draw_in_tiles(uint8_t* rdram, recomp_context* ctx) {
    const gpr image = checked(ctx->r4);
    const int32_t x = ctx->r5, count = ctx->r7;
    int32_t y = ctx->r6;
    const int32_t tile_width = argument(rdram, ctx, 5), tile_height = argument(rdram, ctx, 6);
    const Frame frame(rdram, ctx, 0xD8);
    if (tile_width == 0) return;
    if (globals::high_resolution(rdram) != 0) y = uint32_t(y) * 2;
    const auto set_up_tiles = [&](recomp_func_t* builder, int mask) {
        run_built(rdram, [&] { return frame.call(builder, image, tile_width, tile_height, mask); });
    };
    const auto set_up_image = [&](recomp_func_t* builder) {
        run_built(rdram, [&] { return set_up_all(rdram, frame, builder, image, 9); });
    };
    switch (uint32_t(MEM_W(format, image))) {
    case rgba16: set_up_tiles(image_setup_rgba16, 6); break;
    case i4: set_up_image(image_setup_i4); break;
    case ia4: set_up_image(image_setup_ia4); break;
    case ci4: set_up_tiles(image_setup_ci4, 9); break;
    case ci8: set_up_tiles(image_setup_ci8, 9); break;
    }
    if (count <= 0) return;
    const int32_t row_end = tile_width * (int32_t(MEM_W(width, image)) / tile_width);
    int32_t left = 0, top = 0;
    for (int32_t i = 0; i < count; ++i) {
        if (left == row_end) {
            left = 0;
            top += tile_height;
        }
        run_built(rdram, [&] {
            const int32_t columns = count == 1 ? int32_t(MEM_W(width, image)) : tile_width;
            return frame.call(image_load_part_to_tmem, image, columns, tile_height, left, top);
        });
        List list{rdram, frame.call(draw_memory_display_list, 0xB)};
        run(rdram, list.at);
        const int32_t line = globals::high_resolution(rdram) != 0 ? lines(rdram, image).of_row : 1;
        clipped_rectangle(list, x + left, y + top * line, x + left + tile_width, y + (top + tile_height) * line, 0,
            [&] { return top_t(tile_height); }, line);
        list(end_list);
        left += tile_width;
    }
}

// image_load_part_to_tmem(image, width, rows, left, first row): returns a list that
// loads that part of the image to the start of TMEM. `first row` counts from
// the top of the picture. It loads every format as RGBA16, four or two texels
// in one; the set-up lists give the real one. An unknown format prints an
// error and loads nonsense.
extern "C" void image_load_part_to_tmem(uint8_t* rdram, recomp_context* ctx) {
    const gpr image = checked(ctx->r4);
    const int32_t columns = ctx->r5, rows = ctx->r6, first_row = argument(rdram, ctx, 5);
    int32_t left = ctx->r7;
    const Frame frame(rdram, ctx, 0x30);
    const gpr start = frame.call(draw_memory_display_list, 0xE);
    int32_t image_width = 0, words = 0; // 16-bit texels in a row of the image, 64-bit words in one of the part
    switch (uint32_t(MEM_W(format, image))) {
    case rgba16:
        image_width = MEM_W(width, image);
        words = columns >> 2;
        break;
    case i4: case ia4: case ci4:
        image_width = int32_t(MEM_W(width, image)) >> 2;
        words = columns >> 4;
        break;
    case ci8:
        image_width = int32_t(MEM_W(width, image)) >> 1;
        words = columns >> 3;
        break;
    default:
        frame.call(sdk_rmonPrintf_empty, rom_text::error_ifacetexture_m_loadtilesection);
        break;
    }
    List list{rdram, start};
    list(set_texture_image | as_rgba16 | (uint32_t(image_width - 1) & 0xFFF), [&] { return MEM_W(texels, image); });
    list(tile_sync);
    list(set_tile | as_rgba16 | (uint32_t(words) & 0x1FF) << 9, load_tile_7 | 0x9BE7F); // its clamping and masks do not matter
    const int32_t top = MEM_W(height, image) - rows - first_row;
    switch (uint32_t(MEM_W(format, image))) {
    case i4: case ia4: case ci4: left >>= 2; break;
    case ci8: left >>= 1; break;
    }
    list(load_sync);
    list(load_tile | corner(left, top), load_tile_7 | corner(left + columns - 1, top + rows - 1));
    list(end_list);
    ctx->r2 = start;
}

// image_setup_rgba16(image, width, rows, S mask bits): returns a list that sets
// up an RGBA16 image, blended by its alpha.
extern "C" void image_setup_rgba16(uint8_t* rdram, recomp_context* ctx) {
    const int32_t columns = ctx->r5, rows = ctx->r6;
    const uint32_t mask = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    const gpr start = frame.call(draw_memory_display_list, 0x10);
    List list{rdram, start};
    list(pipe_sync);
    list(cycle_type, 0);
    list(set_combine | 0xFFFFFF, 0xFFFCF279); // the texel
    list(alpha_compare, 0);
    list(render_mode, translucent);
    list(triangle_kind, shaded_textured);
    list(texture_filter, 0);
    list(palette_type, 0);
    set_up_tile(list, as_rgba16, columns, rows, columns >> 2, mask);
    ctx->r2 = start;
}

// Loads the palette at the middle of TMEM and sets up a CI4 or CI8 image,
// opaque. A fading one shows texel * blue / 256 + red, all three channels alike.
namespace {
void set_up_palette(uint8_t* rdram, recomp_context* ctx, int colors, uint32_t kind, int word_shift) {
    const gpr image = checked(ctx->r4);
    const int32_t columns = ctx->r5, rows = ctx->r6;
    const uint32_t mask = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    const gpr start = frame.call(draw_memory_display_list, 0x18);
    List list{rdram, start};
    list(set_texture_image | as_rgba16, MEM_W(palette, image));
    list(tile_sync);
    list(set_tile | 0x100, load_tile_7);
    list(load_sync);
    list(load_palette, load_tile_7 | uint32_t(colors - 1) << 14);
    list(pipe_sync);
    list(pipe_sync);
    list(cycle_type, 0);
    if (MEM_BU(fading, image) != 0) {
        const uint32_t gray = MEM_BU(red, image);
        list(set_combine | 0x157E2A, 0xFFFDFCFE); // texel * primitive alpha + primitive color
        list(primitive_color, gray << 24 | gray << 16 | gray << 8 | MEM_BU(blue, image));
    } else {
        list(set_combine | 0xFFFFFF, 0xFFFCF279); // the texel
    }
    list(render_mode, replace);
    list(triangle_kind, shaded_textured);
    list(texture_filter, 0);
    list(palette_type, palette_rgba16);
    list(texture_lod, 0);
    set_up_tile(list, kind, columns, rows, columns >> word_shift, mask);
    ctx->r2 = start;
}
}

// image_setup_ci4(image, width, rows, S mask bits): returns a list that sets
// up a CI4 image and its 16 colors.
extern "C" void image_setup_ci4(uint8_t* rdram, recomp_context* ctx) {
    set_up_palette(rdram, ctx, 16, as_ci4, 4);
}

// image_setup_ci8(image, width, rows, S mask bits): returns a list that sets
// up a CI8 image and its 256 colors.
extern "C" void image_setup_ci8(uint8_t* rdram, recomp_context* ctx) {
    set_up_palette(rdram, ctx, 256, as_ci8, 3);
}

// The image's color, opaque.
namespace {
uint32_t color(uint8_t* rdram, gpr image) {
    return uint32_t(MEM_BU(red, image)) << 24 | uint32_t(MEM_BU(green, image)) << 16 | uint32_t(MEM_BU(blue, image)) << 8;
}
}

// image_setup_i4(image, width, rows, S mask bits): returns a list that sets
// up an I4 image: the image's color with the texel as its alpha.
extern "C" void image_setup_i4(uint8_t* rdram, recomp_context* ctx) {
    const gpr image = checked(ctx->r4);
    const int32_t columns = ctx->r5, rows = ctx->r6;
    const uint32_t mask = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    const gpr start = frame.call(draw_memory_display_list, 0x10);
    List list{rdram, start};
    list(pipe_sync);
    list(cycle_type, 0);
    list(set_combine | 0xFFFFFF, 0xFFFDF2F9); // primitive color, texel alpha
    list(primitive_color, color(rdram, image));
    list(render_mode, globals::race_held(rdram) != 0 || globals::results_page(rdram) != 0 ? translucent : cloud);
    list(triangle_kind, shaded_textured);
    list(texture_filter, 0);
    list(palette_type, 0);
    set_up_tile(list, as_i4, columns, rows, columns >> 4, mask);
    ctx->r2 = start;
}

// image_setup_ia4(image, width, rows, S mask bits): returns a list that sets
// up an IA4 image: the intensity scales the image's color.
extern "C" void image_setup_ia4(uint8_t* rdram, recomp_context* ctx) {
    const gpr image = checked(ctx->r4);
    const int32_t columns = ctx->r5, rows = ctx->r6;
    const uint32_t mask = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    const gpr start = frame.call(draw_memory_display_list, 0x10);
    List list{rdram, start};
    list(pipe_sync);
    list(cycle_type, 0);
    list(set_combine | 0x30FE61, 0x55FEF379); // from environment to primitive color by the texel, texel alpha
    list(primitive_color, color(rdram, image));
    list(environment_color, 0);
    list(render_mode, translucent);
    list(triangle_kind, shaded_textured);
    list(texture_filter, 0);
    list(palette_type, 0);
    set_up_tile(list, as_ia4, columns, rows, columns >> 4, mask);
    ctx->r2 = start;
}
