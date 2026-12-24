#include "game_screen.h"

#include <iterator>

extern "C" {
void func_8004DD54(uint8_t*, recomp_context*); // leaves the menu scene
void func_8004F63C(uint8_t*, recomp_context*); // ticker, shown: whether it shows the menu's line
void func_8004F660(uint8_t*, recomp_context*); // ticker, string, index: copy a line's label
void func_8004F694(uint8_t*, recomp_context*); // ticker, string, style: set
void func_8004F7B8(uint8_t*, recomp_context*); // ticker, index: slide to a label
void func_80050030(uint8_t*, recomp_context*); // title band, picture: the next one
void func_80050BDC(uint8_t*, recomp_context*); // text, slot, string, cell width: set
void func_80051010(uint8_t*, recomp_context*); // text, shadowed
void func_80053A2C(uint8_t*, recomp_context*); // screen: open the title page
void func_80053AAC(uint8_t*, recomp_context*); // screen: open the main page
void func_80053BFC(uint8_t*, recomp_context*); // screen: open the championship page
void func_80053CE8(uint8_t*, recomp_context*); // screen: open the options
void func_80053E1C(uint8_t*, recomp_context*); // screen: open the game settings
void func_80053F30(uint8_t*, recomp_context*); // screen: open the name entry
void func_80054198(uint8_t*, recomp_context*); // screen: open the load game page
void func_800541F4(uint8_t*, recomp_context*); // screen: open the save game or records page
void func_80054278(uint8_t*, recomp_context*); // screen: open the career hub
void func_80054368(uint8_t*, recomp_context*); // screen: open the team list
void func_80054548(uint8_t*, recomp_context*); // screen: open a team's car or its offer
void func_800546B4(uint8_t*, recomp_context*); // screen: open the event list
void func_800547EC(uint8_t*, recomp_context*); // screen: open the event or its retirement
void func_800548F0(uint8_t*, recomp_context*); // screen: open the page of a won event
void func_800549E0(uint8_t*, recomp_context*); // screen: open the records
void func_80054AF8(uint8_t*, recomp_context*); // screen: open Quick Race
void func_80054C24(uint8_t*, recomp_context*); // screen: open a Quick Race car choice
void func_80054CC8(uint8_t*, recomp_context*); // screen: open a track choice
void func_80054DE0(uint8_t*, recomp_context*); // screen: open time attack
void func_80054F0C(uint8_t*, recomp_context*); // screen: open the ghost list
void func_80054F68(uint8_t*, recomp_context*); // screen: open a ghost's page
void func_800550D0(uint8_t*, recomp_context*); // screen: open the load ghost page
void func_8005512C(uint8_t*, recomp_context*); // screen: open the save ghost page
void func_80055188(uint8_t*, recomp_context*); // screen: open the arcade race
void func_800551F8(uint8_t*, recomp_context*); // screen: open the replay list
void func_80055254(uint8_t*, recomp_context*); // screen: open the load replay page
void func_800552B0(uint8_t*, recomp_context*); // screen: open the save replay page
void func_80055334(uint8_t*, recomp_context*); // screen: open the next team message
void func_80055760(uint8_t*, recomp_context*); // screen: open versus
void func_800557C4(uint8_t*, recomp_context*); // screen: open the versus options
void func_80055820(uint8_t*, recomp_context*); // screen: open the first versus car
void func_80055894(uint8_t*, recomp_context*); // screen: open the second versus car
void func_80055908(uint8_t*, recomp_context*); // screen: open the event's preview
void func_80058AD0(uint8_t*, recomp_context*); // menu, index: label of a line
void func_80058B08(uint8_t*, recomp_context*); // menu: the line it opens at
void func_8006F63C(uint8_t*, recomp_context*); // format, ...: debug print
}

// Opening a page: its titles, its song and the labels its tickers slide in.
// Transitions call func_80053008 while the old page is out of sight.
namespace {
using namespace wdc::screen;

constexpr recomp_func_t* openers[] = {
    func_80053AAC, // MainPage
    func_80053BFC, // ChampionshipPage
    func_80055760, // VersusPage
    func_800557C4, // VersusOptions
    func_80054CC8, // VersusTrack
    func_80053F30, // NamePage5
    func_80053F30, // NamePage6
    func_80055820, // FirstVersusCar
    func_80055894, // SecondVersusCar
    func_80054AF8, // QuickRace
    nullptr,       // Page10
    func_800549E0, // RecordTrack
    func_80053CE8, // OptionsPage
    func_80053E1C, // SettingsPage
    func_80053F30, // NewGame
    func_80053F30, // RecordName
    func_80054198, // LoadGame
    func_80054278, // CareerHub
    func_80054548, // CarOffer
    func_80054368, // TeamList
    func_80054548, // TeamCars
    func_800546B4, // EventList
    func_80055908, // EventPreview
    func_800547EC, // EventPage
    func_800548F0, // EventWon
    func_800547EC, // ConfirmRetire
    func_800541F4, // SaveGame
    func_800541F4, // SaveRecords
    func_80054C24, // QuickCar
    func_80054CC8, // AttackTrack
    func_80054DE0, // AttackPage
    func_80054C24, // AttackCar
    func_80054F0C, // GhostList
    func_800550D0, // LoadGhost
    func_8005512C, // SaveGhost
    func_80054F68, // GhostPage
    func_80055188, // ArcadePage
    func_80054C24, // ArcadeCar
    func_80054CC8, // ArcadeTrack
    func_800551F8, // ReplayList
    func_80055254, // LoadReplay
    func_800552B0, // SaveReplay
    func_80054CC8, // PracticeTrack
    func_80055334, // TeamMessage
    func_80053A2C, // TitlePage
};
static_assert(std::size(openers) == TitlePage + 1);

constexpr int emblem_style = 2; // of a ticker's text

struct Opening : View {
    gpr upper() const { return part(Screen::upper_ticker); }
    gpr lower() const { return part(Screen::lower_ticker); }
    gpr menu() const { return part(Screen::menu); }
    gpr lines() const { return page_lines(get(Screen::page)); }
    int32_t first_line() const { return MEM_W(0, lines()); }

