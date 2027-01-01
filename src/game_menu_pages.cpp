#include "game_save_hooks.h"
#include "game_career_object.h"
#include "game_menu.h"
#include "race_timebase.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_texts.h"

extern "C" {
void cartridge_read(uint8_t*, recomp_context*); // to, ROM start, ROM end, 0: read
void sound_effect_play(uint8_t*, recomp_context*); // channel, sample, volume, pitch: play
void text_draw(uint8_t*, recomp_context*); // text, x, y: draw
void career_car_name(uint8_t*, recomp_context*); // car: name
void career_car_paint(uint8_t*, recomp_context*); // car: palette
void career_car_set_paint(uint8_t*, recomp_context*); // car, palette: set
void career_car_model(uint8_t*, recomp_context*); // car: model
void career_car_team_id(uint8_t*, recomp_context*); // car: team id
void career_car_owner_wants_driver(uint8_t*, recomp_context*); // car: its driver may stay in the team
void career_team_id(uint8_t*, recomp_context*); // team: id
void career_team_select_car(uint8_t*, recomp_context*); // team, index: car
void career_team_set_raced(uint8_t*, recomp_context*); // team, 0: resets its rank
void career_team_set_events_finished(uint8_t*, recomp_context*); // team, 0: resets its cars earned
void career_driver_rank_from_points(uint8_t*, recomp_context*); // championship result: place
void career_track_is_qualified(uint8_t*, recomp_context*); // event round
void career_event_current_track(uint8_t*, recomp_context*); // event: round
void career_event_current_round(uint8_t*, recomp_context*); // event
void career_event_best_cup(uint8_t*, recomp_context*); // event: zero once won
void menu_labels_set_page_lines(uint8_t*, recomp_context*); // menu: sets the page's own lines
void menu_draw_button_list(uint8_t*, recomp_context*); // menu: draws the lines
void menu_labels_list_teams(uint8_t*, recomp_context*); // menu: lists the teams
void menu_list_team_cars(uint8_t*, recomp_context*); // menu: lists the team's cars
void menu_labels_list_career_teams(uint8_t*, recomp_context*); // menu: lists the championship teams
void menu_labels_list_courses(uint8_t*, recomp_context*); // menu: lists the venues
void menu_list_events(uint8_t*, recomp_context*); // menu: lists the events
void car_preview_show_another(uint8_t*, recomp_context*); // preview, car, forwards, animated: change
void car_preview_phase(uint8_t*, recomp_context*); // preview: phase, zero while it moves
void car_preview_request_car(uint8_t*, recomp_context*); // preview, car, load now
void car_preview_move_on_to_car(uint8_t*, recomp_context*); // preview, car
void track_panel_draw(uint8_t*, recomp_context*); // track panel: draw
void track_panel_show_line(uint8_t*, recomp_context*); // track panel, line: select
void track_panel_choice(uint8_t*, recomp_context*); // track panel: layout
void pak_page_load_has_ended(uint8_t*, recomp_context*); // Pak notes: finished
void pak_page_save_has_ended(uint8_t*, recomp_context*); // Pak notes: go back
void pak_page_open(uint8_t*, recomp_context*); // Pak notes: open
void pak_page_confirm_transfer(uint8_t*, recomp_context*); // Pak notes: the message changed
void pak_page_previous_slot(uint8_t*, recomp_context*); // Pak notes: previous
void pak_page_next_slot(uint8_t*, recomp_context*); // Pak notes: next
void pak_page_draw(uint8_t*, recomp_context*); // Pak notes: draw
void career_start_and_apply_name_codes(uint8_t*, recomp_context*); // career, new game: reset
void career_retire_from_event(uint8_t*, recomp_context*); // career: retires
void career_gt1_just_opened(uint8_t*, recomp_context*); // career
void career_set_gt1_just_opened(uint8_t*, recomp_context*); // career, 0
void career_gt1_events_offered(uint8_t*, recomp_context*); // career: a menu offers a GT1 event
void career_leave_team_3(uint8_t*, recomp_context*); // career: team 3's progress
void career_driver(uint8_t*, recomp_context*); // career: championship result
void career_collect_team_news(uint8_t*, recomp_context*); // career
void career_add_joining_news(uint8_t*, recomp_context*); // career, id: join a team
void career_take_car_and_join_team(uint8_t*, recomp_context*); // career, car: set the own car
void career_own_car(uint8_t*, recomp_context*); // career: own car
void career_driver_is_employed(uint8_t*, recomp_context*); // career: a driver is signed
void career_set_driver_employed(uint8_t*, recomp_context*); // career, signed: set
void career_own_team(uint8_t*, recomp_context*); // career: own team
void career_team_by_id(uint8_t*, recomp_context*); // career, index: team
void career_clear_entrants(uint8_t*, recomp_context*); // career
void career_current_event(uint8_t*, recomp_context*); // career: current event
void career_set_current_event(uint8_t*, recomp_context*); // career, index: set the current event
void career_series_event(uint8_t*, recomp_context*); // career, index: event
void career_track_by_id(uint8_t*, recomp_context*); // career, index: track
void career_remember_series(uint8_t*, recomp_context*); // career: keeps the series it was left in
void career_return_to_series(uint8_t*, recomp_context*); // career: continues in its series
void career_start_championship_event(uint8_t*, recomp_context*); // career
void career_setup_championship_race(uint8_t*, recomp_context*); // career, race: championship race setup
void career_setup_test_drive(uint8_t*, recomp_context*); // career: test drive setup
void career_set_first_versus_car(uint8_t*, recomp_context*); // career, model, palette: first versus car
void career_set_second_versus_car(uint8_t*, recomp_context*); // career, model, palette: second versus car
void career_forget_versus_score(uint8_t*, recomp_context*); // career
void career_setup_versus_race(uint8_t*, recomp_context*); // career: versus race setup
void career_load_built_in_ghost(uint8_t*, recomp_context*); // career, line: load a built-in ghost
void career_race_ghost(uint8_t*, recomp_context*); // career: race the ghost
void career_watch_ghost(uint8_t*, recomp_context*); // career: watch the ghost
void career_forget_ghost(uint8_t*, recomp_context*); // career: forgets the ghost
void career_has_ghost_to_save(uint8_t*, recomp_context*); // career
void career_has_replay_to_save(uint8_t*, recomp_context*); // career
void career_setup_quick_race(uint8_t*, recomp_context*); // career: Quick Race setup
void career_load_built_in_replay(uint8_t*, recomp_context*); // career, line: load a built-in replay
void career_select_quick_race_team(uint8_t*, recomp_context*); // career, index: set the Quick Race team
void career_quick_race_team(uint8_t*, recomp_context*); // career: Quick Race team
void career_selected_track_id(uint8_t*, recomp_context*); // career: Quick Race track index
void career_quick_race_car(uint8_t*, recomp_context*); // career: Quick Race car
void career_select_quick_race_car(uint8_t*, recomp_context*); // career, model: set the Quick Race car
void career_select_track(uint8_t*, recomp_context*); // career, index: set the Quick Race track
void career_setup_win_sequence(uint8_t*, recomp_context*); // career, series: play a win sequence
void career_setup_credits(uint8_t*, recomp_context*); // career: play the credits
void details_open_or_close(uint8_t*, recomp_context*); // details, 0
void details_draw(uint8_t*, recomp_context*); // details: draw
void details_fill_for_page(uint8_t*, recomp_context*); // details, line: select
void image_load(uint8_t*, recomp_context*); // sprite, ROM address: load
void image_draw(uint8_t*, recomp_context*); // sprite, x, y, flip x, flip y: draw
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // debug print
}

