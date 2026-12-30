#include "game_screen.h"

#include <initializer_list>

extern "C" {
void cartridge_read(uint8_t*, recomp_context*); // out, ROM start, ROM end, bytes or 0 for all: read
void ticker_follow_selected_line(uint8_t*, recomp_context*); // ticker, whether it names the selected line
void ticker_name_line(uint8_t*, recomp_context*); // ticker, string, index: set the name of a line
void ticker_show_text(uint8_t*, recomp_context*); // ticker, string, font: show
void ticker_change_to_line(uint8_t*, recomp_context*); // ticker, index: change to the name of a line
void title_band_choose_picture(uint8_t*, recomp_context*); // band, picture: the one to show after its fade
void text_set_small(uint8_t*, recomp_context*); // text, slot, string, style: set
void text_set_shadow(uint8_t*, recomp_context*); // text, blended
void career_team_name(uint8_t*, recomp_context*); // team: name
void career_team_owner_name(uint8_t*, recomp_context*); // team: owner's name
void career_event_name(uint8_t*, recomp_context*); // event: name
void menu_line_text(uint8_t*, recomp_context*); // menu, index: a string of the menu's text table
void menu_next_page_line(uint8_t*, recomp_context*); // menu: selected line
void menu_car_lists_show_gt2(uint8_t*, recomp_context*); // menu: whether its lists show the GT2 teams
void menu_read_driver_name(uint8_t*, recomp_context*); // driver's name
void career_news_count(uint8_t*, recomp_context*); // career: team messages queued
void career_news_left(uint8_t*, recomp_context*); // career: team messages left
void career_next_news_team(uint8_t*, recomp_context*); // career: team of the next message
void career_next_news_text(uint8_t*, recomp_context*); // career: the next message
void career_skip_news_item(uint8_t*, recomp_context*); // career: drops the next message
void career_series_team_count(uint8_t*, recomp_context*); // teams in the career's series
void career_team_by_id(uint8_t*, recomp_context*); // career, id: team
void career_current_event(uint8_t*, recomp_context*); // career: current event
void career_series_event(uint8_t*, recomp_context*); // career, index: event
void career_series_event_count(uint8_t*, recomp_context*); // events in the career's series
void image_load(uint8_t*, recomp_context*); // sprite, ROM address: load
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // debug print
}

// The title of each menu page: a word in the upper band, another in the lower
// one and the tickers beside them. screen_open_page calls one of these for the
// page it opens, with the screen in a0. Pages reached under the same title
// keep the ticker's text.
namespace {
using namespace wdc::screen;

// Pictures of the bands. Upper words and lower words are drawn differently.
// GT2 pages are blue and GT1 pages red.
struct Upper {
    static constexpr int player_1_car = 0x00, player_2_car = 0x01, arcade = 0x02, car = 0x04, enter = 0x0A,
        gt2_event = 0x0B, gt1_event = 0x0C, game = 0x0F, gt1 = 0x14, gt2 = 0x15, load = 0x18, quick = 0x21,
        race = 0x22, gt2_save = 0x29, gt1_save = 0x2A, select = 0x2B, gt2_team = 0x2E, gt1_team = 0x2F,
        time = 0x32, track = 0x33, versus = 0x36, view = 0x37;
};
struct Lower {
    static constexpr int attack = 0x03, gt2_complete = 0x05, gt1_complete = 0x06, gt2_driver = 0x08,
        gt1_driver = 0x09, gt2_events = 0x0D, gt1_events = 0x0E, gt2_game = 0x11, gt1_game = 0x12, ghost = 0x13,
        gt2_info = 0x16, gt1_info = 0x17, gt2_message = 0x1B, gt1_message = 0x1C, race = 0x24, gt1_race = 0x25,
        records = 0x26, gt2_replay = 0x27, gt1_replay = 0x28, select = 0x2C, settings = 0x2D, gt2_team = 0x30,
        gt1_team = 0x31, gt2_track = 0x34, gt1_track = 0x35;
};
struct Words { int upper, lower; };
constexpr int small_font = 2;
constexpr int team_song = 0x11;
constexpr int event_word_left = 0x92, lower_word_left = 0xA1;

struct Title : View {
    bool gt2() const { return MEM_W(0, series) == 1; }
    bool same_title() const { return get(Screen::transition) == ChangeLines; }

