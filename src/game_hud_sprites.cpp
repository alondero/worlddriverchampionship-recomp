#include "guest_call.h"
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
constexpr int image_address = 4;                   // `load_texture` begins with the address to load from

// A glyph is a part of a sheet. A text is a list of addresses of them, ended by
// 0; a 1 stands for a space. Glyphs have an outline, so neighbours overlap.
constexpr int glyph_s = 0x0, glyph_t = 0x4, glyph_width = 0x8, glyph_height = 0xC; // s32 texels
constexpr int32_t space = 1, space_width = 2, overlap = 2;
constexpr int32_t full_size = 0x100;

constexpr gpr x_shift = address(0x8007FE80), y_shift = address(0x8007FE84);
constexpr gpr narrow_font = address(0x80080640); // s32: the other font is in use
constexpr gpr commands = address(0x8007ED84);    // u32: the end of the frame's command list

// What the last part left set up; true only while nothing was added since.
constexpr gpr commands_after = address(0x8007FE88), current_set_up = address(0x8007FE8C),
    current_texture = address(0x8007FE90), current_colors = address(0x8007FE94);

// Display list commands.
constexpr uint32_t call_list = 0x0E000000, end_list = 0xDF000000, texture_rectangle = 0xE4000000,
    half_1 = 0xE1000000, half_2 = 0xF1000000, physical = 0x00FFFFFF;
constexpr uint32_t no_perspective = 0x8007FE98, normal_drawing = 0x8007FEB0; // lists in the ROM's data

void call(uint8_t* rdram, uint32_t list) {
    const gpr command = MEM_W(0, commands);
    MEM_W(0, commands) = int32_t(ADD32(command, 8));
    MEM_W(0, command) = call_list;
    MEM_W(4, command) = list & physical;
}

constexpr uint32_t wrong_way = 0x80080030, tiny_units = 0x80080098, small_units = 0x80080100, dial_units = 0x80080168,
    text = 0x800801D0, narrow_text = 0x80080238, map = 0x800802A0, large_digits = 0x80080308,
    small_digits = 0x80080370, dial = 0x800803D8, dial_cap = 0x80080440, small_dial = 0x800804A8,
    small_dial_cap = 0x80080510, needle = 0x80080578;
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
    const auto stacked = [&](int offset) { return uint32_t(MEM_W(offset, ctx->r29)); };
    const uint32_t t = stacked(0x10), width = stacked(0x14), height = stacked(0x18), scale = stacked(0x1C);
    wdc_require_guest_range(sheet, sheet_bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    const auto interrupted = [&] { return int32_t(MEM_W(0, commands_after)) != int32_t(MEM_W(0, commands)); };
    const auto use = [&](int list, gpr current) {
        if (!interrupted() && int32_t(MEM_W(0, current)) == int32_t(MEM_W(list, sheet))) return;
        // Reads the sheet between the stores, as the ROM does.
        const gpr command = MEM_W(0, commands);
        MEM_W(0, commands) = int32_t(ADD32(command, 8));
        MEM_W(0, command) = call_list;
        MEM_W(4, command) = MEM_W(list, sheet) & physical;
        MEM_W(0, current) = MEM_W(list, sheet);
    };
    use(set_up, current_set_up);
    use(load_texture, current_texture);
    use(set_colors, current_colors);
    if (interrupted()) call(rdram, no_perspective);

    const gpr list = frame.call(draw_memory_display_list, 4);
    call(rdram, uint32_t(list));
    // Corners are in quarter pixels. The set-up doubles s and t, so that one
    // texel is 16 units and a step of one texel a pixel is 1 << 9. t runs down.
    const uint32_t by_x = MEM_W(0, x_shift), by_y = MEM_W(0, y_shift);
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
    MEM_W(0, commands_after) = MEM_W(0, commands);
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
    call(rdram, normal_drawing);
}