// The menu's pages: menu_page_draw draws one, menu_page_move_selection moves its
// selection, menu_page_leave leaves it for another and menu_page_open opens it.
// All run on the game thread with the menu in a0.
namespace {
using namespace wdc::menu;
using wdc::career::RaceSetup;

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
constexpr int second_line = 1, third_line = 2;  // of the career hub, closed to a driver without a team
constexpr gpr second_pad_missing =
    address(globals::current_snapshot.address + wdc::timebase::record_bytes + layout::PadRecord::no_controller);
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
    int32_t page() const { return globals::menu_page(rdram); }
    int32_t lines(int of) const { return MEM_W(PageLines::count, page_lines(of)); }
    gpr car() const { return globals::menu_selected_car(rdram); }
    gpr team() const { return globals::menu_selected_team(rdram); }
    // Lists hold one series: teams 0 to 6 or 7 to 14.
    int32_t team_index(int32_t index) const { return MEM_BU(Menu::gt2, menu) != 0 ? index : index + gt1_teams; }
    int32_t career_team_index(int32_t index) const { return globals::career_series(rdram) == 1 ? index : index + gt1_teams; }
    void choose_team(int32_t index) const { globals::menu_selected_team(rdram) = int32_t(frame.call(career_team_by_id, globals::career, index)); }
    void choose_car(int32_t index) const { globals::menu_selected_car(rdram) = int32_t(frame.call(career_team_select_car, team(), index)); }
    void preview_car(bool now) const { frame.call(car_preview_request_car, part(Menu::preview), car(), now); }
    void turn_preview(int32_t forwards) const { frame.call(car_preview_show_another, part(Menu::preview), car(), forwards, 1); }
    void select_details() const { frame.call(details_fill_for_page, part(Menu::details), line()); }
    void select_track() const { frame.call(track_panel_show_line, part(Menu::tracks), line()); }
    // Quick Race and versus: the selected venue's current layout.
    void choose_track() const {
        const gpr layout = frame.call(track_panel_choice, part(Menu::tracks));
        frame.call(career_select_track, globals::career, uint32_t(layout) + uint32_t(line()) * 6);
    }

