#include "game_menu.h"
#include "race_timebase.h"

extern "C" {
void func_80002060(uint8_t*, recomp_context*); // to, ROM start, ROM end, 0: read
void func_80044504(uint8_t*, recomp_context*); // channel, sample, volume, pitch: play
void func_80051028(uint8_t*, recomp_context*); // text, x, y: draw
void func_800563BC(uint8_t*, recomp_context*); // car: name
void func_800563D8(uint8_t*, recomp_context*); // car: palette
void func_800563E4(uint8_t*, recomp_context*); // car, palette: set
void func_800563F0(uint8_t*, recomp_context*); // car: model
void func_800563FC(uint8_t*, recomp_context*); // car: team id
void func_80056610(uint8_t*, recomp_context*); // car: its driver may stay in the team
void func_80056968(uint8_t*, recomp_context*); // team: id
void func_80056BC0(uint8_t*, recomp_context*); // team, index: car
void func_80056C8C(uint8_t*, recomp_context*); // team, 0: resets its rank
void func_80056CB0(uint8_t*, recomp_context*); // team, 0: resets its cars earned
void func_80056DE0(uint8_t*, recomp_context*); // championship result: place
void func_80057288(uint8_t*, recomp_context*); // event round
void func_800574CC(uint8_t*, recomp_context*); // event: round
void func_80057514(uint8_t*, recomp_context*); // event
void func_80057624(uint8_t*, recomp_context*); // event: zero once won
void func_8005A888(uint8_t*, recomp_context*); // menu: sets the page's own lines
void func_8005A9E8(uint8_t*, recomp_context*); // menu: draws the lines
void func_8005AC94(uint8_t*, recomp_context*); // menu: lists the teams
void func_8005AE44(uint8_t*, recomp_context*); // menu: lists the team's cars
void func_8005AFB0(uint8_t*, recomp_context*); // menu: lists the championship teams
void func_8005B134(uint8_t*, recomp_context*); // menu: lists the venues
void func_8005B218(uint8_t*, recomp_context*); // menu: lists the events
void func_8005BE5C(uint8_t*, recomp_context*); // preview, car, forwards, animated: change
void func_8005BFB8(uint8_t*, recomp_context*); // preview: phase, zero while it moves
void func_8005C038(uint8_t*, recomp_context*); // preview, car, load now
void func_8005C0BC(uint8_t*, recomp_context*); // preview, car
void func_8005C7E4(uint8_t*, recomp_context*); // track panel: draw
void func_8005C904(uint8_t*, recomp_context*); // track panel, line: select
void func_8005CD58(uint8_t*, recomp_context*); // track panel: layout
void func_80060A60(uint8_t*, recomp_context*); // Pak notes: finished
void func_80060A6C(uint8_t*, recomp_context*); // Pak notes: go back
void func_80060AB4(uint8_t*, recomp_context*); // Pak notes: open
void func_8006166C(uint8_t*, recomp_context*); // Pak notes: the message changed
void func_80061A0C(uint8_t*, recomp_context*); // Pak notes: previous
void func_80061B30(uint8_t*, recomp_context*); // Pak notes: next
void func_80061E6C(uint8_t*, recomp_context*); // Pak notes: draw
void func_80065928(uint8_t*, recomp_context*); // career, new game: reset
void func_8006616C(uint8_t*, recomp_context*); // career: retires
void func_800664C4(uint8_t*, recomp_context*); // career
void func_800664D0(uint8_t*, recomp_context*); // career, 0
void func_800664F4(uint8_t*, recomp_context*); // career: a menu offers a GT1 event
void func_8006649C(uint8_t*, recomp_context*); // career: team 3's progress
void func_800665DC(uint8_t*, recomp_context*); // career: championship result
void func_80066674(uint8_t*, recomp_context*); // career
void func_800668CC(uint8_t*, recomp_context*); // career, id: join a team
void func_80066980(uint8_t*, recomp_context*); // career, car: set the own car
void func_80066A04(uint8_t*, recomp_context*); // career: own car
void func_80066A10(uint8_t*, recomp_context*); // career: a driver is signed
void func_80066A1C(uint8_t*, recomp_context*); // career, signed: set
void func_80066C30(uint8_t*, recomp_context*); // career: own team
void func_80066C7C(uint8_t*, recomp_context*); // career, index: team
void func_80066CB8(uint8_t*, recomp_context*); // career
void func_80066D54(uint8_t*, recomp_context*); // career: current event
void func_80066DA0(uint8_t*, recomp_context*); // career, index: set the current event
void func_80066DAC(uint8_t*, recomp_context*); // career, index: event
void func_800673FC(uint8_t*, recomp_context*); // career, index: track
void func_80067484(uint8_t*, recomp_context*); // career: keeps the series it was left in
void func_80067498(uint8_t*, recomp_context*); // career: continues in its series
void func_80067DA8(uint8_t*, recomp_context*); // career
void func_80067F94(uint8_t*, recomp_context*); // career, race: championship race setup
void func_80068260(uint8_t*, recomp_context*); // career: test drive setup
void func_800682B0(uint8_t*, recomp_context*); // career, model, palette: first versus car
void func_800682D4(uint8_t*, recomp_context*); // career, model, palette: second versus car
void func_800682F8(uint8_t*, recomp_context*); // career
void func_80068398(uint8_t*, recomp_context*); // career: versus race setup
void func_80068774(uint8_t*, recomp_context*); // career, line: load a built-in ghost
void func_800688F8(uint8_t*, recomp_context*); // career: race the ghost
void func_800689F0(uint8_t*, recomp_context*); // career: watch the ghost
void func_80068A40(uint8_t*, recomp_context*); // career: forgets the ghost
void func_80068A90(uint8_t*, recomp_context*); // career
void func_80068A9C(uint8_t*, recomp_context*); // career
void func_80068AA8(uint8_t*, recomp_context*); // career: Quick Race setup
void func_80068EE4(uint8_t*, recomp_context*); // career, line: load a built-in replay
void func_80069138(uint8_t*, recomp_context*); // career, index: set the Quick Race team
void func_80069144(uint8_t*, recomp_context*); // career: Quick Race team
void func_800691A4(uint8_t*, recomp_context*); // career: Quick Race track index
void func_800691B0(uint8_t*, recomp_context*); // career: Quick Race car
void func_800691D0(uint8_t*, recomp_context*); // career, model: set the Quick Race car
void func_800691DC(uint8_t*, recomp_context*); // career, index: set the Quick Race track
void func_800691E8(uint8_t*, recomp_context*); // career, series: play a win sequence
void func_8006924C(uint8_t*, recomp_context*); // career: play the credits
void func_80069E18(uint8_t*, recomp_context*); // details, 0
void func_80069E30(uint8_t*, recomp_context*); // details: draw
void func_80069F18(uint8_t*, recomp_context*); // details, line: select
void func_8006C958(uint8_t*, recomp_context*); // sprite, ROM address: load
void func_8006CCD4(uint8_t*, recomp_context*); // sprite, x, y, flip x, flip y: draw
void func_8006F63C(uint8_t*, recomp_context*); // debug print
}

