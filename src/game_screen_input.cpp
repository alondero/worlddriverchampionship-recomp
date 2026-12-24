#include "game_screen.h"

#include <algorithm>

extern "C" {
void func_80044504(uint8_t*, recomp_context*); // channel, sample, volume, pitch: play
void func_8004F654(uint8_t*, recomp_context*); // ticker: whether it shows the menu's line
void func_80050BDC(uint8_t*, recomp_context*); // text, slot, string, cell width: set
void func_80051010(uint8_t*, recomp_context*); // text, shadowed
void func_800526F4(uint8_t*, recomp_context*); // screen: accept
void func_80056248(uint8_t*, recomp_context*); // screen: types the key under the cursor; whether it was the last
void func_8005821C(uint8_t*, recomp_context*); // menu, down: move the selection
void func_80058650(uint8_t*, recomp_context*); // menu: shows the other series
void func_80058774(uint8_t*, recomp_context*); // menu: scrolls the details on
void func_80058798(uint8_t*, recomp_context*); // menu: scrolls the details back
void func_800587BC(uint8_t*, recomp_context*); // menu: left, or the next car
void func_800588CC(uint8_t*, recomp_context*); // menu: right, or the previous car
void func_800589DC(uint8_t*, recomp_context*); // menu: Z, the next paint or the Pak notes' own action
void func_80058B08(uint8_t*, recomp_context*); // menu: the line it opens at
void func_80058B40(uint8_t*, recomp_context*); // menu: takes a question of the Pak notes back
void func_80058B64(uint8_t*, recomp_context*); // menu: the Pak notes are finished
void func_80058B88(uint8_t*, recomp_context*); // menu: the Pak notes go back by themselves
void func_80058BAC(uint8_t*, recomp_context*); // menu, page: goes back to it
void func_80058F9C(uint8_t*, recomp_context*); // menu: only its lines change
void func_80058FA8(uint8_t*, recomp_context*); // menu: accepts its line; the page to open
void func_80059890(uint8_t*, recomp_context*); // menu, name: names the new career's driver
void func_800598E8(uint8_t*, recomp_context*); // menu: its car preview
void func_8005BFC4(uint8_t*, recomp_context*); // preview: it changes its car
void func_800664F4(uint8_t*, recomp_context*); // career: a menu offers a GT1 event
void func_80066558(uint8_t*, recomp_context*); // career: a menu offers a GT1 team
void func_800665E8(uint8_t*, recomp_context*); // career, name: names the holder of a new record
void func_80066914(uint8_t*, recomp_context*); // career: team messages not shown yet
void func_80067830(uint8_t*, recomp_context*); // career: enters the new records
void func_8006F63C(uint8_t*, recomp_context*); // format, ...: debug print
}

// What the buttons do on the front end's screen; func_8004E19C reads the pad
// and calls one of these for each button. All but Z wait for the transition to end.
namespace {
using namespace wdc::screen;

constexpr int next_sound = 0x3E, accept_sound = 0x3D, back_sound = 0x3C;
void play(const Frame& frame, int sound) { frame.call(func_80044504, 6, sound, 0x4000, 0x20000); }

constexpr int message_line = 138; // "next", the only line of a message

bool typing(const View& view) { return view.on(NewGame, RecordName); }

// The typed name, or the ROM's "driver" when it is empty.
gpr driver_name(const View& view, uint32_t fallback) {
    return view.flag(Screen::name) != 0 ? view.part(Screen::name) : address(fallback);
}
bool preview_moves(const View& view) {
    const gpr preview = view.frame.call(func_800598E8, view.part(Screen::menu));
    return view.frame.call(func_8005BFC4, preview) != 0;
}
void begin(const View& view, Transition transition) {
    view.set(Screen::transition, transition);
    view.flag(Screen::transition_frame, 0);
}

// Pages that B does not leave: they are where a sequence starts, or a Pak
// screen is busy or asks something.
bool keeps_page(const View& view) {
    const auto menu = [&](recomp_func_t* question) {
        return view.frame.call(question, view.part(Screen::menu)) != 0;
    };
    if (view.on(CareerHub, MainPage, EventPage, TeamMessage, VersusPage, EventWon)) return true;
    if (view.on(SaveGame, SaveRecords, SaveReplay, SaveGhost) && (menu(func_80058B40) || menu(func_80058B88))) return true;
    return view.on(LoadGame, LoadReplay, LoadGhost) && menu(func_80058B64);
}

void call_menu(uint8_t* rdram, recomp_context* ctx, recomp_func_t* action) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(Screen::transition, screen) == Settled) frame.call(action, ADD32(screen, Screen::menu));
}

