#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_memory.h"

#include <initializer_list>

extern "C" {
void cartridge_unpack_file(uint8_t*, recomp_context*); // out, packed file, stream or 0: unpacks a file
void draw_memory_display_list(uint8_t*, recomp_context*); // command count: arena display list
void sprite_sheet_set_texels(uint8_t*, recomp_context*); // sheet, texels: sets where they are
void sprite_sheet_allocate_texels(uint8_t*, recomp_context*); // sheet: allocates its texels
void sprite_sheet_unpack_texels(uint8_t*, recomp_context*); // sheet: unpacks its texels
void sprite_sheet_load(uint8_t*, recomp_context*); // sheet: loads it
void sprite_draw_part(uint8_t*, recomp_context*); // sheet, x, y, s, t, width, height, scale: draw part
void hud_text_width(uint8_t*, recomp_context*); // glyphs: width
void hud_draw_text(uint8_t*, recomp_context*); // sheet, glyphs, x, y: draw
void heap_allocate(uint8_t*, recomp_context*); // bytes: allocate
}

// The sprites of the race HUD and the pause menu. A sheet is one texture of up
// to 4 KiB with three display lists of its own; a sprite is a part of it, and a
// text a list of parts. Positions are picture pixels, which the two shifts
// double in H-RES. src/game_race_hud.cpp draws the panel. Game thread.
namespace {
using layout::Command, layout::Scene;
using wdc::guest::argument;
using wdc::guest::address;
using wdc::guest::Frame;
using wdc::guest::load_float;

// A sheet. The three lists are what a BOSS triangle also takes.
constexpr int file_start = 0x0, file_end = 0x4;    // cartridge
constexpr int texel_size = 0x8;                    // s32: 4 << n bits
constexpr int sheet_width = 0xC, sheet_height = 0x10; // s32, texels; rows are stored from the bottom up
constexpr int set_up = 0x14, load_texture = 0x18, set_colors = 0x1C; // display lists
constexpr int texels = 0x20;                       // RAM address
constexpr int sheet_bytes = 0x24, row_word = 8;    // a row fills whole 8-byte words
constexpr int image_address = Command::second;      // `load_texture` begins with the address to load from

// A glyph is a part of a sheet. A text is a list of addresses of them, ended by
// 0; a 1 stands for a space. Glyphs have an outline, so neighbours overlap.
constexpr int glyph_s = 0x0, glyph_t = 0x4, glyph_width = 0x8, glyph_height = 0xC; // s32 texels
constexpr int cell_s = 0x0, cell_t = 0x4, cell_bytes = 8; // of digit_cells, s32 texels
constexpr int32_t space = 1, space_width = 2, overlap = 2;
constexpr int32_t full_size = 0x100;

// Display list commands.
constexpr uint32_t call_list = 0x0E000000, end_list = 0xDF000000, texture_rectangle = 0xE4000000,
    half_1 = 0xE1000000, half_2 = 0xF1000000, physical = 0x00FFFFFF;

void call(uint8_t* rdram, uint32_t list) {
    const gpr command = globals::frame_commands(rdram);
    globals::frame_commands(rdram) = int32_t(ADD32(command, Command::bytes));
    MEM_W(Command::first, command) = call_list;
    MEM_W(Command::second, command) = list & physical;
}

}

// sprite_sheet_set_texels(sheet, texels): sets where they are, in its list too.
extern "C" void sprite_sheet_set_texels(uint8_t* rdram, recomp_context* ctx) {
    const gpr sheet = ctx->r4;
    wdc_require_guest_range(sheet, sheet_bytes, 4);
    MEM_W(texels, sheet) = ctx->r5;
    MEM_W(image_address, MEM_W(load_texture, sheet)) = ctx->r5;
}