    void draw_lock(bool offered) const {
        if (!offered && int32_t(frame.call(car_preview_phase, part(Menu::preview))) == 3)
            frame.call(image_draw, part(Menu::lock), 0xB4, 0x82, 0, 0);
    }
    bool settled() const { return get(Menu::transition) == 4; }
    void draw_other_series(int x) const {
        if (frame.call(career_gt1_events_offered, globals::career) != 0 && settled())
            frame.call(text_draw, label(menu, other_series_line), x, 0x11);
    }
    void draw_lines() const { frame.call(menu_draw_button_list, menu); }
    void draw_details() const { frame.call(details_draw, part(Menu::details)); }
    void draw_tracks() const { frame.call(track_panel_draw, part(Menu::tracks)); }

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
        if (frame.call(pak_page_confirm_transfer, notes) != 0) frame.call(details_open_or_close, part(Menu::details), 0);
        return false;
    }
    // Keeps the page and refuses a car the menu does not offer.
    Leave quick_car(int32_t page) const {
        if (offers_drive(rdram, frame, car())) {
            frame.call(career_select_quick_race_car, globals::career, frame.call(career_car_model, car()));
            return Leave::Go;
        }
        if (page == QuickCar) frame.call(sound_effect_play, 6, 0x3F, 0x4000, 0x20000);
        go(page);
        return Leave::Stay;
    }
    void arrive(int32_t to) const;
    void open_pak(int32_t to, bool remember) const {
        if (page() == to) return;
        if (remember) set(Menu::last_page, page());
        if (to == SaveReplay) frame.call(sdk_rmonPrintf_empty, rom_text::prev_screen_is_number_2, page()); // "prev screen is %d\n"
        frame.call(pak_page_open, part(Menu::notes));
    }
};

