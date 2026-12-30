#include "game_screen.h"
#include "guest_globals.h"

extern "C" {
void sound_effect_play(uint8_t*, recomp_context*); // channel, sample, volume, pitch: play a sound once
void career_car_paint(uint8_t*, recomp_context*); // car: its paint, 0 to 2
void career_car_set_paint(uint8_t*, recomp_context*); // car, paint: set
void career_car_team_id(uint8_t*, recomp_context*); // car: the id of its team
void career_team_select_car(uint8_t*, recomp_context*); // team, index: select a car and return it
void career_team_select_next_car(uint8_t*, recomp_context*); // team: select the next car and return it
void career_team_select_previous_car(uint8_t*, recomp_context*); // team: select the previous car and return it
void career_team_selected_car_index(uint8_t*, recomp_context*); // team: which of its cars is selected
void career_driver_name(uint8_t*, recomp_context*); // driver: its name
void career_event_next_round(uint8_t*, recomp_context*); // event: move to the next round
void menu_page_leave(uint8_t*, recomp_context*); // menu, page: leave the current page for it
void car_preview_show_another(uint8_t*, recomp_context*); // preview, car, forwards, again: change
void car_preview_phase(uint8_t*, recomp_context*); // preview: its phase
void car_preview_repaint(uint8_t*, recomp_context*); // preview, paint: repaint the car
void car_preview_request_car(uint8_t*, recomp_context*); // preview, car, again: load
void car_preview_show_or_leave_for_page(uint8_t*, recomp_context*); // preview, page: come or go for it
void track_panel_show_line(uint8_t*, recomp_context*); // tracks panel, line: show
void track_panel_move_right(uint8_t*, recomp_context*); // tracks panel: next picture or value
void track_panel_move_left(uint8_t*, recomp_context*); // tracks panel: previous picture or value
void pak_page_load_has_ended(uint8_t*, recomp_context*); // Pak notes: whether the read has finished
void pak_page_save_has_ended(uint8_t*, recomp_context*); // Pak notes: whether the write has finished
void pak_page_repair_selected(uint8_t*, recomp_context*); // Pak notes: repair a damaged Pak
void pak_page_take_back_overwrite_question(uint8_t*, recomp_context*); // Pak notes: take a question back, if one is shown
void pak_page_previous_port(uint8_t*, recomp_context*); // Pak notes: previous Pak
void pak_page_next_port(uint8_t*, recomp_context*); // Pak notes: next Pak
void career_start_under_name(uint8_t*, recomp_context*); // career, name: starts its driver
void career_driver(uint8_t*, recomp_context*); // career: driver
void career_own_car(uint8_t*, recomp_context*); // career: own car
void career_driver_is_employed(uint8_t*, recomp_context*); // career: a driver is signed
void career_team_by_id(uint8_t*, recomp_context*); // career, id: team
void career_current_event(uint8_t*, recomp_context*); // career: current event
void career_car_by_model(uint8_t*, recomp_context*); // career, model: car
void career_first_versus_car(uint8_t*, recomp_context*); // career, out paint: the first versus car's model
void career_select_quick_race_team(uint8_t*, recomp_context*); // career, id: set the Quick Race team
void career_quick_race_team(uint8_t*, recomp_context*); // career: Quick Race team
void career_quick_race_car(uint8_t*, recomp_context*); // career: Quick Race car
void career_select_track(uint8_t*, recomp_context*); // career, index: set the Quick Race track
void career_race_select_flag(uint8_t*, recomp_context*); // career: the race select cheat is on
void details_scroll_down(uint8_t*, recomp_context*); // details: scroll on
void details_scroll_up(uint8_t*, recomp_context*); // details: scroll back
void details_fill_for_page(uint8_t*, recomp_context*); // details, line: select
}