// Moves the cursor of the name entry by one key. The keyboard wraps round.
void move_cursor(const View& view, int field, int by) {
    constexpr int keys = last_key + 1;
    play(view.frame, next_sound);
    const int32_t moved = view.get(field) + by;
    view.set(field, (by < 0 ? moved + keys : moved) % keys);
    view.set(Screen::transition, MoveCursor);
}
void move_line(uint8_t* rdram, recomp_context* ctx, bool down) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const View view{rdram, frame, screen};
    if (!view.settled()) return;
    if (typing(view)) {
        move_cursor(view, Screen::next_row, down ? 1 : -1);
        return;
    }
    frame.call(func_8005821C, view.part(Screen::menu), down);
    if (frame.call(func_8004F654, view.part(Screen::lower_ticker)) != 0 ||
        frame.call(func_8004F654, view.part(Screen::upper_ticker)) != 0)
        view.set(Screen::transition, MoveLine);
    view.flag(Screen::transition_frame, 0);
}
void move_across(uint8_t* rdram, recomp_context* ctx, int by) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const View view{rdram, frame, screen};
    if (view.settled() && typing(view)) move_cursor(view, Screen::next_column, by);
}
}

// USA func_800526F4(screen): A: accepts the selected line and starts the
// transition to its page. In the name entry it types a key, and goes on once
// that was the end key. A team's message gives way to the next one first.
extern "C" void func_800526F4(uint8_t* rdram, recomp_context* ctx) {
    constexpr int first_line = 0, lines = 4;
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x30);
    const View view{rdram, frame, screen};
    const gpr menu = view.part(Screen::menu);
    if (!view.settled() || preview_moves(view)) return;

    if (view.on(NewGame)) {
        play(frame, accept_sound);
        if (frame.call(func_80056248, screen) == 0) return;
        frame.call(func_80059890, menu, driver_name(view, 0x8009E0F8));
    }
    if (view.on(RecordName)) {
        play(frame, accept_sound);
        if (frame.call(func_80056248, screen) == 0) return;
        frame.call(func_800665E8, career, driver_name(view, 0x8009E100));
        frame.call(func_80067830, career);
    }
    if (view.on(TeamMessage)) {
        const gpr page = page_lines(TeamMessage);
        if (MEM_W(first_line, page) != 0) {
            MEM_W(first_line, page) = message_line;
            MEM_W(lines, page) = 1;
        }
        if (frame.call(func_80058B08, menu) == 0 && int32_t(frame.call(func_80066914, career)) > 0) {
            play(frame, accept_sound);
            begin(view, Reopen);
            return;
        }
    }

    const int32_t next = int32_t(frame.call(func_80058FA8, menu));
    if (next == view.get(Screen::page)) return;
    view.set(Screen::page, next);
    const int32_t depth = view.get(Screen::depth) + 1;
    view.set(Screen::depth, depth);
    MEM_W(0, view.history(depth)) = next;
    begin(view, frame.call(func_80058F9C, menu) != 0 ? ChangeLines : ChangePage);
    if (view.get(Screen::page) == ExitPage) view.set(Screen::transition, LeaveMenu);
    if (view.on(TitlePage)) view.set(Screen::transition, EnterMenu);
}

// USA func_80052914(screen): B: goes back to the last page, but past the two
// that only lead to a new career. In the name entry it deletes a character.
extern "C" void func_80052914(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x30);
    const View view{rdram, frame, screen};
    const gpr menu = view.part(Screen::menu);
    if (!view.settled() || preview_moves(view) || keeps_page(view)) return;

    if (typing(view)) {
        uint8_t length = 0;
        while (view.flag(Screen::name + length) != 0) ++length;
        if (length == 0) return;
        play(frame, back_sound);
        view.flag(Screen::name + length - 1, 0);
        frame.call(func_80050BDC, view.text(1), 1, view.part(Screen::name), 0);
        frame.call(func_80051010, view.text(1), 1);
        return;
    }
    int32_t page;
    do {
        view.set(Screen::depth, view.get(Screen::depth) - 1);
        page = MEM_W(0, view.history(view.get(Screen::depth)));
    } while (page == ChampionshipPage || page == NewGame);
    view.set(Screen::page, page);
    view.flag(Screen::transition_frame, 0);
    frame.call(func_80058BAC, menu, page);
    view.set(Screen::transition, frame.call(func_80058F9C, menu) != 0 ? ChangeLines : ChangePage);
}

