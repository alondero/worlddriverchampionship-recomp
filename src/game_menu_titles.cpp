#include "game_screen.h"

#include <initializer_list>

extern "C" {
void func_80002060(uint8_t*, recomp_context*); // out, ROM start, ROM end, bytes or 0 for all: read
void func_8004F63C(uint8_t*, recomp_context*); // ticker, whether it names the selected line
void func_8004F660(uint8_t*, recomp_context*); // ticker, string, index: set the name of a line
void func_8004F694(uint8_t*, recomp_context*); // ticker, string, font: show
void func_8004F7B8(uint8_t*, recomp_context*); // ticker, index: change to the name of a line
void func_80050030(uint8_t*, recomp_context*); // band, picture: the one to show after its fade
void func_80050BDC(uint8_t*, recomp_context*); // text, slot, string, style: set
void func_80051010(uint8_t*, recomp_context*); // text, blended
void func_80056930(uint8_t*, recomp_context*); // team: name
void func_8005694C(uint8_t*, recomp_context*); // team: owner's name
void func_800573F8(uint8_t*, recomp_context*); // event: name
void func_80058AD0(uint8_t*, recomp_context*); // menu, index: a string of the menu's text table
void func_80058B08(uint8_t*, recomp_context*); // menu: selected line
void func_80058B28(uint8_t*, recomp_context*); // menu: whether its lists show the GT2 teams
void func_800598B8(uint8_t*, recomp_context*); // driver's name
void func_80066908(uint8_t*, recomp_context*); // career: team messages queued
void func_80066914(uint8_t*, recomp_context*); // career: team messages left
void func_80066928(uint8_t*, recomp_context*); // career: team of the next message
void func_80066940(uint8_t*, recomp_context*); // career: the next message
void func_80066958(uint8_t*, recomp_context*); // career: drops the next message
void func_80066BE0(uint8_t*, recomp_context*); // teams in the career's series
void func_80066C7C(uint8_t*, recomp_context*); // career, id: team
void func_80066D54(uint8_t*, recomp_context*); // career: current event
void func_80066DAC(uint8_t*, recomp_context*); // career, index: event
void func_800673C0(uint8_t*, recomp_context*); // events in the career's series
void func_8006C958(uint8_t*, recomp_context*); // sprite, ROM address: load
void func_8006F63C(uint8_t*, recomp_context*); // debug print
}

// The title of each menu page: a word in the upper band, another in the lower
// one and the tickers beside them. func_80053008 calls one of these for the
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
        frame.call(func_80050030, part(Screen::top_title), title.upper);
        frame.call(func_80050030, part(Screen::bottom_title), title.lower);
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

    void upper_names_line(bool names) const { frame.call(func_8004F63C, part(Screen::upper_ticker), names); }
    void lower_names_line(bool names) const { frame.call(func_8004F63C, part(Screen::lower_ticker), names); }
    void upper_text(gpr string) const { frame.call(func_8004F694, part(Screen::upper_ticker), string, small_font); }
    void upper_line_name(gpr string, int32_t line) const {
        frame.call(func_8004F660, part(Screen::upper_ticker), string, line);
    }

    // The page's own lines of the menu's text table.
    gpr lines() const {
        const int32_t page = get(Screen::page);
        wdc_require_guest_index(page, EmptyPage);
        return page_lines(page);
    }
    int32_t first_line() const { return MEM_W(0, lines()); }
    gpr line_text(int32_t index) const { return frame.call(func_80058AD0, part(Screen::menu), index); }
    void name_lines(int32_t first) const {
        for (int32_t i = 0; i < int32_t(MEM_W(4, lines())); ++i) upper_line_name(line_text(first + i), i);
    }
    void show_selected_line() const {
        frame.call(func_8004F7B8, part(Screen::upper_ticker), frame.call(func_80058B08, part(Screen::menu)));
    }
    gpr team_name(int32_t id) const { return frame.call(func_80056930, frame.call(func_80066C7C, career, id)); }
    gpr event_name() const { return frame.call(func_800573F8, frame.call(func_80066D54, career)); }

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

// USA func_80054198(screen): "LOAD GAME", page 0x10.
extern "C" void func_80054198(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.words({Upper::load, Lower::gt2_game});
    title.upper_names_line(false);
    title.lower_names_line(false);
}