// The menu's pages: func_80057FD4 draws one, func_8005821C moves its
// selection, func_800598F4 leaves it for another and func_8005906C opens it.
// All run on the game thread with the menu in a0.
namespace {
using namespace wdc::menu;

// Named after their lines; a page without one is named after what leads there.
enum Page : int32_t {
    MainPage = 0x00, ChampionshipPage = 0x01, VersusPage = 0x02, VersusOptions = 0x03, VersusTrack = 0x04,
    FirstVersusCar = 0x07, SecondVersusCar = 0x08, QuickRace = 0x09, RecordTrack = 0x0B, OptionsPage = 0x0C,
    SettingsPage = 0x0D, NewGame = 0x0E, GhostResult = 0x0F, LoadGame = 0x10, CareerHub = 0x11,
    CarOffer = 0x12, TeamList = 0x13, TeamCars = 0x14, EventList = 0x15, EventPreview = 0x16,
    EventPage = 0x17, ConfirmRetire = 0x19, SaveGame = 0x1A, SaveRecords = 0x1B, QuickCar = 0x1C,
    AttackTrack = 0x1D, AttackPage = 0x1E, AttackCar = 0x1F, GhostList = 0x20, LoadGhost = 0x21,
    SaveGhost = 0x22, GhostPage = 0x23, ArcadePage = 0x24, ArcadeCar = 0x25, ArcadeTrack = 0x26,
    ReplayList = 0x27, LoadReplay = 0x28, SaveReplay = 0x29, PracticeTrack = 0x2A, TeamMessage = 0x2B,
    ExitPage = 0x2D,
};
constexpr gpr second_pad_missing =
    address(wdc::timebase::current_snapshot + wdc::timebase::record_bytes + 0x28);
constexpr int other_series_line = 9; // Quick Race's hint that the other series exists
constexpr int last_venue = 9;

struct Pages {
    uint8_t* rdram;
    const Frame& frame;
    gpr menu;

