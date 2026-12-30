#include "game_screen.h"

extern "C" {
void music_request_song(uint8_t*, recomp_context*); // song: load, then play
void ticker_follows_line(uint8_t*, recomp_context*); // ticker: whether it names the selected line
void ticker_change_to_line(uint8_t*, recomp_context*); // ticker, index: change to the name of a line
void ticker_slide_out(uint8_t*, recomp_context*); // ticker: slide out
void ticker_slide_in(uint8_t*, recomp_context*); // ticker: slide in
void title_band_start_change(uint8_t*, recomp_context*); // title band, at once: change to its next picture
void separator_bar_recolor(uint8_t*, recomp_context*); // separator bar: take the colours of the series
void text_set_small(uint8_t*, recomp_context*); // text, slot, string, cell width: set
void text_set_shadow(uint8_t*, recomp_context*); // text, shadowed
void screen_open_page(uint8_t*, recomp_context*); // screen: open its page
void screen_transition_to_title(uint8_t*, recomp_context*); // screen: step of EnterTitle
void screen_transition_into_menus(uint8_t*, recomp_context*); // screen: step of EnterMenu
void screen_transition_out_of_menus(uint8_t*, recomp_context*); // screen: step of LeaveMenu
void screen_transition_under_same_title(uint8_t*, recomp_context*); // screen: step of ChangeLines
void screen_transition_reopen_page(uint8_t*, recomp_context*); // screen: step of Reopen
void screen_transition_to_page(uint8_t*, recomp_context*); // screen: step of ChangePage
void screen_move_tickers_to_line(uint8_t*, recomp_context*); // screen: step of MoveLine
void keyboard_move_cursor(uint8_t*, recomp_context*); // screen: step of MoveCursor
void menu_send_labels_away(uint8_t*, recomp_context*); // menu, one by one: labels leave
void menu_next_page_line(uint8_t*, recomp_context*); // menu: selected line
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // debug print
}

// The transitions of the front end's screen, one step for each update of the
// menu, and the keyboard of the name entry. The page changes while the labels
// and tickers are off the picture. A new song fades the old one out in three
// or four steps and starts some steps later.
namespace {
using namespace wdc::screen;

struct Transit : View {
    int step() const { return flag(Screen::transition_frame); }
    // Every step function ends with this. True when the transition is over.
    bool advance(int steps) const {
        const uint8_t next = uint8_t(step() + 1);
        flag(Screen::transition_frame, next);
        if (next < steps) return false;
        set(Screen::transition, Settled);
        flag(Screen::transition_frame, 0);
        return true;
    }

    bool new_song() const { return get(Screen::song) != get(Screen::wanted_song); }
    void fade_song() const {
        if (new_song()) MEM_W(0, music_volume) = int32_t(MEM_W(0, music_volume)) >> 1;
    }
    void mute_song() const {
        if (new_song()) MEM_W(0, music_volume) = 0;
    }
    void start_song() const {
        if (!new_song()) return;
        const int32_t song = get(Screen::wanted_song);
        set(Screen::song, song);
        flag(Screen::song_starting, 1);
        frame.call(music_request_song, song);
    }

