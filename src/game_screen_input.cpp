#include "game_screen.h"
#include "guest_globals.h"
#include "guest_texts.h"

#include <algorithm>

extern "C" {
void sound_effect_play(uint8_t*, recomp_context*); // channel, sample, volume, pitch: play
void ticker_follows_line(uint8_t*, recomp_context*); // ticker: whether it shows the menu's line
void text_set_small(uint8_t*, recomp_context*); // text, slot, string, cell width: set
void text_set_shadow(uint8_t*, recomp_context*); // text, shadowed
void screen_accept_line(uint8_t*, recomp_context*); // screen: accept
void keyboard_press_key(uint8_t*, recomp_context*); // screen: types the key under the cursor; whether it was the last
void menu_page_move_selection(uint8_t*, recomp_context*); // menu, down: move the selection
void menu_show_other_series(uint8_t*, recomp_context*); // menu: shows the other series
void menu_scroll_details_on(uint8_t*, recomp_context*); // menu: scrolls the details on
void menu_scroll_details_back(uint8_t*, recomp_context*); // menu: scrolls the details back
void menu_move_left(uint8_t*, recomp_context*); // menu: left, or the next car
void menu_move_right(uint8_t*, recomp_context*); // menu: right, or the previous car
void menu_repaint_car_or_repair_pak(uint8_t*, recomp_context*); // menu: Z, the next paint or the Pak notes' own action
void menu_next_page_line(uint8_t*, recomp_context*); // menu: the line it opens at
void menu_take_back_pak_question(uint8_t*, recomp_context*); // menu: takes a question of the Pak notes back
void menu_pak_read_has_finished(uint8_t*, recomp_context*); // menu: the Pak notes are finished
void menu_pak_write_has_finished(uint8_t*, recomp_context*); // menu: the Pak notes go back by themselves
void menu_go_back(uint8_t*, recomp_context*); // menu, page: goes back to it
void menu_titles_stay(uint8_t*, recomp_context*); // menu: only its lines change
void menu_accept_line(uint8_t*, recomp_context*); // menu: accepts its line; the page to open
void menu_name_new_driver(uint8_t*, recomp_context*); // menu, name: names the new career's driver
void menu_car_preview(uint8_t*, recomp_context*); // menu: its car preview
void car_preview_camera_is_moving(uint8_t*, recomp_context*); // preview: it changes its car
void career_gt1_events_offered(uint8_t*, recomp_context*); // career: a menu offers a GT1 event
void career_gt1_teams_offered(uint8_t*, recomp_context*); // career: a menu offers a GT1 team
void career_set_record_holder_name(uint8_t*, recomp_context*); // career, name: names the holder of a new record
void career_news_left(uint8_t*, recomp_context*); // career: team messages not shown yet
void career_store_beaten_records(uint8_t*, recomp_context*); // career: enters the new records
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
}

// What the buttons do on the front end's screen; menu_handle_buttons reads the pad
// and calls one of these for each button. All but Z wait for the transition to end.
namespace {
using namespace wdc::screen;

constexpr int next_sound = 0x3E, accept_sound = 0x3D, back_sound = 0x3C;
void play(const Frame& frame, int sound) { frame.call(sound_effect_play, 6, sound, 0x4000, 0x20000); }

constexpr int message_line = 138; // "next", the only line of a message

bool typing(const View& view) { return view.on(NewGame, RecordName); }

// The typed name, or the ROM's "driver" when it is empty.
gpr driver_name(const View& view, uint32_t fallback) {
    return view.flag(Screen::name) != 0 ? view.part(Screen::name) : address(fallback);
}
bool preview_moves(const View& view) {
    const gpr preview = view.frame.call(menu_car_preview, view.part(Screen::menu));
    return view.frame.call(car_preview_camera_is_moving, preview) != 0;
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
    if (view.on(SaveGame, SaveRecords, SaveReplay, SaveGhost) && (menu(menu_take_back_pak_question) || menu(menu_pak_write_has_finished))) return true;
    return view.on(LoadGame, LoadReplay, LoadGhost) && menu(menu_pak_read_has_finished);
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
    frame.call(menu_page_move_selection, view.part(Screen::menu), down);
    if (frame.call(ticker_follows_line, view.part(Screen::lower_ticker)) != 0 ||
        frame.call(ticker_follows_line, view.part(Screen::upper_ticker)) != 0)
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

// screen_accept_line(screen): A: accepts the selected line and starts the
// transition to its page. In the name entry it types a key, and goes on once
// that was the end key. A team's message gives way to the next one first.
extern "C" void screen_accept_line(uint8_t* rdram, recomp_context* ctx) {
    constexpr int first_line = 0, lines = 4;
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x30);
    const View view{rdram, frame, screen};
    const gpr menu = view.part(Screen::menu);
    if (!view.settled() || preview_moves(view)) return;

    if (view.on(NewGame)) {
        play(frame, accept_sound);
        if (frame.call(keyboard_press_key, screen) == 0) return;
        frame.call(menu_name_new_driver, menu, driver_name(view, rom_text::driver.address));
    }
    if (view.on(RecordName)) {
        play(frame, accept_sound);
        if (frame.call(keyboard_press_key, screen) == 0) return;
        frame.call(career_set_record_holder_name, globals::career, driver_name(view, rom_text::driver_2.address));
        frame.call(career_store_beaten_records, globals::career);
    }
    if (view.on(TeamMessage)) {
        const gpr page = page_lines(TeamMessage);
        if (MEM_W(first_line, page) != 0) {
            MEM_W(first_line, page) = message_line;
            MEM_W(lines, page) = 1;
        }
        if (frame.call(menu_next_page_line, menu) == 0 && int32_t(frame.call(career_news_left, globals::career)) > 0) {
            play(frame, accept_sound);
            begin(view, Reopen);
            return;
        }
    }

    const int32_t next = int32_t(frame.call(menu_accept_line, menu));
    if (next == view.get(Screen::page)) return;
    view.set(Screen::page, next);
    const int32_t depth = view.get(Screen::depth) + 1;
    view.set(Screen::depth, depth);
    MEM_W(0, view.history(depth)) = next;
    begin(view, frame.call(menu_titles_stay, menu) != 0 ? ChangeLines : ChangePage);
    if (view.get(Screen::page) == ExitPage) view.set(Screen::transition, LeaveMenu);
    if (view.on(TitlePage)) view.set(Screen::transition, EnterMenu);
}

// screen_go_back(screen): B: goes back to the last page, but past the two
// that only lead to a new career. In the name entry it deletes a character.
extern "C" void screen_go_back(uint8_t* rdram, recomp_context* ctx) {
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
        frame.call(text_set_small, view.text(1), 1, view.part(Screen::name), 0);
        frame.call(text_set_shadow, view.text(1), 1);
        return;
    }
    int32_t page;
    do {
        view.set(Screen::depth, view.get(Screen::depth) - 1);
        page = MEM_W(0, view.history(view.get(Screen::depth)));
    } while (page == ChampionshipPage || page == NewGame);
    view.set(Screen::page, page);
    view.flag(Screen::transition_frame, 0);
    frame.call(menu_go_back, menu, page);
    view.set(Screen::transition, frame.call(menu_titles_stay, menu) != 0 ? ChangeLines : ChangePage);
}