// The labels' images, plain and disabled, in the colours of the career's series.
void Pages::open_header() const {
    struct Art { int plain_bar, plain_palette, plain_end, disabled_bar, disabled_palette, disabled_end; };
    static constexpr Art gt1{0xA0E800, 0xA0E830, 0xA0E850, 0xA0E8E0, 0xA0E910, 0xA0E930};
    static constexpr Art gt2{0xA0E9B0, 0xA0E9E0, 0xA0EA00, 0xA0EB70, 0xA0EBA0, 0xA0EBC0};
    const Art& art = globals::career_series(rdram) == 0 ? gt1 : gt2;
    frame.call(image_load, part(Menu::plain_bar), art.plain_bar);
    frame.call(cartridge_read, globals::menu_label_palette(rdram), art.plain_palette, art.plain_end, 0);
    frame.call(image_load, part(Menu::disabled_bar), art.disabled_bar);
    frame.call(cartridge_read, globals::menu_disabled_palette(rdram), art.disabled_palette, art.disabled_end, 0);
    frame.call(image_load, part(Menu::disabled_end), art.disabled_end);
    frame.call(image_load, part(Menu::plain_end), art.plain_end);
}

// Lines 5 and 6 replay the win sequences of the series already won.
void Pages::open_options() const {
    const gpr count = ADD32(page_lines(OptionsPage), PageLines::count);
    const auto unfinished = [&](int event) {
        return frame.call(career_event_best_cup, frame.call(career_series_event, globals::career, event)) != 0;
    };
    AT_W(count) = 5;
    if (!unfinished(9)) AT_W(count) = AT_W(count) + 1;
    if (!unfinished(19) && int32_t(frame.call(career_driver_rank_from_points, frame.call(career_driver, globals::career))) == 1)
        AT_W(count) = AT_W(count) + 1;
    if (wdc::cheats::ending(frame.call(career_ending_flag, globals::career)) != 0) AT_W(count) = 7;
    frame.call(menu_labels_set_page_lines, menu);
}