    void open_page() const { frame.call(screen_open_page, screen); }
    void labels_leave(bool one_by_one) const { frame.call(menu_send_labels_away, part(Screen::menu), one_by_one); }
    void ticker_out(int ticker) const { frame.call(ticker_slide_out, part(ticker)); }
    void ticker_in(int ticker) const { frame.call(ticker_slide_in, part(ticker)); }
    void change_title(int band, bool at_once) const { frame.call(title_band_start_change, part(band), at_once); }
    void recolour(int bar) const { frame.call(separator_bar_recolor, part(bar)); }
    // Shows the selected line in a ticker that names it.
    void follow_line(int ticker) const {
        if (frame.call(ticker_follows_line, part(ticker)) == 0) return;
        frame.call(ticker_change_to_line, part(ticker), frame.call(menu_next_page_line, part(Screen::menu)));
    }
};

Transit transit_of(uint8_t* rdram, const Frame& frame, gpr screen) {
    wdc_require_guest_range(screen, Screen::bytes, 4);
    return Transit{{rdram, frame, screen}};
}

// The keyboard: 7 rows of 7 keys, 15 by 12 pixels. '~' accepts the name and
// '<' deletes its last character.
constexpr gpr keys = address(0x80095650); // "abcdefghijklmnopqrstuvwxyz0123456789-#*!@&:()| <~"
constexpr char accept_key = '~', delete_key = '<';
constexpr int row_keys = last_key + 1, name_length = 12, name_text = 1;
constexpr int cursor_steps = 3;

// One axis of the cursor: it moves a third of a key each step, and jumps when
// it wraps round.
struct Axis { int key, next, cursor, first, last, speed; };
constexpr Axis rows{Screen::key_row, Screen::next_row, Screen::cursor_y, 0x4F, 0x97, 4};
constexpr Axis columns{Screen::key_column, Screen::next_column, Screen::cursor_x, 0x19, 0x73, 5};

void move_cursor(const View& view, const Axis& axis) {
    const int32_t next = view.get(axis.next), key = view.get(axis.key);
    if (next == key) return;
    if ((next == 0 && key == last_key) || (next == last_key && key == 0)) {
        view.flag(Screen::transition_frame, cursor_steps);
        view.set(axis.cursor, next == 0 ? axis.first : axis.last);
    } else {
        view.set(axis.cursor, view.get(axis.cursor) + (next < key ? -axis.speed : axis.speed));
    }
}
}

// screen_transition_step(screen): one step of the current transition.
extern "C" void screen_transition_step(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr unknown_transition = address(0x8009E260);
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    switch (int32_t(MEM_W(Screen::transition, screen))) {
    case ChangePage: frame.call(screen_transition_to_page, screen); break;
    case MoveLine: frame.call(screen_move_tickers_to_line, screen); break;
    case ChangeLines: frame.call(screen_transition_under_same_title, screen); break;
    case MoveCursor: frame.call(keyboard_move_cursor, screen); break;
    case LeaveMenu: frame.call(screen_transition_out_of_menus, screen); break;
    case EnterMenu: frame.call(screen_transition_into_menus, screen); break;
    case Reopen: frame.call(screen_transition_reopen_page, screen); break;
    case EnterTitle: frame.call(screen_transition_to_title, screen); break;
    default: frame.call(sdk_rmonPrintf_empty, unknown_transition); break;
    }
}

// screen_transition_to_title(screen): EnterTitle, 11 steps. Opens the title page.
extern "C" void screen_transition_to_title(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const Transit transit = transit_of(rdram, frame, ctx->r4);
    switch (transit.step()) {
    case 0:
        transit.open_page();
        transit.fade_song();
        break;
    case 1: transit.fade_song(); break;
    case 2: transit.mute_song(); break;
    case 6: transit.start_song(); break;
    }
    transit.advance(11);
}

// screen_transition_into_menus(screen): EnterMenu, 16 steps. Opens the first page after the
// title or a race with new title words at once.
extern "C" void screen_transition_into_menus(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const Transit transit = transit_of(rdram, frame, ctx->r4);
    switch (transit.step()) {
    case 0:
        transit.open_page();
        transit.change_title(Screen::top_title, true);
        transit.change_title(Screen::bottom_title, true);
        transit.labels_leave(false);
        transit.ticker_in(Screen::upper_ticker);
        transit.fade_song();
        break;
    case 1: transit.fade_song(); break;
    case 2: transit.mute_song(); break;
    case 6: transit.start_song(); break;
    }
    transit.advance(16);
}

// screen_transition_out_of_menus(screen): LeaveMenu, 21 steps. The last one opens the exit page.
extern "C" void screen_transition_out_of_menus(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const Transit transit = transit_of(rdram, frame, ctx->r4);
    switch (transit.step()) {
    case 0:
        transit.labels_leave(false);
        transit.ticker_out(Screen::upper_ticker);
        transit.ticker_out(Screen::lower_ticker);
        break;
    case 20: transit.open_page(); break;
    }
    transit.advance(21);
}