// What the buttons do to the menu. src/game_screen_input.cpp decides which
// button counts, src/game_menu_pages.cpp what a line does. Game thread; a0 is
// the menu.
namespace {
using namespace wdc::screen;

// A line of the menus: s32 the page it leads to, u8 "only the lines change",
// u32 its text. The table has 180 of them.
constexpr uint32_t entry_bytes = 12;
constexpr int entry_page = 0, entry_lines_only = 4, entry_text = 8;
constexpr int entry_limit = 181; // the ROM's own, one too high

constexpr int lines_only = 0x17AC;               // u8: the next page keeps the titles
constexpr int flashing = 0x17AE, flash_age = 0x179C; // u8, s32: the selected bar, src/game_menu_art.cpp
constexpr int preview_showing = 3;               // its phase, src/game_menu_preview.cpp
constexpr int paints = 3;
constexpr int back_sound = 0x3C, accept_sound = 0x3D, move_sound = 0x3E;

void play(const Frame& frame, int sample) { frame.call(sound_effect_play, 6, sample, 0x4000, 0x20000); }

gpr menu_argument(recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Menu::bytes, 4);
    return ctx->r4;
}
gpr page_entry(int32_t index) {
    const gpr entry = address(globals::menu_page_entries.address + uint32_t(index) * entry_bytes);
    wdc_require_guest_range(entry, entry_bytes, 4);
    return entry;
}

bool lists_teams(int32_t page) {
    return page == FirstVersusCar || page == SecondVersusCar || page == QuickCar || page == AttackCar || page == ArcadeCar;
}
bool shows_paks(int32_t page) {
    return page == LoadGame || page == SaveGame || page == SaveRecords || page == LoadGhost || page == SaveGhost ||
        page == LoadReplay || page == SaveReplay;
}

// Left takes the next car but the previous track or value.
void turn(uint8_t* rdram, recomp_context* ctx, bool left) {
    const gpr menu = menu_argument(ctx);
    const Frame frame(rdram, ctx, 0x20);
    const gpr preview = ADD32(menu, Menu::preview), details = ADD32(menu, Menu::details), tracks = ADD32(menu, Menu::tracks);
    const auto line = [&] { return int32_t(MEM_W(Menu::selected, menu)); };
    const int32_t page = globals::menu_page(rdram);
    if (lists_teams(page)) {
        if (int32_t(frame.call(car_preview_phase, preview)) != preview_showing) return;
        play(frame, move_sound);
        const auto team = [&] { return globals::menu_selected_team(rdram); };
        globals::menu_selected_car(rdram) = frame.call(left ? career_team_select_next_car : career_team_select_previous_car, team());
        frame.call(details_fill_for_page, details, frame.call(career_team_selected_car_index, team()));
        frame.call(track_panel_show_line, tracks, line());
        frame.call(car_preview_show_another, preview, globals::menu_selected_car(rdram), left, 0);
        return;
    }
    if (shows_paks(page)) {
        frame.call(left ? pak_page_previous_port : pak_page_next_port, ADD32(menu, Menu::notes));
        return;
    }
    switch (page) {
    case RecordTrack: case AttackTrack: case ArcadeTrack: case PracticeTrack:
        frame.call(left ? track_panel_move_left : track_panel_move_right, tracks);
        frame.call(details_fill_for_page, details, line());
        break;
    case VersusOptions: case VersusTrack: case SettingsPage: case EventList:
        frame.call(left ? track_panel_move_left : track_panel_move_right, tracks);
        break;
    }
}

void call_part(uint8_t* rdram, recomp_context* ctx, recomp_func_t* function, int part) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(function, ADD32(ctx->r4, part));
}
}

// menu_show_other_series(menu): R, after the screen has changed the career's series:
// selects that series' first team. The car lists change to the other series
// themselves and show its first car.
extern "C" void menu_show_other_series(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = menu_argument(ctx);
    const Frame frame(rdram, ctx, 0x18);
    const int32_t page = globals::menu_page(rdram);
    if (page == TeamList) {
        const int first = globals::career_series(rdram) == 1 ? 0 : gt1_teams;
        globals::menu_selected_team(rdram) = frame.call(career_team_by_id, globals::career, first);
    } else if (lists_teams(page)) {
        const bool gt2 = MEM_BU(Menu::gt2, menu) == 0;
        MEM_B(Menu::gt2, menu) = gt2;
        frame.call(career_select_quick_race_team, globals::career, gt2 ? 0 : gt1_teams);
        const gpr team = frame.call(career_quick_race_team, globals::career);
        globals::menu_selected_team(rdram) = team;
        const gpr car = frame.call(career_team_select_car, team, 0);
        globals::menu_selected_car(rdram) = car;
        frame.call(car_preview_show_another, ADD32(menu, Menu::preview), car, 1, 0);
    }
}

// menu_scroll_details_on(menu): C down: scrolls the details on.
extern "C" void menu_scroll_details_on(uint8_t* rdram, recomp_context* ctx) {
    call_part(rdram, ctx, details_scroll_down, Menu::details);
}