void Pages::open_venues() const {
    frame.call(menu_labels_list_courses, menu);
    const auto track = [&](int32_t index) {
        return offers_track(rdram, frame, frame.call(career_track_by_id, globals::career, index));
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
    frame.call(career_start_and_apply_name_codes, globals::career, 0);
    frame.call(menu_labels_set_page_lines, menu);
    if (frame.call(career_driver_is_employed, globals::career) != 0) return;
    MEM_B(Menu::enabled + second_line, menu) = 0;
    MEM_B(Menu::enabled + third_line, menu) = 0;
    color(frame, label(menu, second_line), dim);
    color(frame, label(menu, third_line), dim);
}

void Pages::open_event() const {
    frame.call(menu_labels_set_page_lines, menu);
    const auto event = [&] { return frame.call(career_current_event, globals::career); };
    const auto round = [&] { return frame.call(career_track_is_qualified, frame.call(career_event_current_track, event())); };
    if (round() != 0) disable(rdram, frame, menu, 1);
    if (frame.call(career_event_current_round, event()) == 0 && round() == 0) disable(rdram, frame, menu, 4);
}

void Pages::open_teams() const {
    frame.call(menu_labels_list_teams, menu);
    const bool gt2 = MEM_BU(Menu::gt2, menu) != 0;
    for (int32_t i = 0; i < (gt2 ? 7 : 8); ++i)
        if (!offers_team(rdram, frame, frame.call(career_team_by_id, globals::career, gt2 ? i : i + gt1_teams)))
            disable(rdram, frame, menu, i);
}

void Pages::open_page() const {
    const auto own_lines = [&] { frame.call(menu_labels_set_page_lines, menu); };
    switch (page()) {
    case MainPage:
        own_lines();
        if (AT_W(second_pad_missing) != 0) disable(rdram, frame, menu, 2);
        break;
    case VersusPage:
        own_lines();
        if (lines(VersusPage) == 5 && frame.call(career_has_replay_to_save, globals::career) == 0) disable(rdram, frame, menu, 1);
        break;
    case VersusTrack: case AttackTrack: case ArcadeTrack: case PracticeTrack: open_venues(); break;
    case FirstVersusCar: case SecondVersusCar: case QuickCar: case AttackCar: case ArcadeCar: open_teams(); break;
    case QuickRace:
        frame.call(career_forget_ghost, globals::career);
        own_lines();
        break;
    case RecordTrack: frame.call(menu_labels_list_courses, menu); break;
    case OptionsPage: open_options(); break;
    case CareerHub: open_career_hub(); break;
    case TeamList: frame.call(menu_labels_list_career_teams, menu); break;
    case TeamCars: frame.call(menu_list_team_cars, menu); break;
    case EventList:
        frame.call(career_set_current_event, globals::career, 0);
        frame.call(menu_list_events, menu);
        break;
    case EventPage: open_event(); break;
    case AttackPage:
        own_lines();
        if (lines(AttackPage) == 5 && frame.call(career_has_ghost_to_save, globals::career) == 0) disable(rdram, frame, menu, 2);
        break;
    case ArcadePage:
        own_lines();
        if (frame.call(career_has_replay_to_save, globals::career) == 0) disable(rdram, frame, menu, 2);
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
        if (frame.call(career_driver_is_employed, globals::career) == 0) {
            frame.call(career_add_joining_news, globals::career, frame.call(career_car_team_id, car()));
            frame.call(career_set_driver_employed, globals::career, 1);
            frame.call(career_take_car_and_join_team, globals::career, car());
            return;
        }
        const int32_t own = int32_t(frame.call(career_car_team_id, frame.call(career_own_car, globals::career)));
        if (int32_t(frame.call(career_car_team_id, car())) == own) {
            go(CareerHub);
            frame.call(career_take_car_and_join_team, globals::career, car());
            return;
        }
        MEM_B(Menu::new_team, menu) = 1;
        MEM_W(PageLines::first, page_lines(TeamMessage)) = 0x8B;
        const bool may_stay = frame.call(career_car_owner_wants_driver, frame.call(career_own_car, globals::career)) != 0;
        MEM_W(PageLines::count, page_lines(TeamMessage)) = may_stay ? 2 : 1 /* "leave", "stay" */;
        frame.call(career_collect_team_news, globals::career);
        frame.call(career_add_joining_news, globals::career, frame.call(career_car_team_id, car()));
    } else if (line() == 1) {
        MEM_W(RaceSetup::models, globals::next_race) = int32_t(frame.call(career_car_model, car()));
        MEM_W(RaceSetup::paints, globals::next_race) = int32_t(frame.call(career_car_paint, car()));
        frame.call(career_setup_test_drive, globals::career);
    }
}

void Pages::join_team() const {
    if (MEM_BU(Menu::new_team, menu) == 0) return;
    if (line() != 0) return go(CareerHub);
    const auto own_team = [&] { return frame.call(career_own_team, globals::career); };
    if (int32_t(frame.call(career_team_id, own_team())) == 3) frame.call(career_leave_team_3, globals::career);
    frame.call(career_team_set_raced, own_team(), 0);
    frame.call(career_team_set_events_finished, own_team(), 0);
    frame.call(career_set_driver_employed, globals::career, 1);
    frame.call(career_take_car_and_join_team, globals::career, car());
    MEM_B(Menu::new_team, menu) = 0;
    set_page_lines(rdram, TeamMessage, 0x8A, 1);
    frame.call(sdk_rmonPrintf_empty, rom_text::swaped_teams); // "swaped teams\n"
}

// What the chosen line does as its page closes. It may redirect `to`.
Pages::Leave Pages::leave(int32_t& to) const {
    const auto redirect = [&](int32_t page) { return [&, page] { go(page); to = page; }; };
    const auto race = [&](int kind) { globals::next_race_kind(rdram) = kind; };
    const auto career_menu = [&] { set_page_lines(rdram, ChampionshipPage, 5, 3); };
    switch (page()) {
    case MainPage:
        if (line() == 3) { // training: one player, the first car and track
            for (int field : {RaceSetup::models, RaceSetup::slots, RaceSetup::layout, RaceSetup::mirrored, RaceSetup::reversed,
                     RaceSetup::laps, RaceSetup::replay, RaceSetup::event, RaceSetup::round, RaceSetup::catch_up})
                MEM_W(field, globals::next_race) = 0;
            MEM_W(RaceSetup::humans, globals::next_race) = 1;
            MEM_W(RaceSetup::cars, globals::next_race) = 1;
            MEM_W(RaceSetup::course, globals::next_race) = 5;
            race(7);
        }
        break;
    case ChampionshipPage:
        if (lines(ChampionshipPage) == 3 && line() == 0) frame.call(career_return_to_series, globals::career);
        break;
    case VersusPage:
        if (lines(VersusPage) == 5 && line() == 0) frame.call(career_setup_versus_race, globals::career);
        break;
    case VersusOptions:
        if (line() == 3) {
            frame.call(career_forget_versus_score, globals::career);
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
        const gpr model = frame.call(career_car_model, car()), palette = frame.call(career_car_paint, car());
        frame.call(first ? career_set_first_versus_car : career_set_second_versus_car, globals::career, model, palette);
        // The second player starts with another paint.
        if (first) frame.call(career_car_set_paint, car(), int32_t(uint32_t(frame.call(career_car_paint, car())) + 1) % 3);
        else frame.call(career_setup_versus_race, globals::career);
        break;
    }
    case QuickRace:
        if (line() == 1) race(8);
        else if (line() == 2) race(5);
        else if (line() == 3) race(3);
        break;
    case OptionsPage:
        if (line() == 4) frame.call(career_setup_credits, globals::career);
        else if (line() == 5 || line() == 6) frame.call(career_setup_win_sequence, globals::career, line() - 5);
        break;
    case NewGame:
        frame.call(career_start_and_apply_name_codes, globals::career, 1);
        wdc::saves::hooks::call(wdc::saves::hooks::career_began, rdram);
        career_menu();
        break;
    case LoadGame:
        if (pak_done(pak_page_load_has_ended, redirect(CareerHub))) {
            wdc::saves::hooks::call(wdc::saves::hooks::career_loaded, rdram, frame);
            career_menu();
        }
        break;
    case CareerHub:
        if (line() + 1 == lines(CareerHub)) {
            frame.call(career_remember_series, globals::career);
            globals::career_series(rdram) = 1;
        }
        break;
    case CarOffer: decide_car(); break;
    case EventList:
        frame.call(career_clear_entrants, globals::career);
        frame.call(career_set_current_event, globals::career, line());
        frame.call(career_start_championship_event, globals::career);
        break;
    case EventPreview: frame.call(career_setup_championship_race, globals::career, 10); break;
    case EventPage:
        if (line() == 5) return Leave::Stay;
        if (line() >= 0 && line() <= 2) frame.call(career_setup_championship_race, globals::career, line());
        else if (line() == 3) race(10);
        break;
    case ConfirmRetire:
        if (line() == 1) frame.call(career_retire_from_event, globals::career);
        break;
    case SaveGame: case SaveRecords: case SaveGhost: case SaveReplay:
        pak_done(pak_page_save_has_ended, [&] {
            frame.call(sdk_rmonPrintf_empty, rom_text::prev_screen_is_number, get(Menu::last_page)); // "prev screen is %d\n"
            redirect(get(Menu::last_page))();
        });
        break;
    case QuickCar:
        if (quick_car(QuickCar) == Leave::Stay) return Leave::Stay;
        frame.call(sdk_rmonPrintf_empty, rom_text::car_set); // "car set\n"
        break;
    case AttackCar: case ArcadeCar: return quick_car(page());
    case AttackTrack: case ArcadeTrack: case PracticeTrack:
        frame.call(career_forget_ghost, globals::career);
        choose_track();
        frame.call(career_setup_quick_race, globals::career);
        break;
    case AttackPage:
        if (lines(AttackPage) == 5 && line() == 0) frame.call(career_setup_quick_race, globals::career);
        break;
    case GhostList:
        if (line() > 0) frame.call(career_load_built_in_ghost, globals::career, line());
        break;
    case LoadGhost: pak_done(pak_page_load_has_ended, redirect(GhostPage)); break;
    case GhostPage:
        if (line() == 0) {
            frame.call(career_race_ghost, globals::career);
        } else {
            frame.call(career_watch_ghost, globals::career);
            frame.call(sdk_rmonPrintf_empty, rom_text::we_are_going_to_view_the_ghost); // "we are going to view the ghost\n"
        }
        break;
    case ArcadePage:
        if (line() == 0) frame.call(career_setup_quick_race, globals::career);
        break;
    case ReplayList:
        if (line() > 0) frame.call(career_load_built_in_replay, globals::career, line());
        break;
    case LoadReplay: pak_done(pak_page_load_has_ended, redirect(ExitPage)); break;
    case TeamMessage: join_team(); break;
    }
    return Leave::Go;
}

// Prepares the next page while the old one is still current.
void Pages::arrive(int32_t to) const {
    const auto quick_race_car = [&] { return frame.call(career_quick_race_car, globals::career); };
    switch (to) {
    case VersusPage:
        if (page() == MainPage) set_page_lines(rdram, VersusPage, 0x8F, 3);
        break;
    case VersusTrack: case AttackTrack: case ArcadeTrack: case PracticeTrack: {
        const int32_t track = int32_t(frame.call(career_selected_track_id, globals::career));
        set(Menu::track, track);
        frame.call(sdk_rmonPrintf_empty, rom_text::track_is_number, track); // "track is %d\n"
        break;
    }
    case FirstVersusCar:
        choose_team(team_index(0));
        choose_car(0);
        preview_car(false);
        break;
    case SecondVersusCar: turn_preview(1); break;
    case QuickRace:
        globals::menu_selected_car(rdram) = int32_t(quick_race_car());
        choose_team(int32_t(frame.call(career_car_team_id, car())));
        frame.call(sdk_rmonPrintf_empty, rom_text::going_to_custom_screen); // "going to custom screen\n"
        preview_car(page() == MainPage);
        break;
    case LoadGame: case LoadGhost: case LoadReplay: open_pak(to, false); break;
    case SaveGame: case SaveRecords: case SaveGhost: case SaveReplay: open_pak(to, true); break;
    case CareerHub:
        if (frame.call(career_gt1_just_opened, globals::career) != 0) {
            globals::career_series(rdram) = 0;
            frame.call(career_set_gt1_just_opened, globals::career, 0);
        }
        if (frame.call(career_driver_is_employed, globals::career) != 0) {
            const auto own_car = [&] { return frame.call(career_own_car, globals::career); };
            frame.call(car_preview_request_car, part(Menu::preview), own_car(), 1);
            const gpr name = frame.call(career_car_name, own_car());
            frame.call(sdk_rmonPrintf_empty, rom_text::should_load_car_text, name); // "should load car %s\n"
        }
        break;
    case CarOffer:
        if (page() == TeamCars && !offers_car(rdram, frame, frame.call(career_team_select_car, team(), line())))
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
        frame.call(car_preview_move_on_to_car, part(Menu::preview), car());
        break;
    case AttackPage:
        if (page() == QuickRace) set_page_lines(rdram, AttackPage, 0x63, 2);
        if (page() != GhostResult) break;
        set_page_lines(rdram, AttackPage, 0x60, 5);
        [[fallthrough]];
    case ArcadePage:
        if (page() == GhostResult) frame.call(car_preview_request_car, part(Menu::preview), quick_race_car(), 1);
        break;
    case TeamMessage:
        if (page() != TeamMessage && page() != CarOffer) frame.call(career_collect_team_news, globals::career);
        break;
    }
}
}

