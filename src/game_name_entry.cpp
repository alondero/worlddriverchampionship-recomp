#include "game_screen.h"

#include <iterator>

extern "C" {
void ticker_follow_selected_line(uint8_t*, recomp_context*); // ticker, shown: whether it shows the menu's line
void ticker_show_text(uint8_t*, recomp_context*); // ticker, string, style: set
void title_band_choose_picture(uint8_t*, recomp_context*); // title band, picture: the next one
void text_sprite(uint8_t*, recomp_context*); // text: its sprite
void text_character_count(uint8_t*, recomp_context*); // text: its number of characters
void text_set_small(uint8_t*, recomp_context*); // text, slot, string, cell width: set
void text_set_shadow(uint8_t*, recomp_context*); // text, shadowed
void text_draw(uint8_t*, recomp_context*); // text, x, y: draw
void glyphs_draw_small_character(uint8_t*, recomp_context*); // text, character, x, y: draw a single one
void text_copy_name_12(uint8_t*, recomp_context*); // out, name: copy up to 12 characters
void screen_transition_step(uint8_t*, recomp_context*); // screen: one step of its transition
void career_record_holder_name(uint8_t*, recomp_context*); // career: the name of the last record holder
void image_load(uint8_t*, recomp_context*); // sprite, ROM address: load
void image_set_hires_row_height(uint8_t*, recomp_context*); // sprite, one screen line per row
void image_draw(uint8_t*, recomp_context*); // sprite, x, y, flip x, flip y: draw
}

// The name entry: a keyboard of 7 rows of 7 keys on the left and the name in
// two rings on the right. screen_accept_line types and keyboard_move_cursor moves the
// cursor. Texts of the screen: 0 is empty and only lends its shadow and
// colour, 1 is the name and 2 to 8 are the rows of keys.
namespace {
using namespace wdc::screen;

constexpr gpr keys = address(0x80095650); // u8[7][7]: a to z, 0 to 9, -#*!@&:()|, a space, < and ~
constexpr gpr row_strings[] = {address(0x8009E180), address(0x8009E188), address(0x8009E190),
    address(0x8009E198), address(0x8009E1A0), address(0x8009E1A8), address(0x8009E1B0)};
constexpr gpr no_string = address(0x8009E17C), heading = address(0x8009E170); // "", "enter name"
constexpr int keys_in_row = last_key + 1, longest_name = 12;
constexpr int keys_x = 25, keys_y = 79, key_width = 15, key_height = 12; // pixels
constexpr int name_centre = 234, name_y = 110;
constexpr Color key_color{0xA0, 0xC2, 0xE3}, name_color{0xFE, 0xD2, 0x52};

// The cursor is a ring that grows and fades.
constexpr int32_t cursor_roms[] = {0xA51630, 0xA51750, 0xA51880, 0xA519C0, 0xA51AF0, 0xA51C10};
constexpr int cursor_pictures = std::size(cursor_roms);
constexpr int cursor_left = 9, cursor_above = 11; // from the key to the picture's corner
}

// name_entry_animate_cursor(screen): loads the cursor's picture; every second call
// goes on to the next one.
extern "C" void name_entry_animate_cursor(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const View view{rdram, frame, screen};
    if (view.get(Screen::cursor_picture) >= cursor_pictures) view.set(Screen::cursor_picture, 0);
    const int32_t picture = view.get(Screen::cursor_picture);
    if (picture >= 0) frame.call(image_load, view.part(Screen::cursor), cursor_roms[picture]);
    const bool waited = view.flag(Screen::cursor_waits) != 0;
    if (waited) view.set(Screen::cursor_picture, view.get(Screen::cursor_picture) + 1);
    view.flag(Screen::cursor_waits, !waited);
}