// USA func_800541F4(screen): "SAVE GAME", for the career and the records, pages 0x1A and
// 0x1B.
extern "C" void func_800541F4(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.words({Upper::gt2_save, Lower::gt2_game}, {Upper::gt1_save, Lower::gt1_game});
    title.upper_names_line(false);
    title.lower_names_line(false);
}

// USA func_80054278(screen): "GT2 DRIVER", the championship hub, page 0x11. The ticker
// shows the driver's name.
extern "C" void func_80054278(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const Title title = title_of(rdram, frame, ctx->r4);
    if (!title.same_title()) {
        title.series_song();
        title.series_words(Lower::gt2_driver, Lower::gt1_driver);
        title.upper_text(frame.call(func_800598B8));
    }
    title.upper_names_line(false);
    title.lower_names_line(false);
    title.start_history({CareerHub});
}

// USA func_80054368(screen): "GT2 TEAM", the list of teams, page 0x13. The ticker names
// the selected team.
extern "C" void func_80054368(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.song(team_song);
    const auto first_team = [&] { return title.gt2() ? 0 : gt1_teams; };
    if (!title.same_title()) {
        const int32_t first = first_team();
        title.series_words(Lower::gt2_team, Lower::gt1_team);
        title.upper_text(title.team_name(int32_t(frame.call(func_80058B08, title.part(Screen::menu))) + first));
    }
    title.lower_names_line(false);
    title.upper_names_line(true);
    const int32_t first = first_team();
    for (int32_t i = 0; i < int32_t(frame.call(func_80066BE0)); ++i) title.upper_line_name(title.team_name(first + i), i);
}

// USA func_80054548(screen): "GT2 TEAM" for one team: its offer and its cars, pages 0x12
// and 0x14.
extern "C" void func_80054548(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.song(team_song);
    if (!title.same_title()) {
        title.series_words(Lower::gt2_team, Lower::gt1_team);
        title.upper_text(frame.call(func_80056930, MEM_W(0, selected_team)));
    }
    title.upper_names_line(false);
    title.lower_names_line(false);
}

// USA func_80054618(screen): "GT2 TRACK" with the ticker "test". No page uses it.
extern "C" void func_80054618(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const Title title = title_of(rdram, frame, ctx->r4);
    constexpr gpr test = address(0x8009E1B8);
    title.words({Upper::gt2, Lower::gt2_track}, {Upper::gt1, Lower::gt1_track});
    title.upper_text(test);
    title.upper_names_line(false);
    title.lower_names_line(false);
}

// USA func_800546B4(screen): "GT2 EVENTS", the list of events, page 0x15. The ticker names
// the selected event.
extern "C" void func_800546B4(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.words({Upper::gt2, Lower::gt2_events}, {Upper::gt1, Lower::gt1_events});
    title.lower_names_line(false);
    title.set(Screen::upper_left, title.gt2() ? 0x60 : 0x55);
    title.set(Screen::lower_left, lower_word_left);
    const auto name = [&](int32_t index) { return frame.call(func_800573F8, frame.call(func_80066DAC, career, index)); };
    title.upper_text(name(0));
    title.upper_names_line(true);
    for (int32_t i = 0; i < int32_t(frame.call(func_800673C0)); ++i) title.upper_line_name(name(i), i);
}