    gpr part(int offset) const { return ADD32(menu, offset); }
    int32_t get(int field) const { return MEM_W(field, menu); }
    void set(int field, int32_t value) const { MEM_W(field, menu) = value; }
    int32_t line() const { return get(Menu::selected); }
    int32_t page() const { return MEM_W(0, current_page); }
    int32_t lines(int of) const { return MEM_W(4, page_lines(of)); }
    gpr car() const { return MEM_W(0, selected_car); }
    gpr team() const { return MEM_W(0, selected_team); }
    // Lists hold one series: teams 0 to 6 or 7 to 14.
    int32_t team_index(int32_t index) const { return MEM_BU(Menu::gt2, menu) != 0 ? index : index + gt1_teams; }
    int32_t career_team_index(int32_t index) const { return MEM_W(0, series) == 1 ? index : index + gt1_teams; }
    void choose_team(int32_t index) const { MEM_W(0, selected_team) = int32_t(frame.call(func_80066C7C, career, index)); }
    void choose_car(int32_t index) const { MEM_W(0, selected_car) = int32_t(frame.call(func_80056BC0, team(), index)); }
    void preview_car(bool now) const { frame.call(func_8005C038, part(Menu::preview), car(), now); }
    void turn_preview(int32_t forwards) const { frame.call(func_8005BE5C, part(Menu::preview), car(), forwards, 1); }
    void select_details() const { frame.call(func_80069F18, part(Menu::details), line()); }
    void select_track() const { frame.call(func_8005C904, part(Menu::tracks), line()); }
    // Quick Race and versus: the selected venue's current layout.
    void choose_track() const {
        const gpr layout = frame.call(func_8005CD58, part(Menu::tracks));
        frame.call(func_800691DC, career, uint32_t(layout) + uint32_t(line()) * 6);
    }

    void draw_lock(bool offered) const {
        if (!offered && int32_t(frame.call(func_8005BFB8, part(Menu::preview))) == 3)
            frame.call(func_8006CCD4, part(Menu::lock), 0xB4, 0x82, 0, 0);
    }
    bool settled() const { return get(Menu::transition) == 4; }
    void draw_other_series(int x) const {
        if (frame.call(func_800664F4, career) != 0 && settled())
            frame.call(func_80051028, label(menu, other_series_line), x, 0x11);
    }
    void draw_lines() const { frame.call(func_8005A9E8, menu); }
    void draw_details() const { frame.call(func_80069E30, part(Menu::details)); }
    void draw_tracks() const { frame.call(func_8005C7E4, part(Menu::tracks)); }

    void open_header() const;
    void open_options() const;
    void open_venues() const;
    void open_career_hub() const;
    void open_event() const;
    void open_teams() const;
    void open_page() const;