// menu_scroll_details_back(menu): C up: scrolls the details back.
extern "C" void menu_scroll_details_back(uint8_t* rdram, recomp_context* ctx) {
    call_part(rdram, ctx, details_scroll_up, Menu::details);
}

// menu_move_left(menu): left: the team's next car, the previous track,
// layout, setting or event round, or the previous Pak.
extern "C" void menu_move_left(uint8_t* rdram, recomp_context* ctx) {
    turn(rdram, ctx, true);
}

// menu_move_right(menu): right: the team's previous car, the next track,
// layout, setting or event round, or the next Pak.
extern "C" void menu_move_right(uint8_t* rdram, recomp_context* ctx) {
    turn(rdram, ctx, false);
}

// menu_repaint_car_or_repair_pak(menu): Z: repaints the car shown, or repairs a damaged Pak.
// With the race select cheat it moves the event to its next round.
extern "C" void menu_repaint_car_or_repair_pak(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = menu_argument(ctx), preview = ADD32(menu, Menu::preview);
    const Frame frame(rdram, ctx, 0x28);
    if (frame.call(career_race_select_flag, globals::career) != 0 && int32_t(globals::menu_page(rdram)) == EventPage) {
        frame.call(career_event_next_round, frame.call(career_current_event, globals::career));
        frame.call(track_panel_show_line, ADD32(menu, Menu::tracks), 0);
    }
    const int32_t page = globals::menu_page(rdram);
    if (shows_paks(page)) {
        frame.call(pak_page_repair_selected, ADD32(menu, Menu::notes));
    } else if (lists_teams(page) || page == CarOffer || page == TeamCars) {
        if (int32_t(frame.call(car_preview_phase, preview)) != preview_showing) return;
        const int32_t paint = frame.call(career_car_paint, globals::menu_selected_car(rdram));
        const int32_t next = int32_t(uint32_t(paint) + 1) % paints;
        frame.call(career_car_set_paint, globals::menu_selected_car(rdram), next);
        frame.call(car_preview_repaint, preview, next);
    }
}

// menu_line_text(menu, index): the text of a line of any page, or an empty
// one past the table. Its limit is one too high: 180 reads the words after it.
extern "C" void menu_line_text(uint8_t* rdram, recomp_context* ctx) {
    const int32_t index = ctx->r5;
    ctx->r2 = index >= entry_limit ? globals::menu_no_text : MEM_W(entry_text, page_entry(index));
}

// menu_next_page_line(menu): the line the next page opens at, or the selected one.
extern "C" void menu_next_page_line(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = menu_argument(ctx);
    ctx->r2 = MEM_BU(Menu::restore, menu) != 0 ? MEM_W(Menu::remembered, menu) : MEM_W(Menu::selected, menu);
}

// menu_car_lists_show_gt2(menu): whether the car lists show the GT2 teams.
extern "C" void menu_car_lists_show_gt2(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(Menu::gt2, menu_argument(ctx));
}

// menu_take_back_pak_question(menu): takes a question of the Pak notes back; 0 if none is shown.
extern "C" void menu_take_back_pak_question(uint8_t* rdram, recomp_context* ctx) {
    call_part(rdram, ctx, pak_page_take_back_overwrite_question, Menu::notes);
}

// menu_pak_read_has_finished(menu): whether the Pak notes have finished reading.
extern "C" void menu_pak_read_has_finished(uint8_t* rdram, recomp_context* ctx) {
    call_part(rdram, ctx, pak_page_load_has_ended, Menu::notes);
}

// menu_pak_write_has_finished(menu): whether the Pak notes have finished writing.
extern "C" void menu_pak_write_has_finished(uint8_t* rdram, recomp_context* ctx) {
    call_part(rdram, ctx, pak_page_save_has_ended, Menu::notes);
}

