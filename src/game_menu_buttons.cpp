#include "game_screen.h"
#include "race_timebase.h"

extern "C" {
void func_800032B0(uint8_t*, recomp_context*); // pad, actions: hides them until they are released
void func_8000351C(uint8_t*, recomp_context*); // pad: the stick acts as the D-Pad
void func_800526F4(uint8_t*, recomp_context*); // screen: accept
void func_80052914(uint8_t*, recomp_context*); // screen: back
void func_80052B24(uint8_t*, recomp_context*); // screen: scroll the details back
void func_80052B54(uint8_t*, recomp_context*); // screen: scroll the details on
void func_80052B84(uint8_t*, recomp_context*); // screen: another car or value, to the left
void func_80052BB4(uint8_t*, recomp_context*); // screen: another car or value, to the right
void func_80052BE4(uint8_t*, recomp_context*); // screen: Start
void func_80052CA0(uint8_t*, recomp_context*); // screen: another paint, or a Pak page's action
void func_80052CC4(uint8_t*, recomp_context*); // screen: the other series
void func_80052D84(uint8_t*, recomp_context*); // screen: next line, or the name cursor down
void func_80052E3C(uint8_t*, recomp_context*); // screen: previous line, or the name cursor up
void func_80052EF8(uint8_t*, recomp_context*); // screen: the name cursor to the left
void func_80052F7C(uint8_t*, recomp_context*); // screen: the name cursor to the right
void func_800692A0(uint8_t*, recomp_context*); // career: mirrors the next quick race
}

// The buttons of the menus, once for each input sample on the game thread.
// Every press counts once. What each does is in src/game_screen_input.cpp.
namespace {
using namespace wdc::screen;

constexpr gpr screen = address(0x80092EE8);
constexpr gpr first_pad = address(wdc::timebase::current_snapshot),
    second_pad = address(wdc::timebase::current_snapshot + wdc::timebase::record_bytes); // u32 actions first
constexpr gpr menu_button_seen = address(0x8007ED78); // s32, no reader known
enum Action : int32_t {
    Right = 0x1, Down = 0x2, Left = 0x4, Up = 0x8, ButtonA = 0x10, ButtonB = 0x20, CUp = 0x100, CRight = 0x200,
    CDown = 0x400, CLeft = 0x800, ButtonR = 0x2000, Start = 0x4000, ButtonZ = 0x8000,
};

struct Pad {
    uint8_t* rdram;
    const Frame& frame;
    gpr pad;

    bool held(int32_t actions) const { return (MEM_W(0, pad) & actions) != 0; }
    bool press(int32_t action) const {
        if (!held(action)) return false;
        frame.call(func_800032B0, pad, action);
        return true;
    }
    void on(int32_t action, recomp_func_t* handler) const {
        if (press(action)) frame.call(handler, screen);
    }
    // Left and right do not count on a diagonal, so the lines still move.
    void sideways(int32_t action, recomp_func_t* move_cursor, recomp_func_t* change) const {
        if (held(Up | Down) || !press(action)) return;
        if (move_cursor != nullptr) frame.call(move_cursor, screen);
        frame.call(change, screen);
    }
};
}

// USA func_8004E19C(): reads the pads for the menus. The first player's works
// on every page but the second player's car choice. The second player's works
// there and on the other versus pages, without Start and the name cursor. Z
// on a track list accepts the line and mirrors the track.
extern "C" void func_8004E19C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const auto page_is = [&](auto... pages) { return ((MEM_W(0, current_page) == pages) || ...); };
    MEM_W(0, menu_button_seen) = 0;
    frame.call(func_8000351C, first_pad);
    if (!page_is(SecondVersusCar)) {
        const Pad pad{rdram, frame, first_pad};
        pad.on(ButtonR, func_80052CC4);
        pad.on(CDown, func_80052B54);
        pad.on(CUp, func_80052B24);
        pad.on(CLeft, func_80052B84);
        pad.on(CRight, func_80052BB4);
        pad.sideways(Left, func_80052EF8, func_80052B84);
        pad.sideways(Right, func_80052F7C, func_80052BB4);
        pad.on(Down, func_80052D84);
        pad.on(Up, func_80052E3C);
        pad.on(Start, func_80052BE4);
        if (pad.press(ButtonZ)) {
            const bool mirrors = page_is(VersusTrack, AttackTrack, ArcadeTrack, PracticeTrack);
            if (mirrors) frame.call(func_800692A0, career);
            frame.call(mirrors ? func_800526F4 : func_80052CA0, screen);
        }
        pad.on(ButtonA, func_800526F4);
        pad.on(ButtonB, func_80052914);
    }
    if (!page_is(SecondVersusCar, VersusPage, VersusTrack, VersusOptions)) return;
    frame.call(func_8000351C, second_pad);
    const Pad pad{rdram, frame, second_pad};
    pad.on(CLeft, func_80052B84);
    pad.on(ButtonR, func_80052CC4);
    pad.on(CRight, func_80052BB4);
    pad.on(CDown, func_80052B54);
    pad.on(CUp, func_80052B24);
    pad.sideways(Left, nullptr, func_80052B84);
    pad.sideways(Right, nullptr, func_80052BB4);
    pad.on(Down, func_80052D84);
    pad.on(Up, func_80052E3C);
    pad.on(ButtonZ, func_80052CA0);
    pad.on(ButtonA, func_800526F4);
    pad.on(ButtonB, func_80052914);
}