    void want_song(Song song) const {
        if (get(Screen::song) != song) set(Screen::wanted_song, song);
    }
    void titles(int top, int bottom) const {
        frame.call(func_80050030, part(Screen::top_title), top);
        frame.call(func_80050030, part(Screen::bottom_title), bottom);
    }
    void windows(int upper_left, int lower_left) const {
        set(Screen::upper_left, upper_left);
        set(Screen::lower_left, lower_left);
    }
    void shows_line(gpr ticker, bool shown) const { frame.call(func_8004F63C, ticker, shown); }
    int32_t label(int32_t line) const { return int32_t(frame.call(func_80058AD0, menu(), line)); }
    // Hands the labels of the page's lines to a ticker.
    void copy_labels(gpr ticker, int32_t first) const {
        for (int32_t i = 0; i < int32_t(MEM_W(4, lines())); ++i)
            frame.call(func_8004F660, ticker, label(first + i), i);
    }
    void slide_to(gpr ticker, int32_t line) const { frame.call(func_8004F7B8, ticker, line); }
    void slide_to_selection(gpr ticker) const { slide_to(ticker, int32_t(frame.call(func_80058B08, menu()))); }
};
}

// USA func_80053008(screen): opens the page the transition leads to and makes
// it the current one. If the history already holds the page, it is cut there.
extern "C" void func_80053008(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const View view{rdram, frame, screen};
    const int32_t page = view.get(Screen::page);
    if (page >= 0 && page < int32_t(std::size(openers)) && openers[page] != nullptr) {
        frame.call(openers[page], screen);
    } else if (page == ExitPage) {
        frame.call(func_8004DD54);
        view.set(Screen::depth, view.get(Screen::depth) - 1);
    } else {
        frame.call(func_8006F63C, address(0x8009E10C)); // "error in IFaceScreen::m_SetupNewScreen\n"
    }
    MEM_W(0, current_page) = view.get(Screen::page);
    for (int32_t i = 0; i < view.get(Screen::depth); ++i) {
        if (MEM_W(0, view.history(i)) != view.page()) continue;
        view.set(Screen::depth, i);
        break;
    }
}

// USA func_80053A2C(screen): opens the title page with its "Press Start".
extern "C" void func_80053A2C(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const Opening page{rdram, frame, screen};
    page.want_song(TitleSong);
    frame.call(func_8006F63C, address(0x8009E134), screen); // "yo baby!!!!\n"
    frame.call(func_80050BDC, page.text(0), 9, address(0x8009E144), 0); // "Press Start"
    color(frame, page.text(0), light);
    frame.call(func_80051010, page.text(0), 1);
}

// USA func_80053AAC(screen): opens the main page, where the history starts.
extern "C" void func_80053AAC(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x40);
    const Opening page{rdram, frame, screen};
    page.want_song(MenuSong);
    page.titles(main_title, menu_title);
    page.windows(124, 130);
    page.shows_line(page.upper(), false);
    page.shows_line(page.lower(), true);
    page.copy_labels(page.lower(), page.first_line());
    if (page.get(Screen::transition) != ChangeLines) {
        frame.call(func_8004F694, page.upper(), address(0x8009E150), 0); // "world driver championship    "
        page.slide_to_selection(page.lower());
    }
    page.set(Screen::depth, 0);
    MEM_W(Screen::history, screen) = MainPage;
}

// USA func_80053BFC(screen): opens the championship page: new or load game. It
// keeps the main page's titles.
extern "C" void func_80053BFC(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x30);
    const Opening page{rdram, frame, screen};
    page.windows(124, 130);
    page.shows_line(page.upper(), false);
    page.shows_line(page.lower(), true);
    page.copy_labels(page.lower(), page.first_line());
    page.slide_to(page.lower(), 0);
}

// USA func_80053CE8(screen): opens the options at the line last used.
extern "C" void func_80053CE8(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x38);
    const Opening page{rdram, frame, screen};
    page.titles(game_title, options_title);
    page.windows(135, 130);
    page.shows_line(page.lower(), false);
    const int32_t first = page.first_line();
    frame.call(func_8004F694, page.upper(), page.label(first), emblem_style);
    page.shows_line(page.upper(), true);
    page.copy_labels(page.upper(), first);
    page.slide_to_selection(page.upper());
}

// USA func_80053E1C(screen): opens the game settings at the first line.
extern "C" void func_80053E1C(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x38);
    const Opening page{rdram, frame, screen};
    page.titles(game_title, settings_title);
    page.windows(135, 130);
    page.shows_line(page.lower(), false);
    const int32_t first = page.first_line();
    page.shows_line(page.upper(), true);
    page.copy_labels(page.upper(), first);
    page.slide_to(page.upper(), 0);
}