    enum class Leave { Stay, Go };
    Leave leave(int32_t& to) const;
    void decide_car() const;
    void join_team() const;
    void go(int32_t to) const { set(Menu::next_page, to); }
    // A Pak screen: goes to `to` when done, or shows its new message.
    bool pak_done(recomp_func_t* done, auto&& action) const {
        const gpr notes = part(Menu::notes);
        if (frame.call(done, notes) != 0) {
            action();
            return true;
        }
        if (frame.call(func_8006166C, notes) != 0) frame.call(func_80069E18, part(Menu::details), 0);
        return false;
    }
    // Keeps the page and refuses a car the menu does not offer.
    Leave quick_car(int32_t page) const {
        if (offers_drive(rdram, frame, car())) {
            frame.call(func_800691D0, career, frame.call(func_800563F0, car()));
            return Leave::Go;
        }
        if (page == QuickCar) frame.call(func_80044504, 6, 0x3F, 0x4000, 0x20000);
        go(page);
        return Leave::Stay;
    }
    void arrive(int32_t to) const;
    void open_pak(int32_t to, bool remember) const {
        if (page() == to) return;
        if (remember) set(Menu::last_page, page());
        if (to == SaveReplay) frame.call(func_8006F63C, address(0x8009F0B8), page()); // "prev screen is %d\n"
        frame.call(func_80060AB4, part(Menu::notes));
    }
};

// The title band and separator of the career's series.
void Pages::open_header() const {
    struct Art { int title, title_palette, title_shade, bar, bar_palette, bar_shade; };
    static constexpr Art gt1{0xA0E800, 0xA0E830, 0xA0E850, 0xA0E8E0, 0xA0E910, 0xA0E930};
    static constexpr Art gt2{0xA0E9B0, 0xA0E9E0, 0xA0EA00, 0xA0EB70, 0xA0EBA0, 0xA0EBC0};
    constexpr gpr title_palette = address(0x800DF920), bar_palette = address(0x800DF928);
    const Art& art = MEM_W(0, series) == 0 ? gt1 : gt2;
    frame.call(func_8006C958, part(Menu::title), art.title);
    frame.call(func_80002060, MEM_W(0, title_palette), art.title_palette, art.title_shade, 0);
    frame.call(func_8006C958, part(Menu::bar), art.bar);
    frame.call(func_80002060, MEM_W(0, bar_palette), art.bar_palette, art.bar_shade, 0);
    frame.call(func_8006C958, part(Menu::bar_shade), art.bar_shade);
    frame.call(func_8006C958, part(Menu::title_shade), art.title_shade);
}

// Lines 5 and 6 replay the win sequences of the series already won.
void Pages::open_options() const {
    const gpr count = ADD32(page_lines(OptionsPage), 4);
    const auto unfinished = [&](int event) {
        return frame.call(func_80057624, frame.call(func_80066DAC, career, event)) != 0;
    };
    MEM_W(0, count) = 5;
    if (!unfinished(9)) MEM_W(0, count) = MEM_W(0, count) + 1;
    if (!unfinished(19) && int32_t(frame.call(func_80056DE0, frame.call(func_800665DC, career))) == 1)
        MEM_W(0, count) = MEM_W(0, count) + 1;
    if (wdc::cheats::ending(frame.call(func_800696A8, career)) != 0) MEM_W(0, count) = 7;
    frame.call(func_8005A888, menu);
}

void Pages::open_venues() const {
    frame.call(func_8005B134, menu);
    const auto track = [&](int32_t index) {
        return offers_track(rdram, frame, frame.call(func_800673FC, career, index));
    };
    for (int32_t venue = 0; venue < get(Menu::count) - 1; ++venue) {
        bool offered = false;
        for (int i = 0; i < 6; ++i) offered |= track(venue * 6 + i);
        if (!offered) disable(rdram, frame, menu, venue);
    }
    bool offered = false;
    for (int i = 0; i < 4; ++i) {
        offered |= track(last_venue * 6 + i);
        if (!offered) disable(rdram, frame, menu, last_venue);
    }
}

void Pages::open_career_hub() const {
    set_page_lines(rdram, TeamMessage, 0x8A, 1);
    frame.call(func_80065928, career, 0);
    frame.call(func_8005A888, menu);
    if (frame.call(func_80066A10, career) != 0) return;
    MEM_B(Menu::enabled + 1, menu) = 0;
    MEM_B(Menu::enabled + 2, menu) = 0;
    color(frame, label(menu, 1), dim);
    color(frame, label(menu, 2), dim);
}

void Pages::open_event() const {
    frame.call(func_8005A888, menu);
    const auto event = [&] { return frame.call(func_80066D54, career); };
    const auto round = [&] { return frame.call(func_80057288, frame.call(func_800574CC, event())); };
    if (round() != 0) disable(rdram, frame, menu, 1);
    if (frame.call(func_80057514, event()) == 0 && round() == 0) disable(rdram, frame, menu, 4);
}

void Pages::open_teams() const {
    frame.call(func_8005AC94, menu);
    const bool gt2 = MEM_BU(Menu::gt2, menu) != 0;
    for (int32_t i = 0; i < (gt2 ? 7 : 8); ++i)
        if (!offers_team(rdram, frame, frame.call(func_80066C7C, career, gt2 ? i : i + gt1_teams)))
            disable(rdram, frame, menu, i);
}

void Pages::open_page() const {
    const auto own_lines = [&] { frame.call(func_8005A888, menu); };
    switch (page()) {
    case MainPage:
        own_lines();
        if (MEM_W(0, second_pad_missing) != 0) disable(rdram, frame, menu, 2);
        break;
    case VersusPage:
        own_lines();
        if (lines(VersusPage) == 5 && frame.call(func_80068A9C, career) == 0) disable(rdram, frame, menu, 1);
        break;
    case VersusTrack: case AttackTrack: case ArcadeTrack: case PracticeTrack: open_venues(); break;
    case FirstVersusCar: case SecondVersusCar: case QuickCar: case AttackCar: case ArcadeCar: open_teams(); break;
    case QuickRace:
        frame.call(func_80068A40, career);
        own_lines();
        break;
    case RecordTrack: frame.call(func_8005B134, menu); break;
    case OptionsPage: open_options(); break;
    case CareerHub: open_career_hub(); break;
    case TeamList: frame.call(func_8005AFB0, menu); break;
    case TeamCars: frame.call(func_8005AE44, menu); break;
    case EventList:
        frame.call(func_80066DA0, career, 0);
        frame.call(func_8005B218, menu);
        break;
    case EventPage: open_event(); break;
    case AttackPage:
        own_lines();
        if (lines(AttackPage) == 5 && frame.call(func_80068A90, career) == 0) disable(rdram, frame, menu, 2);
        break;
    case ArcadePage:
        own_lines();
        if (frame.call(func_80068A9C, career) == 0) disable(rdram, frame, menu, 2);
        break;
    default:
        own_lines();
        break;
    }
}

// "accept offer" signs a new driver, changes the car within the team, or asks
// on the next page whether to leave the team. "test drive" starts one.
void Pages::decide_car() const {
    if (line() == 0) {
        if (frame.call(func_80066A10, career) == 0) {
            frame.call(func_800668CC, career, frame.call(func_800563FC, car()));
            frame.call(func_80066A1C, career, 1);
            frame.call(func_80066980, career, car());
            return;
        }
        const int32_t own = int32_t(frame.call(func_800563FC, frame.call(func_80066A04, career)));
        if (int32_t(frame.call(func_800563FC, car())) == own) {
            go(CareerHub);
            frame.call(func_80066980, career, car());
            return;
        }
        MEM_B(Menu::new_team, menu) = 1;
        MEM_W(0, page_lines(TeamMessage)) = 0x8B;
        const bool may_stay = frame.call(func_80056610, frame.call(func_80066A04, career)) != 0;
        MEM_W(4, page_lines(TeamMessage)) = may_stay ? 2 : 1 /* "leave", "stay" */;
        frame.call(func_80066674, career);
        frame.call(func_800668CC, career, frame.call(func_800563FC, car()));
    } else if (line() == 1) {
        MEM_W(8, race_config) = int32_t(frame.call(func_800563F0, car()));
        MEM_W(0x28, race_config) = int32_t(frame.call(func_800563D8, car()));
        frame.call(func_80068260, career);
    }
}

void Pages::join_team() const {
    if (MEM_BU(Menu::new_team, menu) == 0) return;
    if (line() != 0) return go(CareerHub);
    const auto own_team = [&] { return frame.call(func_80066C30, career); };
    if (int32_t(frame.call(func_80056968, own_team())) == 3) frame.call(func_8006649C, career);
    frame.call(func_80056C8C, own_team(), 0);
    frame.call(func_80056CB0, own_team(), 0);
    frame.call(func_80066A1C, career, 1);
    frame.call(func_80066980, career, car());
    MEM_B(Menu::new_team, menu) = 0;
    set_page_lines(rdram, TeamMessage, 0x8A, 1);
    frame.call(func_8006F63C, address(0x8009F080)); // "swaped teams\n"
}

// What the chosen line does as its page closes. It may redirect `to`.
Pages::Leave Pages::leave(int32_t& to) const {
    const auto redirect = [&](int32_t page) { return [&, page] { go(page); to = page; }; };
    const auto race = [&](int kind) { MEM_W(race_kind, race_config) = kind; };
    const auto career_menu = [&] { set_page_lines(rdram, ChampionshipPage, 5, 3); };
    switch (page()) {
    case MainPage:
        if (line() == 3) { // training: one player, the first car and track
            for (int field : {0x08, 0x48, 0x74, 0x78, 0x7C, 0x80, 0x88, 0x94, 0x98, 0x9C}) MEM_W(field, race_config) = 0;
            MEM_W(0, race_config) = 1;
            MEM_W(4, race_config) = 1;
            MEM_W(0x70, race_config) = 5;
            race(7);
        }
        break;
    case ChampionshipPage:
        if (lines(ChampionshipPage) == 3 && line() == 0) frame.call(func_80067498, career);
        break;
    case VersusPage:
        if (lines(VersusPage) == 5 && line() == 0) frame.call(func_80068398, career);
        break;
    case VersusOptions:
        if (line() == 3) {
            frame.call(func_800682F8, career);
            select_track();
        }
        break;
    case VersusTrack: choose_track(); break;
    case FirstVersusCar: case SecondVersusCar: {
        const bool first = page() == FirstVersusCar;
        if (!offers_drive(rdram, frame, car())) {
            go(first ? FirstVersusCar : SecondVersusCar);
            return Leave::Stay;
        }
        const gpr model = frame.call(func_800563F0, car()), palette = frame.call(func_800563D8, car());
        frame.call(first ? func_800682B0 : func_800682D4, career, model, palette);
        // The second player starts with another paint.
        if (first) frame.call(func_800563E4, car(), int32_t(uint32_t(frame.call(func_800563D8, car())) + 1) % 3);
        else frame.call(func_80068398, career);
        break;
    }
    case QuickRace:
        if (line() == 1) race(8);
        else if (line() == 2) race(5);
        else if (line() == 3) race(3);
        break;
    case OptionsPage:
        if (line() == 4) frame.call(func_8006924C, career);
        else if (line() == 5 || line() == 6) frame.call(func_800691E8, career, line() - 5);
        break;
    case NewGame:
        frame.call(func_80065928, career, 1);
        career_menu();
        break;
    case LoadGame:
        if (pak_done(func_80060A60, redirect(CareerHub))) career_menu();
        break;
    case CareerHub:
        if (line() + 1 == lines(CareerHub)) {
            frame.call(func_80067484, career);
            MEM_W(0, series) = 1;
        }
        break;
    case CarOffer: decide_car(); break;
    case EventList:
        frame.call(func_80066CB8, career);
        frame.call(func_80066DA0, career, line());
        frame.call(func_80067DA8, career);
        break;
    case EventPreview: frame.call(func_80067F94, career, 10); break;
    case EventPage:
        if (line() == 5) return Leave::Stay;
        if (line() >= 0 && line() <= 2) frame.call(func_80067F94, career, line());
        else if (line() == 3) race(10);
        break;
    case ConfirmRetire:
        if (line() == 1) frame.call(func_8006616C, career);
        break;
    case SaveGame: case SaveRecords: case SaveGhost: case SaveReplay:
        pak_done(func_80060A6C, [&] {
            frame.call(func_8006F63C, address(0x8009F040), get(Menu::last_page)); // "prev screen is %d\n"
            redirect(get(Menu::last_page))();
        });
        break;
    case QuickCar:
        if (quick_car(QuickCar) == Leave::Stay) return Leave::Stay;
        frame.call(func_8006F63C, address(0x8009F074)); // "car set\n"
        break;
    case AttackCar: case ArcadeCar: return quick_car(page());
    case AttackTrack: case ArcadeTrack: case PracticeTrack:
        frame.call(func_80068A40, career);
        choose_track();
        frame.call(func_80068AA8, career);
        break;
    case AttackPage:
        if (lines(AttackPage) == 5 && line() == 0) frame.call(func_80068AA8, career);
        break;
    case GhostList:
        if (line() > 0) frame.call(func_80068774, career, line());
        break;
    case LoadGhost: pak_done(func_80060A60, redirect(GhostPage)); break;
    case GhostPage:
        if (line() == 0) {
            frame.call(func_800688F8, career);
        } else {
            frame.call(func_800689F0, career);
            frame.call(func_8006F63C, address(0x8009F054)); // "we are going to view the ghost\n"
        }
        break;
    case ArcadePage:
        if (line() == 0) frame.call(func_80068AA8, career);
        break;
    case ReplayList:
        if (line() > 0) frame.call(func_80068EE4, career, line());
        break;
    case LoadReplay: pak_done(func_80060A60, redirect(ExitPage)); break;
    case TeamMessage: join_team(); break;
    }
    return Leave::Go;
}

// Prepares the next page while the old one is still current.
void Pages::arrive(int32_t to) const {
    const auto quick_race_car = [&] { return frame.call(func_800691B0, career); };
    switch (to) {
    case VersusPage:
        if (page() == MainPage) set_page_lines(rdram, VersusPage, 0x8F, 3);
        break;
    case VersusTrack: case AttackTrack: case ArcadeTrack: case PracticeTrack: {
        const int32_t track = int32_t(frame.call(func_800691A4, career));
        set(Menu::track, track);
        frame.call(func_8006F63C, address(0x8009F090), track); // "track is %d\n"
        break;
    }
    case FirstVersusCar:
        choose_team(team_index(0));
        choose_car(0);
        preview_car(false);
        break;
    case SecondVersusCar: turn_preview(1); break;
    case QuickRace:
        MEM_W(0, selected_car) = int32_t(quick_race_car());
        choose_team(int32_t(frame.call(func_800563FC, car())));
        frame.call(func_8006F63C, address(0x8009F0A0)); // "going to custom screen\n"
        preview_car(page() == MainPage);
        break;
    case LoadGame: case LoadGhost: case LoadReplay: open_pak(to, false); break;
    case SaveGame: case SaveRecords: case SaveGhost: case SaveReplay: open_pak(to, true); break;
    case CareerHub:
        if (frame.call(func_800664C4, career) != 0) {
            MEM_W(0, series) = 0;
            frame.call(func_800664D0, career, 0);
        }
        if (frame.call(func_80066A10, career) != 0) {
            const auto own_car = [&] { return frame.call(func_80066A04, career); };
            frame.call(func_8005C038, part(Menu::preview), own_car(), 1);
            const gpr name = frame.call(func_800563BC, own_car());
            frame.call(func_8006F63C, address(0x8009F0CC), name); // "should load car %s\n"
        }
        break;
    case CarOffer:
        if (page() == TeamCars && !offers_car(rdram, frame, frame.call(func_80056BC0, team(), line())))
            go(TeamCars);
        break;
    case TeamList: choose_team(career_team_index(0)); break;
    case TeamCars:
        choose_team(career_team_index(line()));
        choose_car(0);
        preview_car(true);
        break;
    case QuickCar: case AttackCar: case ArcadeCar:
        choose_team(team_index(0));
        choose_car(0);
        frame.call(func_8005C0BC, part(Menu::preview), car());
        break;
    case AttackPage:
        if (page() == QuickRace) set_page_lines(rdram, AttackPage, 0x63, 2);
        if (page() != GhostResult) break;
        set_page_lines(rdram, AttackPage, 0x60, 5);
        [[fallthrough]];
    case ArcadePage:
        if (page() == GhostResult) frame.call(func_8005C038, part(Menu::preview), quick_race_car(), 1);
        break;
    case TeamMessage:
        if (page() != TeamMessage && page() != CarOffer) frame.call(func_80066674, career);
        break;
    }
}
}

