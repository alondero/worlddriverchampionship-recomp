#include "game_screen.h"
#include "guest_globals.h"
#include "guest_texts.h"

#include <iterator>

extern "C" {
void menu_leave(uint8_t*, recomp_context*); // leaves the menu scene
void ticker_follow_selected_line(uint8_t*, recomp_context*); // ticker, shown: whether it shows the menu's line
void ticker_name_line(uint8_t*, recomp_context*); // ticker, string, index: copy a line's label
void ticker_show_text(uint8_t*, recomp_context*); // ticker, string, style: set
void ticker_change_to_line(uint8_t*, recomp_context*); // ticker, index: slide to a label
void title_band_choose_picture(uint8_t*, recomp_context*); // title band, picture: the next one
void text_set_small(uint8_t*, recomp_context*); // text, slot, string, cell width: set
void text_set_shadow(uint8_t*, recomp_context*); // text, shadowed
void screen_open_title_page(uint8_t*, recomp_context*); // screen: open the title page
void screen_open_main_page(uint8_t*, recomp_context*); // screen: open the main page
void screen_open_championship_page(uint8_t*, recomp_context*); // screen: open the championship page
void screen_open_options(uint8_t*, recomp_context*); // screen: open the options
void screen_open_game_settings(uint8_t*, recomp_context*); // screen: open the game settings
void name_entry_open(uint8_t*, recomp_context*); // screen: open the name entry
void menu_title_load_game(uint8_t*, recomp_context*); // screen: open the load game page
void menu_title_save_pages(uint8_t*, recomp_context*); // screen: open the save game or records page
void menu_title_career_hub(uint8_t*, recomp_context*); // screen: open the career hub
void menu_title_team_list(uint8_t*, recomp_context*); // screen: open the team list
void menu_title_team_pages(uint8_t*, recomp_context*); // screen: open a team's car or its offer
void menu_title_event_list(uint8_t*, recomp_context*); // screen: open the event list
void menu_title_event(uint8_t*, recomp_context*); // screen: open the event or its retirement
void menu_title_finished_event(uint8_t*, recomp_context*); // screen: open the page of a won event
void menu_title_game_records(uint8_t*, recomp_context*); // screen: open the records
void menu_title_quick_race(uint8_t*, recomp_context*); // screen: open Quick Race
void menu_title_car_select(uint8_t*, recomp_context*); // screen: open a Quick Race car choice
void menu_title_track_select(uint8_t*, recomp_context*); // screen: open a track choice
void menu_title_time_attack(uint8_t*, recomp_context*); // screen: open time attack
void menu_title_ghost_list(uint8_t*, recomp_context*); // screen: open the ghost list
void menu_title_ghost_race(uint8_t*, recomp_context*); // screen: open a ghost's page
void menu_title_load_ghost(uint8_t*, recomp_context*); // screen: open the load ghost page
void menu_title_save_ghost(uint8_t*, recomp_context*); // screen: open the save ghost page
void menu_title_arcade_race(uint8_t*, recomp_context*); // screen: open the arcade race
void menu_title_replay_list(uint8_t*, recomp_context*); // screen: open the replay list
void menu_title_load_replay(uint8_t*, recomp_context*); // screen: open the load replay page
void menu_title_save_replay(uint8_t*, recomp_context*); // screen: open the save replay page
void menu_load_team_owner_message(uint8_t*, recomp_context*); // screen: open the next team message
void menu_title_versus_race(uint8_t*, recomp_context*); // screen: open versus
void menu_title_versus_settings(uint8_t*, recomp_context*); // screen: open the versus options
void menu_title_versus_first_car(uint8_t*, recomp_context*); // screen: open the first versus car
void menu_title_versus_second_car(uint8_t*, recomp_context*); // screen: open the second versus car
void menu_title_event_preview(uint8_t*, recomp_context*); // screen: open the event's preview
void menu_line_text(uint8_t*, recomp_context*); // menu, index: label of a line
void menu_next_page_line(uint8_t*, recomp_context*); // menu: the line it opens at
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
}

// Opening a page: its titles, its song and the labels its tickers slide in.
// Transitions call screen_open_page while the old page is out of sight.
namespace {
using namespace wdc::screen;

constexpr recomp_func_t* openers[] = {
    screen_open_main_page, // MainPage
    screen_open_championship_page, // ChampionshipPage
    menu_title_versus_race, // VersusPage
    menu_title_versus_settings, // VersusOptions
    menu_title_track_select, // VersusTrack
    name_entry_open, // NamePage5
    name_entry_open, // NamePage6
    menu_title_versus_first_car, // FirstVersusCar
    menu_title_versus_second_car, // SecondVersusCar
    menu_title_quick_race, // QuickRace
    nullptr,       // Page10
    menu_title_game_records, // RecordTrack
    screen_open_options, // OptionsPage
    screen_open_game_settings, // SettingsPage
    name_entry_open, // NewGame
    name_entry_open, // RecordName
    menu_title_load_game, // LoadGame
    menu_title_career_hub, // CareerHub
    menu_title_team_pages, // CarOffer
    menu_title_team_list, // TeamList
    menu_title_team_pages, // TeamCars
    menu_title_event_list, // EventList
    menu_title_event_preview, // EventPreview
    menu_title_event, // EventPage
    menu_title_finished_event, // EventWon
    menu_title_event, // ConfirmRetire
    menu_title_save_pages, // SaveGame
    menu_title_save_pages, // SaveRecords
    menu_title_car_select, // QuickCar
    menu_title_track_select, // AttackTrack
    menu_title_time_attack, // AttackPage
    menu_title_car_select, // AttackCar
    menu_title_ghost_list, // GhostList
    menu_title_load_ghost, // LoadGhost
    menu_title_save_ghost, // SaveGhost
    menu_title_ghost_race, // GhostPage
    menu_title_arcade_race, // ArcadePage
    menu_title_car_select, // ArcadeCar
    menu_title_track_select, // ArcadeTrack
    menu_title_replay_list, // ReplayList
    menu_title_load_replay, // LoadReplay
    menu_title_save_replay, // SaveReplay
    menu_title_track_select, // PracticeTrack
    menu_load_team_owner_message, // TeamMessage
    screen_open_title_page, // TitlePage
};
static_assert(std::size(openers) == TitlePage + 1);

constexpr int emblem_style = 2; // of a ticker's text

struct Opening : View {
    gpr upper() const { return part(Screen::upper_ticker); }
    gpr lower() const { return part(Screen::lower_ticker); }
    gpr menu() const { return part(Screen::menu); }
    gpr lines() const { return page_lines(get(Screen::page)); }
    int32_t first_line() const { return MEM_W(PageLines::first, lines()); }

