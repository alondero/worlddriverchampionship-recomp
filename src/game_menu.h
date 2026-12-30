#pragma once
#include "game_cheats.h"
#include "guest_call.h"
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
// 80092EE8 in runtime-owned, word-swapped RDRAM and belongs to the game thread.
namespace wdc::menu {
using guest::address;
using guest::Frame;

inline constexpr gpr career = address(0x80097D00);
inline constexpr gpr current_page = address(0x80099828); // s32
inline constexpr gpr series = address(0x80099AF0);       // s32: 1 is GT2, otherwise GT1
inline constexpr gpr selected_team = address(0x800DF92C), selected_car = address(0x800DF930); // records
inline constexpr gpr race_config = address(0x80092360);
inline constexpr int race_kind = 0x84;                   // in race_config
inline constexpr gpr string_table = address(0x80098E40); // per page: s32 first label, s32 label count
inline constexpr int gt1_teams = 7;                      // the first of the eight GT1 teams; GT2 has teams 0 to 6

struct Menu {
    static constexpr int title = 0, title_shade = 0x20, bar = 0x80, bar_shade = 0xA0, lock = 0xE0;
    static constexpr int preview = 0x100, notes = 0x2E4, details = 0x7C0, tracks = 0xFA0;
    static constexpr int labels = 0x1560;    // text objects
    static constexpr int enabled = 0x1790;   // u8 for each label
    static constexpr int selected = 0x17A0, remembered = 0x17A4, count = 0x17A8;
    static constexpr int restore = 0x17AD;   // u8: start at `remembered`
    static constexpr int width = 0x17B0, transition = 0x17E4;
    static constexpr int gt2 = 0x17ED;       // u8: Quick Race pages list the GT2 teams
    static constexpr int track = 0x17F0, next_page = 0x17F4, last_page = 0x17F8;
    static constexpr int new_team = 0x17FC;  // u8: a signed driver chose another team
    static constexpr int bytes = 0x1800, label_bytes = 0x38;
};

// The text lines of a page: s32 first string, s32 number of lines.
inline gpr page_lines(int page) { return ADD32(string_table, page * 8); }
inline void set_page_lines(uint8_t* rdram, int page, int first, int lines) {
    MEM_W(0, page_lines(page)) = first;
    MEM_W(4, page_lines(page)) = lines;
}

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