extern "C" void func_80057FD4(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = ctx->r4;
    wdc_require_guest_range(menu, Menu::bytes, 4);
    const Frame frame(rdram, ctx, 0x30);
    const Pages pages{rdram, frame, menu};
    switch (const int32_t page = pages.page()) {
    case FirstVersusCar: case SecondVersusCar: case QuickCar: case AttackCar: case ArcadeCar:
        pages.draw_lock(offers_drive(rdram, frame, pages.car()));
        pages.draw_other_series(page == FirstVersusCar ? 0xA9 : page == SecondVersusCar ? 0xB3 : 0x78);
        pages.draw_lines();
        pages.draw_details();
        pages.draw_tracks();
        break;
    case TeamCars:
        pages.draw_lock(offers_car(rdram, frame, pages.car()));
        pages.draw_lines();
        pages.draw_details();
        break;
    case LoadGame: case SaveGame: case SaveRecords: case LoadGhost: case SaveGhost: case LoadReplay: case SaveReplay:
        if (pages.settled()) frame.call(func_80061E6C, pages.part(Menu::notes));
        pages.draw_lines();
        pages.draw_details();
        break;
    case EventPreview:
        if (pages.settled()) pages.draw_tracks();
        pages.draw_lines();
        pages.draw_details();
        break;
    default:
        pages.draw_lines();
        pages.draw_tracks();
        pages.draw_details();
        break;
    }
}