    void words(Words title) const {
        frame.call(title_band_choose_picture, part(Screen::top_title), title.upper);
        frame.call(title_band_choose_picture, part(Screen::bottom_title), title.lower);
    }
    void words(Words gt2_title, Words gt1_title) const { words(gt2() ? gt2_title : gt1_title); }
    // "GT2" or "GT1" in the upper band.
    void series_words(int gt2_lower, int gt1_lower) const {
        const bool gt2_pages = gt2();
        words(gt2_pages ? Words{Upper::gt2, gt2_lower} : Words{Upper::gt1, gt1_lower});
        set(Screen::upper_left, gt2_pages ? 0x60 : 0x55);
    }
    void song(int32_t song) const {
        if (get(Screen::song) != song) set(Screen::wanted_song, song);
    }
    void series_song() const { song(gt2() ? Gt2Song : Gt1Song); }

    void upper_names_line(bool names) const { frame.call(ticker_follow_selected_line, part(Screen::upper_ticker), names); }
    void lower_names_line(bool names) const { frame.call(ticker_follow_selected_line, part(Screen::lower_ticker), names); }
    void upper_text(gpr string) const { frame.call(ticker_show_text, part(Screen::upper_ticker), string, small_font); }
    void upper_line_name(gpr string, int32_t line) const {
        frame.call(ticker_name_line, part(Screen::upper_ticker), string, line);
    }

    // The page's own lines of the menu's text table.
    gpr lines() const {
        const int32_t page = get(Screen::page);
        wdc_require_guest_index(page, EmptyPage);
        return page_lines(page);
    }
    int32_t first_line() const { return MEM_W(0, lines()); }
    gpr line_text(int32_t index) const { return frame.call(menu_line_text, part(Screen::menu), index); }
    void name_lines(int32_t first) const {
        for (int32_t i = 0; i < int32_t(MEM_W(4, lines())); ++i) upper_line_name(line_text(first + i), i);
    }
    void show_selected_line() const {
        frame.call(ticker_change_to_line, part(Screen::upper_ticker), frame.call(menu_next_page_line, part(Screen::menu)));
    }
    gpr team_name(int32_t id) const { return frame.call(career_team_name, frame.call(career_team_by_id, career, id)); }
    gpr event_name() const { return frame.call(career_event_name, frame.call(career_current_event, career)); }

    // Forgets the pages behind this one, and puts `behind` there instead.
    void start_history(std::initializer_list<int32_t> behind) const {
        int32_t depth = 0;
        for (const int32_t page : behind) set(Screen::history + depth++ * 4, page);
        set(Screen::depth, depth);
    }
    // A title without tickers.
    void plain(Words title) const {
        words(title);
        lower_names_line(false);
        upper_names_line(false);
    }
    // The upper ticker names the selected line, taken from the page's lines.
    void lines_title(Words title, int left) const {
        words(title);
        set(Screen::upper_left, left);
        lower_names_line(false);
        const int32_t first = first_line();
        upper_text(line_text(first));
        upper_names_line(true);
        name_lines(first);
    }
};

Title title_of(uint8_t* rdram, const Frame& frame, gpr screen) {
    wdc_require_guest_range(screen, Screen::bytes, 4);
    return Title{{rdram, frame, screen}};
}
}

// menu_title_load_game(screen): "LOAD GAME", page 0x10.
extern "C" void menu_title_load_game(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.words({Upper::load, Lower::gt2_game});
    title.upper_names_line(false);
    title.lower_names_line(false);
}

// menu_title_save_pages(screen): "SAVE GAME", for the career and the records, pages 0x1A and
// 0x1B.
extern "C" void menu_title_save_pages(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.words({Upper::gt2_save, Lower::gt2_game}, {Upper::gt1_save, Lower::gt1_game});
    title.upper_names_line(false);
    title.lower_names_line(false);
}

// menu_title_career_hub(screen): "GT2 DRIVER", the championship hub, page 0x11. The ticker
// shows the driver's name.
extern "C" void menu_title_career_hub(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const Title title = title_of(rdram, frame, ctx->r4);
    if (!title.same_title()) {
        title.series_song();
        title.series_words(Lower::gt2_driver, Lower::gt1_driver);
        title.upper_text(frame.call(menu_read_driver_name));
    }
    title.upper_names_line(false);
    title.lower_names_line(false);
    title.start_history({CareerHub});
}