// screen_scroll_details_back(screen): C up: scrolls the details back.
extern "C" void screen_scroll_details_back(uint8_t* rdram, recomp_context* ctx) {
    call_menu(rdram, ctx, menu_scroll_details_back);
}

// screen_scroll_details_on(screen): C down: scrolls the details on.
extern "C" void screen_scroll_details_on(uint8_t* rdram, recomp_context* ctx) {
    call_menu(rdram, ctx, menu_scroll_details_on);
}

// screen_move_left(screen): left: another car or another value of the line.
extern "C" void screen_move_left(uint8_t* rdram, recomp_context* ctx) {
    call_menu(rdram, ctx, menu_move_left);
}

// screen_move_right(screen): right: another car or another value of the line.
extern "C" void screen_move_right(uint8_t* rdram, recomp_context* ctx) {
    call_menu(rdram, ctx, menu_move_right);
}

// screen_press_start(screen): Start: opens the main page from the title, and in
// the name entry presses the end key. Elsewhere it only prints the history.
extern "C" void screen_press_start(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    const View view{rdram, frame, screen};
    for (int32_t i = 0; i <= view.get(Screen::depth); ++i)
        frame.call(sdk_rmonPrintf_empty, rom_text::number_format_24, int32_t(MEM_W(0, view.history(i)))); // "%d\n"
    if (view.on(TitlePage)) frame.call(screen_accept_line, screen);
    if (typing(view)) {
        view.set(Screen::key_column, last_key);
        view.set(Screen::key_row, last_key);
        frame.call(screen_accept_line, screen);
    }
}

// screen_press_z(screen): Z: another paint, or the action of a Pak page. It
// does not wait for the transition.
extern "C" void screen_press_z(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(menu_repaint_car_or_repair_pak, ADD32(screen, Screen::menu));
}

// screen_change_series(screen): R: changes the series, once the career has it: of
// the career on its own pages, and of the listed teams where a car is chosen.
extern "C" void screen_change_series(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    const View view{rdram, frame, screen};
    const gpr menu = view.part(Screen::menu);
    if (!view.settled()) return;
    if (view.on(CareerHub, TeamList, EventList)) {
        if (frame.call(career_gt1_events_offered, globals::career) == 0) return;
        globals::career_series(rdram) = globals::career_series(rdram) == 0;
        frame.call(menu_show_other_series, menu);
        view.set(Screen::transition, ChangePage);
    } else if (view.on(FirstVersusCar, SecondVersusCar, QuickCar, AttackCar, ArcadeCar)) {
        if (frame.call(career_gt1_teams_offered, globals::career) == 0) return;
        frame.call(menu_show_other_series, menu);
        view.set(Screen::transition, Reopen);
    }
}

// screen_move_down(screen): down: selects the next line, or moves the cursor
// of the name entry.
extern "C" void screen_move_down(uint8_t* rdram, recomp_context* ctx) {
    move_line(rdram, ctx, true);
}

// screen_move_up(screen): up: selects the previous line, or moves the
// cursor of the name entry.
extern "C" void screen_move_up(uint8_t* rdram, recomp_context* ctx) {
    move_line(rdram, ctx, false);
}

// screen_name_cursor_left(screen): left on the pad or stick: moves the name cursor.
extern "C" void screen_name_cursor_left(uint8_t* rdram, recomp_context* ctx) {
    move_across(rdram, ctx, -1);
}

// screen_name_cursor_right(screen): right on the pad or stick: moves the name cursor.
extern "C" void screen_name_cursor_right(uint8_t* rdram, recomp_context* ctx) {
    move_across(rdram, ctx, 1);
}

// screen_menu(screen): its menu.
extern "C" void screen_menu(uint8_t*, recomp_context* ctx) {
    ctx->r2 = ADD32(ctx->r4, Screen::menu);
}