// Moves to the next (a1 nonzero) or previous line that is not greyed out.
extern "C" void func_8005821C(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = ctx->r4;
    const int32_t forwards = ctx->r5 & 0xFF;
    wdc_require_guest_range(menu, Menu::bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    const Pages pages{rdram, frame, menu};
    if (frame.call(func_8005BFB8, pages.part(Menu::preview)) == 0) return;
    const auto enabled = [&] { return MEM_BU(Menu::enabled + pages.line(), menu) != 0; };
    if (pages.get(Menu::count) != 0) {
        if (pages.get(Menu::count) >= 2) frame.call(func_80044504, 6, 0x3E, 0x4000, 0x20000);
        color(frame, label(menu, pages.line()), enabled() ? light : dim);
        const int32_t count = pages.get(Menu::count);
        do pages.set(Menu::selected, (pages.line() + (forwards ? 1 : count - 1)) % count);
        while (!enabled());
    }
    switch (pages.page()) {
    case VersusOptions: case VersusTrack: case SettingsPage: case GhostList: case ReplayList: pages.select_track(); break;
    case FirstVersusCar: case SecondVersusCar: case QuickCar: case AttackCar: case ArcadeCar:
        frame.call(func_80069138, career, pages.team_index(pages.line()));
        MEM_W(0, selected_team) = int32_t(frame.call(func_80069144, career));
        pages.choose_car(0);
        pages.select_details();
        pages.select_track();
        pages.turn_preview(forwards);
        break;
    case RecordTrack: case AttackTrack: case ArcadeTrack: case PracticeTrack:
        pages.select_track();
        pages.choose_track();
        pages.select_details();
        break;
    case LoadGame: case SaveGame:
        frame.call(forwards ? func_80061B30 : func_80061A0C, pages.part(Menu::notes));
        break;
    case TeamList:
        pages.choose_team(pages.career_team_index(pages.line()));
        pages.select_details();
        pages.select_track();
        break;
    case TeamCars:
        if (team_cars(rdram, frame, pages.team()) == 1) break;
        pages.choose_car(pages.line());
        pages.select_details();
        pages.turn_preview(forwards);
        break;
    case EventList:
        frame.call(func_80066DA0, career, pages.line());
        pages.select_track();
        pages.select_details();
        break;
    }
}

// Opens the page at `next_page`: its header, lines and first selection.
extern "C" void func_8005906C(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = ctx->r4;
    wdc_require_guest_range(menu, Menu::bytes, 4);
    const Frame frame(rdram, ctx, 0x70);
    const Pages pages{rdram, frame, menu};
    MEM_W(0, current_page) = pages.get(Menu::next_page);
    for (int i = 0; i < 10; ++i) MEM_B(Menu::enabled + i, menu) = 1;
    pages.open_header();
    pages.open_page();

    pages.set(Menu::selected, 0);
    if (MEM_BU(Menu::restore, menu) != 0) {
        MEM_B(Menu::restore, menu) = 0;
        pages.set(Menu::selected, pages.get(Menu::remembered));
    }
    const int32_t page = pages.page();
    if (page == CareerHub && MEM_BU(Menu::enabled + 1, menu) != 0) pages.set(Menu::selected, 1);
    if (page == FirstVersusCar || page == SecondVersusCar) {
        const int32_t teams = MEM_BU(Menu::gt2, menu) != 0 ? 7 : 8;
        for (int32_t i = 0; i < teams; ++i) {
            if (int32_t(frame.call(func_80056968, pages.team())) != pages.team_index(i)) continue;
            pages.set(Menu::selected, i);
            break;
        }
    }
    pages.select_details();
    pages.select_track();
}

// Leaves the current page for page a1. A refused choice keeps the page.
extern "C" void func_800598F4(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = ctx->r4;
    int32_t to = int32_t(ctx->r5);
    wdc_require_guest_range(menu, Menu::bytes, 4);
    const Frame frame(rdram, ctx, 0x38);
    const Pages pages{rdram, frame, menu};
    if (pages.leave(to) == Pages::Leave::Go) pages.arrive(to);
}
