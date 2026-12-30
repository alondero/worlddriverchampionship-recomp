#pragma once
#include "game_menu.h"

extern "C" {
void frame_set_scissor(uint8_t*, recomp_context*); // left, top, width, height: scissor
void ticker_draw_news(uint8_t*, recomp_context*); // ticker: draw
void title_band_draw(uint8_t*, recomp_context*); // title band: draw
void separator_bar_draw(uint8_t*, recomp_context*); // separator bar: draw
}

// The front end's screen at 80092EE8, which the game calls IFaceScreen: two
// title bands, two separator bars, two tickers and the menu of src/game_menu.h.
// It lives in runtime-owned, word-swapped RDRAM and belongs to the game thread.
namespace wdc::screen {
using namespace wdc::menu;

struct Screen {
    // Sprites.
    static constexpr int row_backing = 0, logo = 0x80;
    static constexpr int cursor = 0x20, wide_ring = 0x40, small_ring = 0x60; // name entry; a quarter of each ring
    static constexpr int helmet = 0xA0, team_logo = 0xC0, portrait = 0xE0, flag = 0x100; // of the team that sent a message
    static constexpr int flag_palette = 0x120, portrait_palette = 0x124; // s32 pointers to 256 colours
    static constexpr int menu = 0x128;
    static constexpr int page = 0x1928;      // s32 Page being opened; `current_page` follows once it is open
    static constexpr int song = 0x192C, wanted_song = 0x1930;
    static constexpr int upper_ticker = 0x1934, lower_ticker = 0x1A84;
    static constexpr int upper_left = 0x1BD4, lower_left = 0x1BD8; // s32: left edge of each ticker's window
    static constexpr int top_bar = 0x1BDC, bottom_bar = 0x1C0C;
    static constexpr int top_title = 0x1C3C, bottom_title = 0x1CB8;
    static constexpr int texts = 0x1D34;     // 10 text objects, used by the pages without lines
    static constexpr int key_row = 0x1F64, key_column = 0x1F68;       // the key under the cursor
    static constexpr int next_row = 0x1F6C, next_column = 0x1F70;     // where the cursor moves
    static constexpr int cursor_x = 0x1F74, cursor_y = 0x1F78;        // pixels
    static constexpr int cursor_waits = 0x1F7C;                       // u8: every other update
    static constexpr int song_updates = 0x1F80, cursor_picture = 0x1F84;
    static constexpr int name = 0x1F88, name_bytes = 0x10;            // up to 12 characters
    static constexpr int history = 0x1F98;   // s32[45]: the pages behind this one
    static constexpr int depth = 0x204C;     // s32: index of this page in `history`
    static constexpr int transition_frame = 0x2050; // u8
    static constexpr int transition = 0x2054;       // s32 Transition
    static constexpr int song_starting = 0x2058;    // u8: the volume waits for the song
    static constexpr int bytes = 0x205C;
};

// Named like the pages in src/game_menu_pages.cpp, where 0F is GhostResult and
// 2B NewTeam.
enum Page : int32_t {
    MainPage = 0x00, ChampionshipPage = 0x01, VersusPage = 0x02, VersusOptions = 0x03, VersusTrack = 0x04,
    NamePage5 = 0x05, NamePage6 = 0x06, // name entry; no label leads there
    FirstVersusCar = 0x07, SecondVersusCar = 0x08, QuickRace = 0x09, Page10 = 0x0A, RecordTrack = 0x0B,
    OptionsPage = 0x0C, SettingsPage = 0x0D, NewGame = 0x0E, RecordName = 0x0F, LoadGame = 0x10,
    CareerHub = 0x11, CarOffer = 0x12, TeamList = 0x13, TeamCars = 0x14, EventList = 0x15,
    EventPreview = 0x16, EventPage = 0x17, EventWon = 0x18, ConfirmRetire = 0x19, SaveGame = 0x1A,
    SaveRecords = 0x1B, QuickCar = 0x1C, AttackTrack = 0x1D, AttackPage = 0x1E, AttackCar = 0x1F,
    GhostList = 0x20, LoadGhost = 0x21, SaveGhost = 0x22, GhostPage = 0x23, ArcadePage = 0x24,
    ArcadeCar = 0x25, ArcadeTrack = 0x26, ReplayList = 0x27, LoadReplay = 0x28, SaveReplay = 0x29,
    PracticeTrack = 0x2A, TeamMessage = 0x2B, TitlePage = 0x2C, ExitPage = 0x2D, EmptyPage = 0x2E,
};

// What screen_transition_step animates, a step in every other update. Most input is
// ignored until it ends.
enum Transition : int32_t {
    Settled = 0,
    ChangePage = 1,  // the titles, bars and tickers change too
    MoveLine = 2,    // a ticker shows another line
    ChangeLines = 3, // the titles stay
    MoveCursor = 4,  // on the keyboard
    LeaveMenu = 5,
    EnterMenu = 6,
    Reopen = 7,      // the same page with another series, or the next message
    EnterTitle = 8,
};

enum Song : int32_t {
    TitleSong = 7, MenuSong = 8, Gt2Song = 9, Gt1Song = 10, WinSong = 15,
};
// Pictures of the title bands, the ones used here. docs/reference/menus.md
// lists all 56.
inline constexpr int enter_title = 10, game_title = 15, main_title = 25, menu_title = 26, name_title = 29,
    options_title = 30, settings_title = 45;
inline constexpr gpr music_volume = address(0x800927A4);  // s32, 0 to 63
inline constexpr gpr music_setting = address(0x80099970); // s32, 0 to 9
inline constexpr int last_key = 6;                        // the keyboard has 7 rows of 7

struct View {
    uint8_t* rdram;
    const Frame& frame;
    gpr screen;

    gpr part(int offset) const { return ADD32(screen, offset); }
    gpr text(int32_t index) const { return part(Screen::texts + index * Menu::label_bytes); }
    int32_t get(int field) const { return MEM_W(field, screen); }
    void set(int field, int32_t value) const { MEM_W(field, screen) = value; }
    uint8_t flag(int field) const { return MEM_BU(field, screen); }
    void flag(int field, uint8_t value) const { MEM_B(field, screen) = int8_t(value); }
    int32_t page() const { return MEM_W(0, current_page); }
    bool on(auto... pages) const { return ((page() == pages) || ...); }
    bool settled() const { return get(Screen::transition) == Settled; }
    gpr history(int32_t index) const {
        const gpr entry = ADD32(screen, Screen::history + uint32_t(index) * 4);
        wdc_require_guest_range(entry, 4, 4);
        return entry;
    }

    void clip(int left, int top, int width, int height) const {
        frame.call(frame_set_scissor, left, top, width, height);
    }
    void clip_picture() const { clip(0, 0, 0x140, 0x1E0); }
    // A ticker's window runs from its left edge to column 312.
    void draw_ticker(int ticker, int left_field, int top, int height) const {
        const int32_t left = get(left_field);
        frame.call(frame_set_scissor, left, top, int32_t(0x138u - uint32_t(left)), height);
        frame.call(ticker_draw_news, part(ticker));
    }
    void draw_titles() const {
        frame.call(title_band_draw, part(Screen::top_title));
        frame.call(title_band_draw, part(Screen::bottom_title));
    }
    void draw_bars() const {
        frame.call(separator_bar_draw, part(Screen::top_bar));
        frame.call(separator_bar_draw, part(Screen::bottom_bar));
    }
};
}