// hud_draw_time(sheet, font, x, y, float32 seconds): draws a time as
// 000:00.00, each digit at a fixed place. Longer times show 1000 minutes.
extern "C" void hud_draw_time(uint8_t* rdram, recomp_context* ctx) {
    constexpr int colon = 0x330, point = 0x340, colon_width = 0x168; // of a font
    constexpr gpr longest = address(0x8009B150), most_hundredths = address(0x8009B154); // 60000 s
    constexpr gpr tenth = address(0x8009B158), sixth = address(0x8009B15C);
    constexpr gpr digit_places = address(0x80080D24), narrow_places = address(0x80080D40); // s32[7], the last digit first
    constexpr uint32_t digit_cells = 0x800805A0; // s32 s, t for each
    constexpr int digits = 7, tens_of_seconds = 3, cell_width = 10, cell_height = 11;
    const gpr sheet = ctx->r4, font = ctx->r5;
    const int32_t x = ctx->r6, y = ctx->r7;
    const float seconds = load_float(rdram, ctx->r29, 0x10);
    const Frame frame(rdram, ctx, 0x68);

    const int32_t digit_width = MEM_W(0, narrow_font) != 0 ? 4 : 7;
    const int32_t after_minutes = digit_width * 3 + x;
    frame.call(hud_draw_text, sheet, ADD32(font, colon), after_minutes, y);
    frame.call(hud_draw_text, sheet, ADD32(font, point),
               after_minutes + MEM_W(colon_width, font) + digit_width * 2 - 3, y);

    float left = load_float(rdram, longest) < seconds ? load_float(rdram, most_hundredths) : seconds * 100.0f;
    const gpr places = MEM_W(0, narrow_font) != 0 ? narrow_places : digit_places;
    const float by_ten = load_float(rdram, tenth), by_six = load_float(rdram, sixth);
    int32_t whole = TRUNC_W_S(left);
    for (int i = 0; i < digits; ++i) {
        const int base = i == tens_of_seconds ? 6 : 10;
        left *= base == 6 ? by_six : by_ten;
        const int32_t rest = TRUNC_W_S(left);
        const gpr cell = address(digit_cells + uint32_t(whole - rest * base) * 8);
        whole = rest;
        frame.call(sprite_draw_part, sheet, MEM_W(i * 4, places) + x, y, int32_t(MEM_W(0, cell)), int32_t(MEM_W(4, cell)),
                   cell_width, cell_height, full_size);
    }
}

// hud_text_width(glyphs): the width of a text in pixels.
extern "C" void hud_text_width(uint8_t* rdram, recomp_context* ctx) {
    int32_t width = overlap;
    for (gpr at = ctx->r4; const int32_t glyph = MEM_W(0, at); at = ADD32(at, 4))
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
    for (; const int32_t entry = MEM_W(0, at); at = ADD32(at, 4)) {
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
    constexpr gpr race_mode = address(0x800923E4), units = address(0x80099980); // s32; u8, 'M' or 'K'
    constexpr gpr map_texels = address(0x80090120);
    constexpr int qualifying = 1;
    const Frame frame(rdram, ctx, 0x18);
    const auto load = [&](uint32_t sheet) { frame.call(sprite_sheet_load, address(sheet)); };
    const auto files = [&](uint32_t sheet, int32_t start, int32_t end) {
        MEM_W(file_start, address(sheet)) = start;
        MEM_W(file_end, address(sheet)) = end;
    };
    for (uint32_t sheet : {dial, dial_cap, small_dial, small_dial_cap, needle, large_digits, small_digits, wrong_way}) load(sheet);

    if (MEM_W(0, race_mode) == qualifying) {
        files(text, 0x999450, 0x999A00);
        files(narrow_text, 0x999A00, 0x999F30);
    } else {
        files(text, 0x998990, 0x998F30);
        files(narrow_text, 0x998F30, 0x999450);
    }
    load(text);
    load(narrow_text);

    if (MEM_BU(0, units) == 'K') {
        files(tiny_units, 0x998610, 0x998650);
        files(small_units, 0x998690, 0x998710);
        files(dial_units, 0x998790, 0x998820);
    } else {
        files(tiny_units, 0x998650, 0x998690);
        files(small_units, 0x998710, 0x998790);
        files(dial_units, 0x998820, 0x9988B0);
    }
    load(tiny_units);
    load(small_units);
    load(dial_units);
    frame.call(sprite_sheet_set_texels, address(map), map_texels);
}

// hud_choose_view_contents(view): what its HUD shows: 0 nothing, 1 everything, 2 the
// dial only. A replay has a setting of its own.
extern "C" void hud_choose_view_contents(uint8_t* rdram, recomp_context* ctx) {
    constexpr int level = 0x2E8, in_replay = 0x2EC, replay_level = 0x2F0; // s32
    const gpr view = ctx->r4;
    ctx->r2 = MEM_W(MEM_W(in_replay, view) != 0 ? replay_level : level, view);
}