// sprite_sheet_allocate_texels(sheet): allocates its texels.
extern "C" void sprite_sheet_allocate_texels(uint8_t* rdram, recomp_context* ctx) {
    const gpr sheet = ctx->r4;
    wdc_require_guest_range(sheet, sheet_bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    const uint32_t size = MEM_W(texel_size, sheet);
    const int shift = size == 0 ? 4 : size == 1 ? 3 : 2; // texels in 8 bytes: 16, 8 or 4
    const int32_t row = ((MEM_W(sheet_width, sheet) + (1 << shift) - 1) >> shift) * row_word;
    const gpr memory = frame.call(heap_allocate, int32_t(uint32_t(MEM_W(sheet_height, sheet)) * uint32_t(row)));
    frame.call(sprite_sheet_set_texels, sheet, memory);
}

// sprite_sheet_unpack_texels(sheet): unpacks its texels from the cartridge.
extern "C" void sprite_sheet_unpack_texels(uint8_t* rdram, recomp_context* ctx) {
    const gpr sheet = ctx->r4;
    wdc_require_guest_range(sheet, sheet_bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(cartridge_unpack_file, int32_t(MEM_W(texels, sheet)), int32_t(MEM_W(file_start, sheet)), 0);
}

// sprite_sheet_load(sheet): loads it, into new memory.
extern "C" void sprite_sheet_load(uint8_t* rdram, recomp_context* ctx) {
    const gpr sheet = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(sprite_sheet_allocate_texels, sheet);
    frame.call(sprite_sheet_unpack_texels, sheet);
}

// sprite_draw_part(sheet, x, y, s, t, width, height, scale): draws a part of
// the sheet with its lower left texel at s, t, at `scale` / 256 of its size.
// Parts drawn one after another from the same sheet set it up only once.
extern "C" void sprite_draw_part(uint8_t* rdram, recomp_context* ctx) {
    const gpr sheet = ctx->r4;
    const uint32_t x = ctx->r5, y = ctx->r6, s = ctx->r7;
    const uint32_t t = argument(rdram, ctx, 5), width = argument(rdram, ctx, 6), height = argument(rdram, ctx, 7),
        scale = argument(rdram, ctx, 8);
    wdc_require_guest_range(sheet, sheet_bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    const auto interrupted = [&] { return int32_t(globals::sprite_commands_after(rdram)) != int32_t(globals::frame_commands(rdram)); };
    const auto use = [&](int list, gpr current) {
        if (!interrupted() && int32_t(AT_W(current)) == int32_t(MEM_W(list, sheet))) return;
        // Reads the sheet between the stores, as the ROM does.
        const gpr command = globals::frame_commands(rdram);
        globals::frame_commands(rdram) = int32_t(ADD32(command, Command::bytes));
        MEM_W(Command::first, command) = call_list;
        MEM_W(Command::second, command) = MEM_W(list, sheet) & physical;
        AT_W(current) = MEM_W(list, sheet);
    };
    use(set_up, globals::sprite_current_setup);
    use(load_texture, globals::sprite_current_texture);
    use(set_colors, globals::sprite_current_colors);
    if (interrupted()) call(rdram, globals::sprite_no_perspective.address);

    const gpr list = frame.call(draw_memory_display_list, 4);
    call(rdram, uint32_t(list));
    // Corners are in quarter pixels. The set-up doubles s and t, so that one
    // texel is 16 units and a step of one texel a pixel is 1 << 9. t runs down.
    const uint32_t by_x = globals::overlay_x_shift(rdram), by_y = globals::overlay_y_shift(rdram);
    const auto shifted = [](uint32_t value, uint32_t by) { return value << (by & 31); };
    const uint32_t left = shifted(x, by_x + 2), top = shifted(y, by_y + 2);
    const auto extent = [&](uint32_t size, uint32_t by) { return uint32_t(int32_t(shifted(size, by) * scale) >> 6); };
    const auto corner = [](uint32_t at_x, uint32_t at_y) { return (at_x & 0xFFF) << 12 | (at_y & 0xFFF); };
    const uint32_t rectangle[] = {
        texture_rectangle | corner(left + extent(width, by_x), top + extent(height, by_y)), corner(left, top),
        half_1, s << 20 | (((t + height) * 16 - 1) & 0xFFFF),
        half_2, shifted(1, 9 - by_x) << 16 | (shifted(~0u, 9 - by_y) & 0xFFFF),
        end_list, 0,
    };
    for (int i = 0; i < 8; ++i) MEM_W(i * 4, list) = rectangle[i];
    globals::sprite_commands_after(rdram) = globals::frame_commands(rdram);
}

// sprite_draw_whole(sheet, x, y, scale): draws all of it.
extern "C" void sprite_draw_whole(uint8_t* rdram, recomp_context* ctx) {
    const gpr sheet = ctx->r4;
    const int32_t x = ctx->r5, y = ctx->r6, scale = ctx->r7;
    wdc_require_guest_range(sheet, sheet_bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    frame.call(sprite_draw_part, sheet, x, y, 0, 0, int32_t(MEM_W(sheet_width, sheet)), int32_t(MEM_W(sheet_height, sheet)), scale);
}

// sprite_end_drawing(sheet): after the last sprite, waits for the RDP and takes
// back its usual modes. The argument is not used.
extern "C" void sprite_end_drawing(uint8_t* rdram, recomp_context*) {
    call(rdram, globals::sprite_normal_drawing.address);
}

// hud_draw_time(sheet, font, x, y, float32 seconds): draws a time as
// 000:00.00, each digit at a fixed place. Longer times show 1000 minutes.
extern "C" void hud_draw_time(uint8_t* rdram, recomp_context* ctx) {
    constexpr int colon = 0x330, point = 0x340, colon_width = 0x168; // of a font
    constexpr int digits = 7, tens_of_seconds = 3, cell_width = 10, cell_height = 11;
    const gpr sheet = ctx->r4, font = ctx->r5;
    const int32_t x = ctx->r6, y = ctx->r7;
    const float seconds = std::bit_cast<float>(argument(rdram, ctx, 5));
    const Frame frame(rdram, ctx, 0x68);

    const int32_t digit_width = globals::hud_narrow_font_used(rdram) != 0 ? 4 : 7;
    const int32_t after_minutes = digit_width * 3 + x;
    frame.call(hud_draw_text, sheet, ADD32(font, colon), after_minutes, y);
    frame.call(hud_draw_text, sheet, ADD32(font, point),
               after_minutes + MEM_W(colon_width, font) + digit_width * 2 - 3, y);

    float left = globals::hud_longest_time(rdram) < seconds ? globals::hud_most_hundredths(rdram) : seconds * 100.0f;
    const gpr places = globals::hud_narrow_font_used(rdram) != 0 ? globals::narrow_digit_places : globals::digit_places;
    const float by_ten = globals::one_tenth(rdram), by_six = globals::one_sixth(rdram);
    int32_t whole = TRUNC_W_S(left);
    for (int i = 0; i < digits; ++i) {
        const int base = i == tens_of_seconds ? 6 : 10;
        left *= base == 6 ? by_six : by_ten;
        const int32_t rest = TRUNC_W_S(left);
        const gpr cell = address(globals::digit_cells.address + uint32_t(whole - rest * base) * cell_bytes);
        whole = rest;
        frame.call(sprite_draw_part, sheet, MEM_W(i * 4, places) + x, y, int32_t(MEM_W(cell_s, cell)), int32_t(MEM_W(cell_t, cell)),
                   cell_width, cell_height, full_size);
    }
}

// hud_text_width(glyphs): the width of a text in pixels.
extern "C" void hud_text_width(uint8_t* rdram, recomp_context* ctx) {
    int32_t width = overlap;
    for (gpr at = ctx->r4; const int32_t glyph = AT_W(at); at = ADD32(at, 4))
        width += glyph == space ? space_width : int32_t(MEM_W(glyph_width, gpr(glyph))) - overlap;
    ctx->r2 = width;
}

// hud_draw_text(sheet, glyphs, x, y): draws a text from x to the right.
extern "C" void hud_draw_text(uint8_t* rdram, recomp_context* ctx) {
    const gpr sheet = ctx->r4;
    gpr at = ctx->r5;
    int32_t x = ctx->r6;
    const int32_t y = ctx->r7;
    const Frame frame(rdram, ctx, 0x48);
    for (; const int32_t entry = AT_W(at); at = ADD32(at, 4)) {
        if (entry == space) {
            x += space_width;
            continue;
        }
        const gpr glyph = entry;
        const auto get = [&](int field) { return int32_t(MEM_W(field, glyph)); };
        frame.call(sprite_draw_part, sheet, x, y, get(glyph_s), get(glyph_t), get(glyph_width), get(glyph_height), full_size);
        x += get(glyph_width) - overlap;
    }
}

// hud_draw_centered_text(sheet, glyphs, x, y): draws a text around x.
extern "C" void hud_draw_centered_text(uint8_t* rdram, recomp_context* ctx) {
    const gpr sheet = ctx->r4, glyphs = ctx->r5;
    const int32_t centre = ctx->r6, y = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    const int32_t width = frame.call(hud_text_width, glyphs);
    frame.call(hud_draw_text, sheet, glyphs, centre - (width >> 1), y);
}

// hud_load_race(): loads the race HUD: the texts for qualifying or a race,
// speed units for the player's setting. The map's texels are a buffer that the
// track fills.
extern "C" void hud_load_race(uint8_t* rdram, recomp_context* ctx) {
    constexpr int qualifying = 1;
    const Frame frame(rdram, ctx, 0x18);
    const auto load = [&](uint32_t sheet) { frame.call(sprite_sheet_load, address(sheet)); };
    const auto files = [&](uint32_t sheet, int32_t start, int32_t end) {
        MEM_W(file_start, address(sheet)) = start;
        MEM_W(file_end, address(sheet)) = end;
    };
    for (uint32_t sheet : {globals::sprite_dial.address, globals::sprite_dial_cap.address, globals::sprite_small_dial.address, globals::sprite_small_dial_cap.address, globals::sprite_needle.address, globals::sprite_large_digits.address, globals::sprite_small_digits.address, globals::sprite_wrong_way.address}) load(sheet);

    if (globals::next_race_kind(rdram) == qualifying) {
        files(globals::sprite_text.address, 0x999450, 0x999A00);
        files(globals::sprite_narrow_text.address, 0x999A00, 0x999F30);
    } else {
        files(globals::sprite_text.address, 0x998990, 0x998F30);
        files(globals::sprite_narrow_text.address, 0x998F30, 0x999450);
    }
    load(globals::sprite_text.address);
    load(globals::sprite_narrow_text.address);

    if (globals::option_units(rdram) == 'K') {
        files(globals::sprite_mph_low.address, 0x998610, 0x998650);
        files(globals::sprite_other_unit_low.address, 0x998690, 0x998710);
        files(globals::sprite_dial_units.address, 0x998790, 0x998820);
    } else {
        files(globals::sprite_mph_low.address, 0x998650, 0x998690);
        files(globals::sprite_other_unit_low.address, 0x998710, 0x998790);
        files(globals::sprite_dial_units.address, 0x998820, 0x9988B0);
    }
    load(globals::sprite_mph_low.address);
    load(globals::sprite_other_unit_low.address);
    load(globals::sprite_dial_units.address);
    frame.call(sprite_sheet_set_texels, globals::sprite_map, globals::map_texels);
}

// hud_choose_view_contents(view): what its HUD shows: 0 nothing, 1 everything, 2 the
// dial only. A replay has a setting of its own.
extern "C" void hud_choose_view_contents(uint8_t* rdram, recomp_context* ctx) {
    const gpr view = ctx->r4;
    ctx->r2 = MEM_W(MEM_W(Scene::hud_overridden, view) != 0 ? Scene::override_level : Scene::hud_level, view);
}