// screen_transition_under_same_title(screen): ChangeLines, 16 steps. Only the labels leave.
extern "C" void screen_transition_under_same_title(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const Transit transit = transit_of(rdram, frame, ctx->r4);
    switch (transit.step()) {
    case 0: transit.labels_leave(true); break;
    case 8:
        transit.follow_line(Screen::lower_ticker);
        transit.open_page();
        break;
    }
    transit.advance(16);
}

// screen_transition_reopen_page(screen): Reopen, 16 steps. The labels and the upper ticker
// leave.
extern "C" void screen_transition_reopen_page(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const Transit transit = transit_of(rdram, frame, ctx->r4);
    switch (transit.step()) {
    case 0:
        transit.labels_leave(true);
        transit.ticker_out(Screen::upper_ticker);
        break;
    case 8: transit.open_page(); break;
    case 10: transit.ticker_in(Screen::upper_ticker); break;
    }
    transit.advance(16);
}

// screen_transition_to_page(screen): ChangePage, 22 steps. The parts change from the top
// of the picture down.
extern "C" void screen_transition_to_page(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const Transit transit = transit_of(rdram, frame, ctx->r4);
    switch (transit.step()) {
    case 0:
        transit.ticker_out(Screen::upper_ticker);
        transit.labels_leave(false);
        break;
    case 3:
        transit.change_title(Screen::top_title, false);
        transit.ticker_out(Screen::lower_ticker);
        break;
    case 6: transit.change_title(Screen::bottom_title, false); break;
    case 13:
        transit.open_page();
        transit.fade_song();
        break;
    case 14: case 15: transit.fade_song(); break;
    case 16:
        transit.mute_song();
        transit.recolour(Screen::top_bar);
        break;
    case 17: transit.ticker_in(Screen::upper_ticker); break;
    case 19: transit.recolour(Screen::bottom_bar); break;
    case 20: transit.ticker_in(Screen::lower_ticker); break;
    case 21: transit.start_song(); break;
    }
    transit.advance(22);
}

// screen_move_tickers_to_line(screen): MoveLine, 5 steps. The tickers take the name of the
// newly selected line.
extern "C" void screen_move_tickers_to_line(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const Transit transit = transit_of(rdram, frame, ctx->r4);
    if (transit.step() == 0) {
        transit.follow_line(Screen::upper_ticker);
        transit.follow_line(Screen::lower_ticker);
    }
    transit.advance(5);
}

// keyboard_move_cursor(screen): MoveCursor, 3 steps, or one when the cursor wraps
// round the keyboard. The last selects the key.
extern "C" void keyboard_move_cursor(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0);
    const Transit transit = transit_of(rdram, frame, ctx->r4);
    move_cursor(transit, rows);
    move_cursor(transit, columns);
    if (transit.advance(cursor_steps)) {
        transit.set(Screen::key_row, transit.get(Screen::next_row));
        transit.set(Screen::key_column, transit.get(Screen::next_column));
    }
}

// keyboard_press_key(screen): presses the key under the cursor. Returns 1 when it
// accepts the name. A full name takes no more characters.
extern "C" void keyboard_press_key(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    const View view{rdram, frame, screen};
    const int32_t row = view.get(Screen::key_row), column = view.get(Screen::key_column);
    wdc_require_guest_index(row, row_keys);
    wdc_require_guest_index(column, row_keys);
    const uint8_t key = MEM_BU(row * row_keys + column, keys);

    int length = 0;
    while (view.flag(Screen::name + length) != 0) {
        ++length;
        wdc_require_guest_index(length, Screen::name_bytes);
    }
    ctx->r2 = key == accept_key;
    if (key == accept_key) return;
    if (key == delete_key) {
        if (length > 0) view.flag(Screen::name + length - 1, 0);
    } else if (length < name_length) {
        view.flag(Screen::name + length, key);
    } else {
        return;
    }
    frame.call(text_set_small, view.text(name_text), 1, view.part(Screen::name), 0);
    frame.call(text_set_shadow, view.text(name_text), 1);
    ctx->r2 = 0;
}