extern "C" void menu_page_draw(uint8_t* rdram, recomp_context* ctx) {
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
        if (pages.settled()) frame.call(pak_page_draw, pages.part(Menu::notes));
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
extern "C" void menu_page_move_selection(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = ctx->r4;
    const int32_t forwards = ctx->r5 & 0xFF;
    wdc_require_guest_range(menu, Menu::bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    const Pages pages{rdram, frame, menu};
    if (frame.call(car_preview_phase, pages.part(Menu::preview)) == 0) return;
    const auto enabled = [&] { return MEM_BU(Menu::enabled + pages.line(), menu) != 0; };
    if (pages.get(Menu::count) != 0) {
        if (pages.get(Menu::count) >= 2) frame.call(sound_effect_play, 6, 0x3E, 0x4000, 0x20000);
        color(frame, label(menu, pages.line()), enabled() ? light : dim);
        const int32_t count = pages.get(Menu::count);
        do pages.set(Menu::selected, (pages.line() + (forwards ? 1 : count - 1)) % count);
        while (!enabled());
    }
    switch (pages.page()) {
    case VersusOptions: case VersusTrack: case SettingsPage: case GhostList: case ReplayList: pages.select_track(); break;
    case FirstVersusCar: case SecondVersusCar: case QuickCar: case AttackCar: case ArcadeCar:
        frame.call(career_select_quick_race_team, globals::career, pages.team_index(pages.line()));
        globals::menu_selected_team(rdram) = int32_t(frame.call(career_quick_race_team, globals::career));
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
        frame.call(forwards ? pak_page_next_slot : pak_page_previous_slot, pages.part(Menu::notes));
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
        frame.call(career_set_current_event, globals::career, pages.line());
        pages.select_track();
        pages.select_details();
        break;
    }
}

// Opens the page at `next_page`: its header, lines and first selection.
extern "C" void menu_page_open(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = ctx->r4;
    wdc_require_guest_range(menu, Menu::bytes, 4);
    const Frame frame(rdram, ctx, 0x70);
    const Pages pages{rdram, frame, menu};
    globals::menu_page(rdram) = pages.get(Menu::next_page);
    for (int i = 0; i < Menu::most_labels; ++i) MEM_B(Menu::enabled + i, menu) = 1;
    pages.open_header();
    pages.open_page();

    pages.set(Menu::selected, 0);
    if (MEM_BU(Menu::restore, menu) != 0) {
        MEM_B(Menu::restore, menu) = 0;
        pages.set(Menu::selected, pages.get(Menu::remembered));
    }
    const int32_t page = pages.page();
    if (page == CareerHub && MEM_BU(Menu::enabled + second_line, menu) != 0) pages.set(Menu::selected, 1);
    if (page == FirstVersusCar || page == SecondVersusCar) {
        const int32_t teams = MEM_BU(Menu::gt2, menu) != 0 ? 7 : 8;
        for (int32_t i = 0; i < teams; ++i) {
            if (int32_t(frame.call(career_team_id, pages.team())) != pages.team_index(i)) continue;
            pages.set(Menu::selected, i);
            break;
        }
    }
    pages.select_details();
    pages.select_track();
}

// Leaves the current page for page a1. A refused choice keeps the page.
extern "C" void menu_page_leave(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = ctx->r4;
    int32_t to = int32_t(ctx->r5);
    wdc_require_guest_range(menu, Menu::bytes, 4);
    const Frame frame(rdram, ctx, 0x38);
    const Pages pages{rdram, frame, menu};
    if (pages.leave(to) == Pages::Leave::Go) pages.arrive(to);
}
