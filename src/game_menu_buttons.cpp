#include "game_screen.h"
#include "race_timebase.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "ports.h"

extern "C" {
void input_hide_held_actions(uint8_t*, recomp_context*); // pad, actions: hides them until they are released
void stick_as_dpad(uint8_t*, recomp_context*); // pad: the stick acts as the D-Pad
void screen_accept_line(uint8_t*, recomp_context*); // screen: accept
void screen_go_back(uint8_t*, recomp_context*); // screen: back
void screen_scroll_details_back(uint8_t*, recomp_context*); // screen: scroll the details back
void screen_scroll_details_on(uint8_t*, recomp_context*); // screen: scroll the details on
void screen_move_left(uint8_t*, recomp_context*); // screen: another car or value, to the left
void screen_move_right(uint8_t*, recomp_context*); // screen: another car or value, to the right
void screen_press_start(uint8_t*, recomp_context*); // screen: Start
void screen_press_z(uint8_t*, recomp_context*); // screen: another paint, or a Pak page's action
void screen_change_series(uint8_t*, recomp_context*); // screen: the other series
void screen_move_down(uint8_t*, recomp_context*); // screen: next line, or the name cursor down
void screen_move_up(uint8_t*, recomp_context*); // screen: previous line, or the name cursor up
void screen_name_cursor_left(uint8_t*, recomp_context*); // screen: the name cursor to the left
void screen_name_cursor_right(uint8_t*, recomp_context*); // screen: the name cursor to the right
void career_mirror_next_quick_race(uint8_t*, recomp_context*); // career: mirrors the next quick race
}

// The buttons of the menus, once for each input sample on the game thread.
// Every press counts once. What each does is in src/game_screen_input.cpp.
namespace {
using namespace wdc::screen;

constexpr gpr second_pad = address(globals::current_snapshot.address + wdc::timebase::record_bytes);
enum Action : int32_t {
    Right = 0x1, Down = 0x2, Left = 0x4, Up = 0x8, ButtonA = 0x10, ButtonB = 0x20, CUp = 0x100, CRight = 0x200,
    CDown = 0x400, CLeft = 0x800, ButtonR = 0x2000, Start = 0x4000, ButtonZ = 0x8000,
};

struct Pad {
    uint8_t* rdram;
    const Frame& frame;
    gpr pad;

    bool held(int32_t actions) const { return (MEM_W(layout::PadRecord::actions, pad) & actions) != 0; }
    bool press(int32_t action) const {
        if (!held(action)) return false;
        frame.call(input_hide_held_actions, pad, action);
        return true;
    }
    void on(int32_t action, recomp_func_t* handler) const {
        if (press(action)) frame.call(handler, globals::menu_screen);
    }
    // Left and right do not count on a diagonal, so the lines still move.
    void sideways(int32_t action, recomp_func_t* move_cursor, recomp_func_t* change) const {
        if (held(Up | Down) || !press(action)) return;
        if (move_cursor != nullptr) frame.call(move_cursor, globals::menu_screen);
        frame.call(change, globals::menu_screen);
    }
};
}

// menu_handle_buttons(): reads the pads for the menus. The first player's works
// on every page but the second player's car choice. The second player's works
// there and on the other versus pages, without Start and the name cursor. Z
// on a track list accepts the line and mirrors the track.
extern "C" void menu_handle_buttons(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const auto page_is = [&](auto... pages) { return ((globals::menu_page(rdram) == pages) || ...); };
    globals::menu_button_seen(rdram) = 0;
    // Each player chooses their own car. On every other page all devices work as the first pad.
    wdc::ports::seat(page_is(SecondVersusCar) ? 2 : 1, true);
    frame.call(stick_as_dpad, globals::current_snapshot);
    if (!page_is(SecondVersusCar)) {
        const Pad pad{rdram, frame, globals::current_snapshot};
        pad.on(ButtonR, screen_change_series);
        pad.on(CDown, screen_scroll_details_on);
        pad.on(CUp, screen_scroll_details_back);
        pad.on(CLeft, screen_move_left);
        pad.on(CRight, screen_move_right);
        pad.sideways(Left, screen_name_cursor_left, screen_move_left);
        pad.sideways(Right, screen_name_cursor_right, screen_move_right);
        pad.on(Down, screen_move_down);
        pad.on(Up, screen_move_up);
        pad.on(Start, screen_press_start);
        if (pad.press(ButtonZ)) {
            const bool mirrors = page_is(VersusTrack, AttackTrack, ArcadeTrack, PracticeTrack);
            if (mirrors) frame.call(career_mirror_next_quick_race, globals::career);
            frame.call(mirrors ? screen_accept_line : screen_press_z, globals::menu_screen);
        }
        pad.on(ButtonA, screen_accept_line);
        pad.on(ButtonB, screen_go_back);
    }
    if (!page_is(SecondVersusCar, VersusPage, VersusTrack, VersusOptions)) return;
    frame.call(stick_as_dpad, second_pad);
    const Pad pad{rdram, frame, second_pad};
    pad.on(CLeft, screen_move_left);
    pad.on(ButtonR, screen_change_series);
    pad.on(CRight, screen_move_right);
    pad.on(CDown, screen_scroll_details_on);
    pad.on(CUp, screen_scroll_details_back);
    pad.sideways(Left, nullptr, screen_move_left);
    pad.sideways(Right, nullptr, screen_move_right);
    pad.on(Down, screen_move_down);
    pad.on(Up, screen_move_up);
    pad.on(ButtonZ, screen_press_z);
    pad.on(ButtonA, screen_accept_line);
    pad.on(ButtonB, screen_go_back);
}