// menu_title_team_list(screen): "GT2 TEAM", the list of teams, page 0x13. The ticker names
// the selected team.
extern "C" void menu_title_team_list(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.song(team_song);
    const auto first_team = [&] { return title.gt2() ? 0 : gt1_teams; };
    if (!title.same_title()) {
        const int32_t first = first_team();
        title.series_words(Lower::gt2_team, Lower::gt1_team);
        title.upper_text(title.team_name(int32_t(frame.call(menu_next_page_line, title.part(Screen::menu))) + first));
    }
    title.lower_names_line(false);
    title.upper_names_line(true);
    const int32_t first = first_team();
    for (int32_t i = 0; i < int32_t(frame.call(career_series_team_count)); ++i) title.upper_line_name(title.team_name(first + i), i);
}

// menu_title_team_pages(screen): "GT2 TEAM" for one team: its offer and its cars, pages 0x12
// and 0x14.
extern "C" void menu_title_team_pages(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.song(team_song);
    if (!title.same_title()) {
        title.series_words(Lower::gt2_team, Lower::gt1_team);
        title.upper_text(frame.call(career_team_name, MEM_W(0, selected_team)));
    }
    title.upper_names_line(false);
    title.lower_names_line(false);
}

// menu_title_track_unused(screen): "GT2 TRACK" with the ticker "test". No page uses it.
extern "C" void menu_title_track_unused(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const Title title = title_of(rdram, frame, ctx->r4);
    constexpr gpr test = address(0x8009E1B8);
    title.words({Upper::gt2, Lower::gt2_track}, {Upper::gt1, Lower::gt1_track});
    title.upper_text(test);
    title.upper_names_line(false);
    title.lower_names_line(false);
}

// menu_title_event_list(screen): "GT2 EVENTS", the list of events, page 0x15. The ticker names
// the selected event.
extern "C" void menu_title_event_list(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.words({Upper::gt2, Lower::gt2_events}, {Upper::gt1, Lower::gt1_events});
    title.lower_names_line(false);
    title.set(Screen::upper_left, title.gt2() ? 0x60 : 0x55);
    title.set(Screen::lower_left, lower_word_left);
    const auto name = [&](int32_t index) { return frame.call(career_event_name, frame.call(career_series_event, career, index)); };
    title.upper_text(name(0));
    title.upper_names_line(true);
    for (int32_t i = 0; i < int32_t(frame.call(career_series_event_count)); ++i) title.upper_line_name(name(i), i);
}

// menu_title_event(screen): "EVENT RACE", the event and its retirement, pages 0x17 and
// 0x19. The ticker names the event.
extern "C" void menu_title_event(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.series_song();
    title.words({Upper::gt2_event, Lower::race}, {Upper::gt1_event, Lower::gt1_race});
    title.set(Screen::upper_left, event_word_left);
    title.set(Screen::lower_left, lower_word_left);
    title.upper_names_line(false);
    title.lower_names_line(false);
    if (title.same_title()) return;
    title.upper_text(title.event_name());
    title.start_history({EventPage});
}

// menu_title_finished_event(screen): "EVENT COMPLETE", page 0x18 after the last race.
extern "C" void menu_title_finished_event(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.song(WinSong);
    title.words({Upper::gt2_event, Lower::gt2_complete}, {Upper::gt1_event, Lower::gt1_complete});
    title.set(Screen::upper_left, event_word_left);
    title.set(Screen::lower_left, lower_word_left);
    title.upper_names_line(false);
    title.lower_names_line(false);
    if (!title.same_title()) title.upper_text(title.event_name());
    title.start_history({EventWon});
}

// menu_title_game_records(screen): "GAME RECORDS", page 0x0B. The ticker names the selected
// course.
extern "C" void menu_title_game_records(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.lines_title({Upper::game, Lower::records}, 0x87);
}

// menu_title_quick_race(screen): "QUICK RACE", page 0x09.
extern "C" void menu_title_quick_race(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.words({Upper::quick, Lower::race});
    title.set(Screen::upper_left, 0x89);
    title.lower_names_line(false);
    title.upper_names_line(true);
    const int32_t first = title.first_line();
    title.upper_text(title.line_text(first));
    title.name_lines(first);
    title.show_selected_line();
}

// menu_title_car_select(screen): "CAR SELECT" outside the career, pages 0x1C, 0x1F and 0x25.
// The ticker shows the series of the list.
extern "C" void menu_title_car_select(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const Title title = title_of(rdram, frame, ctx->r4);
    constexpr gpr gt2_cars = address(0x8009E1C0), gt1_cars = address(0x8009E1CC); // "GT2 Cars", "GT1 Cars"
    title.words({Upper::car, Lower::select});
    title.lower_names_line(false);
    title.set(Screen::upper_left, 0x65);
    title.upper_names_line(false);
    title.upper_text(frame.call(menu_car_lists_show_gt2, title.part(Screen::menu)) != 0 ? gt2_cars : gt1_cars);
}

