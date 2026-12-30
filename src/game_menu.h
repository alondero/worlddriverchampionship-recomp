#pragma once
#include "game_cheats.h"
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_memory.h"

extern "C" {
void text_pixel_width(uint8_t*, recomp_context*); // text: width
void text_set_color(uint8_t*, recomp_context*); // text, red, green, blue
void career_car_is_available(uint8_t*, recomp_context*); // car: available
void career_car_companion_flag(uint8_t*, recomp_context*); // car: companion flag
void career_team_is_available(uint8_t*, recomp_context*); // team: available
void career_team_class(uint8_t*, recomp_context*); // team: class, its number of cars
void career_track_is_available(uint8_t*, recomp_context*); // track: available
void career_event_is_available(uint8_t*, recomp_context*); // event: available
void career_restarts_left(uint8_t*, recomp_context*); // career: restart credits
void career_ending_flag(uint8_t*, recomp_context*); // career: ending flag
}

// Shared by the recovered menu drawers and handlers. The menu lives at
// menu_screen in runtime-owned, word-swapped RDRAM and belongs to the game thread.
namespace wdc::menu {
using guest::address;
using guest::Frame;

inline constexpr int gt1_teams = 7;                      // the first of the eight GT1 teams; GT2 has teams 0 to 6

struct Menu {
    // Images. A label has a bar and a right end, in three looks.
    static constexpr int plain_bar = 0x00, plain_end = 0x20, selected_bar = 0x40, selected_end = 0x60;
    static constexpr int disabled_bar = 0x80, disabled_end = 0xA0, flash = 0xC0, lock = 0xE0;
    static constexpr int preview = 0x100, notes = 0x2E4, details = 0x7C0, tracks = 0xFA0;
    static constexpr int labels = 0x1560, most_labels = 10; // text objects
    static constexpr int enabled = 0x1790;   // u8 for each label
    static constexpr int flash_age = 0x179C; // updates since the selected bar began to flash
    static constexpr int selected = 0x17A0, remembered = 0x17A4, count = 0x17A8;
    static constexpr int lines_only = 0x17AC; // u8: the next page keeps the titles
    static constexpr int restore = 0x17AD;   // u8: start at `remembered`
    static constexpr int flashing = 0x17AE;  // u8: the selected bar flashes
    static constexpr int width = 0x17B0;     // of the widest label
    static constexpr int indents = 0x17B4;   // s32[10]: pixels each label is moved
    static constexpr int first_moving = 0x17DC, end_moving = 0x17E0; // labels that move one by one
    static constexpr int transition = 0x17E4, transition_step = 0x17E8; // how the labels move, src/game_menu_labels.cpp
    static constexpr int pak_busy = 0x17EC;  // u8: a page still loads from the Controller Pak
    static constexpr int gt2 = 0x17ED;       // u8: Quick Race pages list the GT2 teams
    static constexpr int track = 0x17F0, next_page = 0x17F4, last_page = 0x17F8;
    static constexpr int new_team = 0x17FC;  // u8: a signed driver chose another team
    static constexpr int bytes = 0x1800, label_bytes = 0x38;
};

// The lines of a page, a record of menu_label_table: a range of menu_page_entries.
struct PageLines {
    static constexpr int first = 0x0, count = 0x4;
    static constexpr int bytes = 8;
};
// A line of a page, a record of menu_page_entries.
struct PageEntry {
    static constexpr int page = 0x0;         // where it leads
    static constexpr int lines_only = 0x4;   // u8: the titles stay
    static constexpr int text = 0x8;         // string
    static constexpr int bytes = 12;
};
inline gpr page_lines(int page) { return ADD32(globals::menu_label_table, page * PageLines::bytes); }
inline void set_page_lines(uint8_t* rdram, int page, int first, int lines) {
    MEM_W(PageLines::first, page_lines(page)) = first;
    MEM_W(PageLines::count, page_lines(page)) = lines;
}

// A picture with one word of the page's title, src/game_menu_band.cpp and
// src/game_menu_band_art.cpp. The screen has two.
struct TitleBand {
    static constexpr int sprite = 0x00, text = 0x20; // the text is the name beside the arrow
    static constexpr int y = 0x58;
    static constexpr int unknown_5C = 0x5C, unknown_5D = 0x5D; // u8, cleared with a new picture; no reader known
    static constexpr int step = 0x60;        // Step
    static constexpr int gray = 0x64, scale = 0x68; // 0 to 255: added to the picture, its brightness
    static constexpr int shown_picture = 0x6C;   // no reader known
    static constexpr int next_picture = 0x70;    // index in menu_pictures
    static constexpr int lower = 0x74;       // it is the band at the bottom, which has no arrow
    static constexpr int shown_series = 0x78;
    static constexpr int bytes = 0x7C;
    enum Step : int32_t { Flash, Darken, FadeIn, Done }; // of a change to another picture
};
// A line across the screen in the colours of the series, src/game_menu_band.cpp.
struct SeparatorBar {
    static constexpr int series = 0x00, y = 0x04;
    static constexpr int unknown_8 = 0x08, unknown_9 = 0x09; // u8, cleared by its setup; no reader known
    static constexpr int sprite = 0x10;
    static constexpr int bytes = 0x30;
};
// A text that runs across the screen, src/game_menu_ticker.cpp.
struct Ticker {
    static constexpr int speed = 0x0;        // pixels for each update
    static constexpr int copies = 0x4, drawn = 0x8; // how many fill the window, how many to draw
    static constexpr int offset = 0xC;       // pixels moved, from minus the text's width to 0
    static constexpr int slide = 0x10;       // Slide
    static constexpr int y = 0x14, resting_y = 0x18;
    static constexpr int direction = 0x1C;   // 0 runs to the left, 1 to the right
    static constexpr int style = 0x20;       // Style, not 0: on a backing
    static constexpr int text = 0x24;
    static constexpr int names = 0x5C, name_bytes = 20, name_count = 10; // strings, one for each line of the page
    static constexpr int next_name = 0x124;
    static constexpr int follows = 0x128;    // u8: it names the selected line
    static constexpr int stripe = 0x12C;     // image, a slanted stripe over the end of every copy
    static constexpr int bytes = 0x150;
};

// A team's pictures in team_art: cartridge addresses of packed files, u32.
struct TeamArt {
    static constexpr int helmet = 0x0, logo = 0x4, flag = 0x8, portrait = 0xC;
    static constexpr int bytes = 0x10;
};

struct Color { int red, green, blue; };
inline constexpr Color light{0x8F, 0xB2, 0xCC}, dim{0x24, 0x44, 0x62};
inline void color(const Frame& frame, gpr text, Color value) {
    frame.call(text_set_color, text, value.red, value.green, value.blue);
}

inline gpr label(gpr menu, int32_t index) {
    return ADD32(menu, Menu::labels + uint32_t(index) * Menu::label_bytes);
}
// Greys a label and makes the selection skip it.
inline void disable(uint8_t* rdram, const Frame& frame, gpr menu, int32_t index) {
    MEM_B(Menu::enabled + index, menu) = 0;
    color(frame, label(menu, index), dim);
}
// Keeps the widest label's width; the list adds its margin at the end. The
// ROM measures a wider label twice, and the comparison test checks its calls.
inline void widen(uint8_t* rdram, const Frame& frame, gpr menu, gpr text) {
    const auto width = [&] { return int32_t(frame.call(text_pixel_width, text)); };
    if (const int32_t needed = width(); int32_t(MEM_W(Menu::width, menu)) < needed) MEM_W(Menu::width, menu) = width();
}
inline void add_margin(uint8_t* rdram, gpr menu) { MEM_W(Menu::width, menu) = MEM_W(Menu::width, menu) + 0xF; }

// What a menu offers: the career's own value, or more with a session cheat.
// Saving and progression call the accessors directly and see only the former.
inline bool offers_car(uint8_t* rdram, const Frame& frame, gpr car) {
    return cheats::car_available(rdram, car, frame.call(career_car_is_available, car)) != 0;
}
inline bool offers_drive(uint8_t* rdram, const Frame& frame, gpr car) {
    return cheats::car_available(rdram, car, frame.call(career_car_companion_flag, car)) != 0;
}
inline bool offers_team(uint8_t* rdram, const Frame& frame, gpr team) {
    return cheats::team_available(rdram, team, frame.call(career_team_is_available, team)) != 0;
}
inline int32_t team_cars(uint8_t* rdram, const Frame& frame, gpr team) {
    return int32_t(cheats::team_class(rdram, team, frame.call(career_team_class, team)));
}
inline bool offers_track(uint8_t* rdram, const Frame& frame, gpr track) {
    return cheats::track_available(rdram, track, frame.call(career_track_is_available, track)) != 0;
}
inline bool offers_event(uint8_t* rdram, const Frame& frame, gpr event) {
    return cheats::event_available(rdram, event, frame.call(career_event_is_available, event)) != 0;
}
}