// USA func_800547EC(screen): "EVENT RACE", the event and its retirement, pages 0x17 and
// 0x19. The ticker names the event.
extern "C" void func_800547EC(uint8_t* rdram, recomp_context* ctx) {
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

// USA func_800548F0(screen): "EVENT COMPLETE", page 0x18 after the last race.
extern "C" void func_800548F0(uint8_t* rdram, recomp_context* ctx) {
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

// USA func_800549E0(screen): "GAME RECORDS", page 0x0B. The ticker names the selected
// course.
extern "C" void func_800549E0(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.lines_title({Upper::game, Lower::records}, 0x87);
}

// USA func_80054AF8(screen): "QUICK RACE", page 0x09.
extern "C" void func_80054AF8(uint8_t* rdram, recomp_context* ctx) {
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

// USA func_80054C24(screen): "CAR SELECT" outside the career, pages 0x1C, 0x1F and 0x25.
// The ticker shows the series of the list.
extern "C" void func_80054C24(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const Title title = title_of(rdram, frame, ctx->r4);
    constexpr gpr gt2_cars = address(0x8009E1C0), gt1_cars = address(0x8009E1CC); // "GT2 Cars", "GT1 Cars"
    title.words({Upper::car, Lower::select});
    title.lower_names_line(false);
    title.set(Screen::upper_left, 0x65);
    title.upper_names_line(false);
    title.upper_text(frame.call(func_80058B28, title.part(Screen::menu)) != 0 ? gt2_cars : gt1_cars);
}

// USA func_80054CC8(screen): "TRACK SELECT", pages 0x04, 0x1D, 0x26 and 0x2A. The ticker
// names the selected course.
extern "C" void func_80054CC8(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.lines_title({Upper::track, Lower::select}, 0x97);
}

// USA func_80054DE0(screen): "TIME ATTACK", page 0x1E.
extern "C" void func_80054DE0(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.lines_title({Upper::time, Lower::attack}, 0x73);
    title.show_selected_line();
}

// USA func_80054F0C(screen): "SELECT GHOST", page 0x20.
extern "C" void func_80054F0C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.plain({Upper::select, Lower::ghost});
}

// USA func_80054F68(screen): "RACE GHOST", page 0x23. When a ghost was just loaded, this
// page takes the place of the loading page in the history.
extern "C" void func_80054F68(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.lines_title({Upper::race, Lower::ghost}, 0x7B);
    title.show_selected_line();
    const gpr previous = title.history(title.get(Screen::depth) - 1);
    if (int32_t(MEM_W(0, previous)) == LoadGhost) MEM_W(0, previous) = GhostPage;
}

// USA func_800550D0(screen): "LOAD GHOST", page 0x21.
extern "C" void func_800550D0(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.plain({Upper::load, Lower::ghost});
}

// USA func_8005512C(screen): "SAVE GHOST", page 0x22.
extern "C" void func_8005512C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.plain({Upper::gt2_save, Lower::ghost});
}

// USA func_80055188(screen): "ARCADE RACE", page 0x24. Going back leads to the quick race.
extern "C" void func_80055188(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.plain({Upper::arcade, Lower::race});
    title.start_history({MainPage, QuickRace, ArcadePage});
    title.set(Screen::depth, 2);
}

// USA func_800551F8(screen): "VIEW REPLAY", page 0x27.
extern "C" void func_800551F8(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.plain({Upper::view, Lower::gt2_replay});
}

// USA func_80055254(screen): "LOAD REPLAY", page 0x28.
extern "C" void func_80055254(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.plain({Upper::load, Lower::gt2_replay});
}

// USA func_800552B0(screen): "SAVE REPLAY", page 0x29.
extern "C" void func_800552B0(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.words({Upper::gt2_save, Lower::gt2_replay}, {Upper::gt1_save, Lower::gt1_replay});
    title.lower_names_line(false);
    title.upper_names_line(false);
}

// USA func_80055760(screen): "VERSUS RACE", page 0x02.
extern "C" void func_80055760(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.plain({Upper::versus, Lower::race});
    title.start_history({VersusPage});
}

// USA func_800557C4(screen): "VERSUS SETTINGS", page 0x03.
extern "C" void func_800557C4(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.plain({Upper::versus, Lower::settings});
}

// USA func_80055820(screen): "1P CAR SELECT", page 0x07.
extern "C" void func_80055820(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const Title title = title_of(rdram, frame, ctx->r4);
    constexpr gpr caption = address(0x8009E240); // "p1 car select"
    title.set(Screen::upper_left, 0x95);
    title.plain({Upper::player_1_car, Lower::select});
    title.upper_text(caption);
}

// USA func_80055894(screen): "2P CAR SELECT", page 0x08.
extern "C" void func_80055894(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const Title title = title_of(rdram, frame, ctx->r4);
    constexpr gpr caption = address(0x8009E250); // "p2 car select"
    title.set(Screen::upper_left, 0x9F);
    title.plain({Upper::player_2_car, Lower::select});
    title.upper_text(caption);
}

// USA func_80055908(screen): "EVENT INFO", page 0x16. The ticker names the event.
extern "C" void func_80055908(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    const Title title = title_of(rdram, frame, ctx->r4);
    title.words({Upper::gt2_event, Lower::gt2_info}, {Upper::gt1_event, Lower::gt1_info});
    title.set(Screen::upper_left, event_word_left);
    title.lower_names_line(false);
    title.upper_names_line(false);
    title.upper_text(title.event_name());
}