// menu_title_track_select(screen): "TRACK SELECT", pages 0x04, 0x1D, 0x26 and 0x2A. The ticker
// names the selected course.
extern "C" void menu_title_track_select(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.lines_title({Upper::track, Lower::select}, 0x97);
}

// menu_title_time_attack(screen): "TIME ATTACK", page 0x1E.
extern "C" void menu_title_time_attack(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.lines_title({Upper::time, Lower::attack}, 0x73);
    title.show_selected_line();
}

// menu_title_ghost_list(screen): "SELECT GHOST", page 0x20.
extern "C" void menu_title_ghost_list(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.plain({Upper::select, Lower::ghost});
}

// menu_title_ghost_race(screen): "RACE GHOST", page 0x23. When a ghost was just loaded, this
// page takes the place of the loading page in the history.
extern "C" void menu_title_ghost_race(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.lines_title({Upper::race, Lower::ghost}, 0x7B);
    title.show_selected_line();
    const gpr previous = title.history(title.get(Screen::depth) - 1);
    if (int32_t(MEM_W(0, previous)) == LoadGhost) MEM_W(0, previous) = GhostPage;
}

// menu_title_load_ghost(screen): "LOAD GHOST", page 0x21.
extern "C" void menu_title_load_ghost(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.plain({Upper::load, Lower::ghost});
}

// menu_title_save_ghost(screen): "SAVE GHOST", page 0x22.
extern "C" void menu_title_save_ghost(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.plain({Upper::gt2_save, Lower::ghost});
}

// menu_title_arcade_race(screen): "ARCADE RACE", page 0x24. Going back leads to the quick race.
extern "C" void menu_title_arcade_race(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.plain({Upper::arcade, Lower::race});
    title.start_history({MainPage, QuickRace, ArcadePage});
    title.set(Screen::depth, 2);
}

// menu_title_replay_list(screen): "VIEW REPLAY", page 0x27.
extern "C" void menu_title_replay_list(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.plain({Upper::view, Lower::gt2_replay});
}

// menu_title_load_replay(screen): "LOAD REPLAY", page 0x28.
extern "C" void menu_title_load_replay(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.plain({Upper::load, Lower::gt2_replay});
}

// menu_title_save_replay(screen): "SAVE REPLAY", page 0x29.
extern "C" void menu_title_save_replay(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.words({Upper::gt2_save, Lower::gt2_replay}, {Upper::gt1_save, Lower::gt1_replay});
    title.lower_names_line(false);
    title.upper_names_line(false);
}

// menu_title_versus_race(screen): "VERSUS RACE", page 0x02.
extern "C" void menu_title_versus_race(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.plain({Upper::versus, Lower::race});
    title.start_history({VersusPage});
}

// menu_title_versus_settings(screen): "VERSUS SETTINGS", page 0x03.
extern "C" void menu_title_versus_settings(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.plain({Upper::versus, Lower::settings});
}

// menu_title_versus_first_car(screen): "1P CAR SELECT", page 0x07.
extern "C" void menu_title_versus_first_car(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const Title title = title_of(rdram, frame, ctx->r4);
    constexpr gpr caption = address(0x8009E240); // "p1 car select"
    title.set(Screen::upper_left, 0x95);
    title.plain({Upper::player_1_car, Lower::select});
    title.upper_text(caption);
}

// menu_title_versus_second_car(screen): "2P CAR SELECT", page 0x08.
extern "C" void menu_title_versus_second_car(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const Title title = title_of(rdram, frame, ctx->r4);
    constexpr gpr caption = address(0x8009E250); // "p2 car select"
    title.set(Screen::upper_left, 0x9F);
    title.plain({Upper::player_2_car, Lower::select});
    title.upper_text(caption);
}

// menu_title_event_preview(screen): "EVENT INFO", page 0x16. The ticker names the event.
extern "C" void menu_title_event_preview(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.words({Upper::gt2_event, Lower::gt2_info}, {Upper::gt1_event, Lower::gt1_info});
    title.set(Screen::upper_left, event_word_left);
    title.lower_names_line(false);
    title.upper_names_line(false);
    title.upper_text(title.event_name());
}