// menu_go_back(menu, page): goes back to a page. It shows that page's car
// again, and opens at the line that leads to the page it leaves.
extern "C" void menu_go_back(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = menu_argument(ctx), preview = ADD32(menu, Menu::preview);
    const int32_t to = ctx->r5;
    const Frame frame(rdram, ctx, 0x40);
    const auto page = [&] { return int32_t(globals::menu_page(rdram)); };
    frame.call(car_preview_show_or_leave_for_page, preview, to);
    play(frame, back_sound);
    MEM_W(Menu::next_page, menu) = to;
    const int32_t left = page();
    MEM_B(lines_only, menu) = left == ChampionshipPage || left == Page10 || left == CarOffer || left == ConfirmRetire;

    const auto choose_team_of = [&](gpr car) {
        globals::menu_selected_team(rdram) = frame.call(career_team_by_id, globals::career, frame.call(career_car_team_id, car));
    };
    // A car left on the list gives way to the one that was chosen before.
    const auto show_quick_car = [&](int car_page, bool again) {
        const auto car = [&] { return frame.call(career_quick_race_car, globals::career); };
        if (page() == car_page) {
            frame.call(car_preview_show_another, preview, car(), 0, 0);
            choose_team_of(car());
        } else {
            frame.call(car_preview_request_car, preview, car(), again);
        }
    };
    switch (to) {
    case QuickRace: show_quick_car(QuickCar, false); break;
    case ArcadePage: show_quick_car(ArcadeCar, false); break;
    case AttackPage: show_quick_car(AttackCar, true); break;
    case CareerHub:
        if (frame.call(career_driver_is_employed, globals::career) != 0) frame.call(car_preview_request_car, preview, frame.call(career_own_car, globals::career), 0);
        break;
    case FirstVersusCar: {
        const gpr paint = frame.local(0x3C);
        const gpr car = frame.call(career_car_by_model, globals::career, frame.call(career_first_versus_car, globals::career, paint));
        globals::menu_selected_car(rdram) = car;
        choose_team_of(car);
        frame.call(career_car_set_paint, globals::menu_selected_car(rdram), MEM_W(0, paint));
        frame.call(car_preview_show_another, preview, globals::menu_selected_car(rdram), 0, 1);
        break;
    }
    }

    MEM_B(Menu::restore, menu) = 1;
    const gpr range = page_lines(MEM_W(Menu::next_page, menu));
    const int32_t lines = MEM_W(4, range);
    for (int32_t line = 0; line < lines; ++line) {
        if (int32_t(MEM_W(entry_page, page_entry(MEM_W(0, range) + line))) != page()) continue;
        MEM_W(Menu::remembered, menu) = line;
        break;
    }
    switch (page()) {
    case VersusTrack: case AttackTrack: case ArcadeTrack: case PracticeTrack:
        frame.call(career_select_track, globals::career, MEM_W(Menu::track, menu));
        break;
    case LoadGame: case GhostPage: MEM_W(Menu::remembered, menu) = 0; break;
    case ArcadePage: MEM_W(Menu::remembered, menu) = 3; break;
    }
}

// menu_titles_stay(menu): whether the titles stay when the page changes.
extern "C" void menu_titles_stay(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(lines_only, menu_argument(ctx));
}

// menu_accept_line(menu): A: does what the selected line does and returns the
// page to open. When that is another page, the line's bar flashes.
extern "C" void menu_accept_line(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = menu_argument(ctx);
    const Frame frame(rdram, ctx, 0x20);
    const int32_t first = MEM_W(0, page_lines(globals::menu_page(rdram)));
    const gpr entry = page_entry(int32_t(uint32_t(first) + uint32_t(MEM_W(Menu::selected, menu))));
    const int32_t wanted = MEM_W(entry_page, entry);
    MEM_W(Menu::next_page, menu) = wanted;
    MEM_B(lines_only, menu) = MEM_BU(entry_lines_only, entry);
    frame.call(menu_page_leave, menu, wanted);
    const auto next = [&] { return int32_t(MEM_W(Menu::next_page, menu)); };
    frame.call(car_preview_show_or_leave_for_page, ADD32(menu, Menu::preview), next());
    if (next() != int32_t(globals::menu_page(rdram))) {
        play(frame, accept_sound);
        MEM_B(Menu::restore, menu) = 0;
        MEM_B(flashing, menu) = 1;
        MEM_W(flash_age, menu) = 0;
        MEM_W(Menu::remembered, menu) = MEM_W(Menu::selected, menu);
    }
    ctx->r2 = next();
}

// menu_name_new_driver(menu, name): names the driver of a new career.
extern "C" void menu_name_new_driver(uint8_t* rdram, recomp_context* ctx) {
    const gpr name = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(career_start_under_name, globals::career, name);
}

// menu_read_driver_name(menu): the driver's name.
extern "C" void menu_read_driver_name(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(career_driver_name, frame.call(career_driver, globals::career));
}

// menu_car_preview(menu): its car preview.
extern "C" void menu_car_preview(uint8_t*, recomp_context* ctx) {
    ctx->r2 = ADD32(ctx->r4, Menu::preview);
}