// name_entry_draw(screen): draws the name entry. Its transition also moves
// once a drawn frame, on top of the updates. A name with room left ends in the
// key under the cursor, which blinks.
extern "C" void name_entry_draw(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x40);
    const View view{rdram, frame, screen};
    const auto draw = [&](int sprite, int x, int y, bool flip_x, bool flip_y) {
        frame.call(image_draw, view.part(sprite), x, y, flip_x, flip_y);
    };
    // A ring is one quarter, drawn four times.
    const auto draw_ring = [&](int sprite, int left, int right, int top, int bottom) {
        draw(sprite, left, top, false, false);
        draw(sprite, left, bottom, false, true);
        draw(sprite, right, top, true, false);
        draw(sprite, right, bottom, true, true);
    };
    const auto one_line_per_row = [&](gpr text) {
        frame.call(image_set_hires_row_height, frame.call(text_sprite, text), 0);
    };
    if (!view.settled()) frame.call(screen_transition_step, screen);
    draw_ring(Screen::wide_ring, 137, 286, 65, 120);
    draw_ring(Screen::small_ring, 205, 237, 86, 118);
    for (int y = 65; y < 175; y += 22) draw(Screen::row_backing, 8, y, false, false);
    view.draw_titles();
    view.draw_bars();
    view.draw_ticker(Screen::lower_ticker, Screen::lower_left, 0, 480);
    view.clip_picture();
    if (view.get(Screen::transition) == ChangePage) return;

    const gpr name = view.text(1);
    const int32_t name_width = int32_t(frame.call(text_pixel_width, name));
    int32_t name_x = name_centre - (name_width >> 1);
    if (int32_t(frame.call(text_character_count, name)) == longest_name) name_x += 3;
    one_line_per_row(name);
    frame.call(text_draw, name, name_x, name_y);
    for (int row = 0; row < keys_in_row; ++row)
        frame.call(text_draw, view.text(2 + row), keys_x, keys_y + row * key_height);
    frame.call(image_draw, view.part(Screen::cursor), uint32_t(view.get(Screen::cursor_x)) - cursor_left,
        uint32_t(view.get(Screen::cursor_y)) - cursor_above, 0, 0);
    if (int32_t(frame.call(text_character_count, name)) >= longest_name) return;
    if (view.get(Screen::cursor_picture) >= cursor_pictures - 1) return;
    one_line_per_row(view.text(0));
    const int32_t end = int32_t(frame.call(text_pixel_width, name)) + name_x;
    const int32_t key = view.get(Screen::key_row) * keys_in_row + view.get(Screen::key_column);
    wdc_require_guest_index(key, keys_in_row * keys_in_row);
    frame.call(glyphs_draw_small_character, view.text(0), MEM_BU(key, keys), end, name_y);
}

// name_entry_open(screen): opens the name entry with the cursor on the end
// key: empty for a new career, with the last name for a record.
extern "C" void name_entry_open(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x48);
    const View view{rdram, frame, screen};
    const gpr lower = view.part(Screen::lower_ticker), name = view.part(Screen::name);
    const auto set_text = [&](int index, gpr string, int cell) {
        frame.call(text_set_small, view.text(index), index, string, cell);
    };
    frame.call(title_band_choose_picture, view.part(Screen::top_title), enter_title);
    frame.call(title_band_choose_picture, view.part(Screen::bottom_title), name_title);
    frame.call(ticker_follow_selected_line, view.part(Screen::upper_ticker), 0);
    frame.call(ticker_follow_selected_line, lower, 0);
    view.set(Screen::lower_left, 134);
    if (view.on(RecordName)) {
        frame.call(text_copy_name_12, name, frame.call(career_record_holder_name, career));
    } else {
        for (int i = 0; i < longest_name; ++i) view.flag(Screen::name + i, 0);
    }
    frame.call(ticker_show_text, lower, heading, 2);
    for (int field : {Screen::key_row, Screen::key_column, Screen::next_row, Screen::next_column}) view.set(field, last_key);
    set_text(0, no_string, 0);
    set_text(1, name, 0);
    for (int row = 0; row < keys_in_row; ++row) set_text(2 + row, row_strings[row], key_width);
    for (int index = 0; index < 2 + keys_in_row; ++index) {
        color(frame, view.text(index), key_color);
        frame.call(text_set_shadow, view.text(index), 1);
    }
    color(frame, view.text(0), name_color);
    color(frame, view.text(1), name_color);
    view.set(Screen::cursor_x, view.get(Screen::key_column) * key_width + keys_x);
    view.set(Screen::cursor_y, view.get(Screen::key_row) * key_height + keys_y);
}