// USA func_80052B24(screen): C up: scrolls the details back.
extern "C" void func_80052B24(uint8_t* rdram, recomp_context* ctx) {
    call_menu(rdram, ctx, func_80058798);
}

// USA func_80052B54(screen): C down: scrolls the details on.
extern "C" void func_80052B54(uint8_t* rdram, recomp_context* ctx) {
    call_menu(rdram, ctx, func_80058774);
}

// USA func_80052B84(screen): left: another car or another value of the line.
extern "C" void func_80052B84(uint8_t* rdram, recomp_context* ctx) {
    call_menu(rdram, ctx, func_800587BC);
}

// USA func_80052BB4(screen): right: another car or another value of the line.
extern "C" void func_80052BB4(uint8_t* rdram, recomp_context* ctx) {
    call_menu(rdram, ctx, func_800588CC);
}

// USA func_80052BE4(screen): Start: opens the main page from the title, and in
// the name entry presses the end key. Elsewhere it only prints the history.
extern "C" void func_80052BE4(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    const View view{rdram, frame, screen};
    for (int32_t i = 0; i <= view.get(Screen::depth); ++i)
        frame.call(func_8006F63C, address(0x8009E108), int32_t(MEM_W(0, view.history(i)))); // "%d\n"
    if (view.on(TitlePage)) frame.call(func_800526F4, screen);
    if (typing(view)) {
        view.set(Screen::key_column, last_key);
        view.set(Screen::key_row, last_key);
        frame.call(func_800526F4, screen);
    }
}

// USA func_80052CA0(screen): Z: another paint, or the action of a Pak page. It
// does not wait for the transition.
extern "C" void func_80052CA0(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_800589DC, ADD32(screen, Screen::menu));
}

// USA func_80052CC4(screen): R: changes the series, once the career has it: of
// the career on its own pages, and of the listed teams where a car is chosen.
extern "C" void func_80052CC4(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    const View view{rdram, frame, screen};
    const gpr menu = view.part(Screen::menu);
    if (!view.settled()) return;
    if (view.on(CareerHub, TeamList, EventList)) {
        if (frame.call(func_800664F4, career) == 0) return;
        MEM_W(0, series) = MEM_W(0, series) == 0;
        frame.call(func_80058650, menu);
        view.set(Screen::transition, ChangePage);
    } else if (view.on(FirstVersusCar, SecondVersusCar, QuickCar, AttackCar, ArcadeCar)) {
        if (frame.call(func_80066558, career) == 0) return;
        frame.call(func_80058650, menu);
        view.set(Screen::transition, Reopen);
    }
}

// USA func_80052D84(screen): down: selects the next line, or moves the cursor
// of the name entry.
extern "C" void func_80052D84(uint8_t* rdram, recomp_context* ctx) {
    move_line(rdram, ctx, true);
}

// USA func_80052E3C(screen): up: selects the previous line, or moves the
// cursor of the name entry.
extern "C" void func_80052E3C(uint8_t* rdram, recomp_context* ctx) {
    move_line(rdram, ctx, false);
}

// USA func_80052EF8(screen): left on the pad or stick: moves the name cursor.
extern "C" void func_80052EF8(uint8_t* rdram, recomp_context* ctx) {
    move_across(rdram, ctx, -1);
}

// USA func_80052F7C(screen): right on the pad or stick: moves the name cursor.
extern "C" void func_80052F7C(uint8_t* rdram, recomp_context* ctx) {
    move_across(rdram, ctx, 1);
}

// USA func_80052FFC(screen): its menu.
extern "C" void func_80052FFC(uint8_t*, recomp_context* ctx) {
    ctx->r2 = ADD32(ctx->r4, Screen::menu);
}