    void want_song(Song song) const {
        if (get(Screen::song) != song) set(Screen::wanted_song, song);
    }
    void titles(int top, int bottom) const {
        frame.call(title_band_choose_picture, part(Screen::top_title), top);
        frame.call(title_band_choose_picture, part(Screen::bottom_title), bottom);
    }
    void windows(int upper_left, int lower_left) const {
        set(Screen::upper_left, upper_left);
        set(Screen::lower_left, lower_left);
    }
    void shows_line(gpr ticker, bool shown) const { frame.call(ticker_follow_selected_line, ticker, shown); }
    int32_t label(int32_t line) const { return int32_t(frame.call(menu_line_text, menu(), line)); }
    // Hands the labels of the page's lines to a ticker.
    void copy_labels(gpr ticker, int32_t first) const {
        for (int32_t i = 0; i < int32_t(MEM_W(PageLines::count, lines())); ++i)
            frame.call(ticker_name_line, ticker, label(first + i), i);
    }
    void slide_to(gpr ticker, int32_t line) const { frame.call(ticker_change_to_line, ticker, line); }
    void slide_to_selection(gpr ticker) const { slide_to(ticker, int32_t(frame.call(menu_next_page_line, menu()))); }
};
}

// screen_open_page(screen): opens the page the transition leads to and makes
// it the current one. If the history already holds the page, it is cut there.
extern "C" void screen_open_page(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const View view{rdram, frame, screen};
    const int32_t page = view.get(Screen::page);
    if (page >= 0 && page < int32_t(std::size(openers)) && openers[page] != nullptr) {
        frame.call(openers[page], screen);
    } else if (page == ExitPage) {
        frame.call(menu_leave);
        view.set(Screen::depth, view.get(Screen::depth) - 1);
    } else {
        frame.call(sdk_rmonPrintf_empty, rom_text::error_in_ifacescreen_m_setupnewscreen); // "error in IFaceScreen::m_SetupNewScreen\n"
    }
    globals::menu_page(rdram) = view.get(Screen::page);
    for (int32_t i = 0; i < view.get(Screen::depth); ++i) {
        if (AT_W(view.history(i)) != view.page()) continue;
        view.set(Screen::depth, i);
        break;
    }
}

// screen_open_title_page(screen): opens the title page with its "Press Start".
extern "C" void screen_open_title_page(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const Opening page{rdram, frame, screen};
    page.want_song(TitleSong);
    frame.call(sdk_rmonPrintf_empty, rom_text::yo_baby, screen); // "yo baby!!!!\n"
    frame.call(text_set_small, page.text(0), 9, rom_text::press_start, 0); // "Press Start"
    color(frame, page.text(0), light);
    frame.call(text_set_shadow, page.text(0), 1);
}

// screen_open_main_page(screen): opens the main page, where the history starts.
extern "C" void screen_open_main_page(uint8_t* rdram, recomp_context* ctx) {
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
        frame.call(ticker_show_text, page.upper(), rom_text::world_driver_championship, 0); // "world driver championship    "
        page.slide_to_selection(page.lower());
    }
    page.set(Screen::depth, 0);
    MEM_W(Screen::history, screen) = MainPage;
}

// screen_open_championship_page(screen): opens the championship page: new or load game. It
// keeps the main page's titles.
extern "C" void screen_open_championship_page(uint8_t* rdram, recomp_context* ctx) {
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

// screen_open_options(screen): opens the options at the line last used.
extern "C" void screen_open_options(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x38);
    const Opening page{rdram, frame, screen};
    page.titles(game_title, options_title);
    page.windows(135, 130);
    page.shows_line(page.lower(), false);
    const int32_t first = page.first_line();
    frame.call(ticker_show_text, page.upper(), page.label(first), emblem_style);
    page.shows_line(page.upper(), true);
    page.copy_labels(page.upper(), first);
    page.slide_to_selection(page.upper());
}

// screen_open_game_settings(screen): opens the game settings at the first line.
extern "C" void screen_open_game_settings(uint8_t* rdram, recomp_context* ctx) {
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
