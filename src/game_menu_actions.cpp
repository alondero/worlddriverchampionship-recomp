#include "game_screen.h"

extern "C" {
void func_80044504(uint8_t*, recomp_context*); // channel, sample, volume, pitch: play a sound once
void func_800563D8(uint8_t*, recomp_context*); // car: its paint, 0 to 2
void func_800563E4(uint8_t*, recomp_context*); // car, paint: set
void func_800563FC(uint8_t*, recomp_context*); // car: the id of its team
void func_80056BC0(uint8_t*, recomp_context*); // team, index: select a car and return it
void func_80056BEC(uint8_t*, recomp_context*); // team: select the next car and return it
void func_80056C24(uint8_t*, recomp_context*); // team: select the previous car and return it
void func_80056C58(uint8_t*, recomp_context*); // team: which of its cars is selected
void func_80056D24(uint8_t*, recomp_context*); // driver: its name
void func_800574E4(uint8_t*, recomp_context*); // event: move to the next round
void func_800598F4(uint8_t*, recomp_context*); // menu, page: leave the current page for it
void func_8005BE5C(uint8_t*, recomp_context*); // preview, car, forwards, again: change
void func_8005BFB8(uint8_t*, recomp_context*); // preview: its phase
void func_8005BFEC(uint8_t*, recomp_context*); // preview, paint: repaint the car
void func_8005C038(uint8_t*, recomp_context*); // preview, car, again: load
void func_8005C0E0(uint8_t*, recomp_context*); // preview, page: come or go for it
void func_8005C904(uint8_t*, recomp_context*); // tracks panel, line: show
void func_8005CADC(uint8_t*, recomp_context*); // tracks panel: next picture or value
void func_8005CC1C(uint8_t*, recomp_context*); // tracks panel: previous picture or value
void func_80060A60(uint8_t*, recomp_context*); // Pak notes: whether the read has finished
void func_80060A6C(uint8_t*, recomp_context*); // Pak notes: whether the write has finished
void func_8006157C(uint8_t*, recomp_context*); // Pak notes: repair a damaged Pak
void func_80061630(uint8_t*, recomp_context*); // Pak notes: take a question back, if one is shown
void func_80061C64(uint8_t*, recomp_context*); // Pak notes: previous Pak
void func_80061D68(uint8_t*, recomp_context*); // Pak notes: next Pak
void func_800665BC(uint8_t*, recomp_context*); // career, name: starts its driver
void func_800665DC(uint8_t*, recomp_context*); // career: driver
void func_80066A04(uint8_t*, recomp_context*); // career: own car
void func_80066A10(uint8_t*, recomp_context*); // career: a driver is signed
void func_80066C7C(uint8_t*, recomp_context*); // career, id: team
void func_80066D54(uint8_t*, recomp_context*); // career: current event
void func_800673D0(uint8_t*, recomp_context*); // career, model: car
void func_800682C0(uint8_t*, recomp_context*); // career, out paint: the first versus car's model
void func_80069138(uint8_t*, recomp_context*); // career, id: set the Quick Race team
void func_80069144(uint8_t*, recomp_context*); // career: Quick Race team
void func_800691B0(uint8_t*, recomp_context*); // career: Quick Race car
void func_800691DC(uint8_t*, recomp_context*); // career, index: set the Quick Race track
void func_8006969C(uint8_t*, recomp_context*); // career: the race select cheat is on
void func_80069CE4(uint8_t*, recomp_context*); // details: scroll on
void func_80069D3C(uint8_t*, recomp_context*); // details: scroll back
void func_80069F18(uint8_t*, recomp_context*); // details, line: select
}

// What the buttons do to the menu. src/game_screen_input.cpp decides which
// button counts, src/game_menu_pages.cpp what a line does. Game thread; a0 is
// the menu.
namespace {
using namespace wdc::screen;

// A line of the menus: s32 the page it leads to, u8 "only the lines change",
// u32 its text. The table has 180 of them.
constexpr uint32_t page_entries = 0x80098FB8, entry_bytes = 12;
constexpr int entry_page = 0, entry_lines_only = 4, entry_text = 8;
constexpr int entry_limit = 181; // the ROM's own, one too high
constexpr gpr no_text = address(0x8009F03C); // ""

constexpr int lines_only = 0x17AC;               // u8: the next page keeps the titles
constexpr int flashing = 0x17AE, flash_age = 0x179C; // u8, s32: the selected bar, src/game_menu_art.cpp
constexpr int preview_showing = 3;               // its phase, src/game_menu_preview.cpp
constexpr int paints = 3;
constexpr int back_sound = 0x3C, accept_sound = 0x3D, move_sound = 0x3E;

void play(const Frame& frame, int sample) { frame.call(func_80044504, 6, sample, 0x4000, 0x20000); }

gpr menu_argument(recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Menu::bytes, 4);
    return ctx->r4;
}
gpr page_entry(int32_t index) {
    const gpr entry = address(page_entries + uint32_t(index) * entry_bytes);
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
    const int32_t page = MEM_W(0, current_page);
    if (lists_teams(page)) {
        if (int32_t(frame.call(func_8005BFB8, preview)) != preview_showing) return;
        play(frame, move_sound);
        const auto team = [&] { return MEM_W(0, selected_team); };
        MEM_W(0, selected_car) = frame.call(left ? func_80056BEC : func_80056C24, team());
        frame.call(func_80069F18, details, frame.call(func_80056C58, team()));
        frame.call(func_8005C904, tracks, line());
        frame.call(func_8005BE5C, preview, MEM_W(0, selected_car), left, 0);
        return;
    }
    if (shows_paks(page)) {
        frame.call(left ? func_80061C64 : func_80061D68, ADD32(menu, Menu::notes));
        return;
    }
    switch (page) {
    case RecordTrack: case AttackTrack: case ArcadeTrack: case PracticeTrack:
        frame.call(left ? func_8005CC1C : func_8005CADC, tracks);
        frame.call(func_80069F18, details, line());
        break;
    case VersusOptions: case VersusTrack: case SettingsPage: case EventList:
        frame.call(left ? func_8005CC1C : func_8005CADC, tracks);
        break;
    }
}

void call_part(uint8_t* rdram, recomp_context* ctx, recomp_func_t* function, int part) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(function, ADD32(ctx->r4, part));
}
}

// USA func_80058650(menu): R, after the screen has changed the career's series:
// selects that series' first team. The car lists change to the other series
// themselves and show its first car.
extern "C" void func_80058650(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = menu_argument(ctx);
    const Frame frame(rdram, ctx, 0x18);
    const int32_t page = MEM_W(0, current_page);
    if (page == TeamList) {
        const int first = MEM_W(0, series) == 1 ? 0 : gt1_teams;
        MEM_W(0, selected_team) = frame.call(func_80066C7C, career, first);
    } else if (lists_teams(page)) {
        const bool gt2 = MEM_BU(Menu::gt2, menu) == 0;
        MEM_B(Menu::gt2, menu) = gt2;
        frame.call(func_80069138, career, gt2 ? 0 : gt1_teams);
        const gpr team = frame.call(func_80069144, career);
        MEM_W(0, selected_team) = team;
        const gpr car = frame.call(func_80056BC0, team, 0);
        MEM_W(0, selected_car) = car;
        frame.call(func_8005BE5C, ADD32(menu, Menu::preview), car, 1, 0);
    }
}

// USA func_80058774(menu): C down: scrolls the details on.
extern "C" void func_80058774(uint8_t* rdram, recomp_context* ctx) {
    call_part(rdram, ctx, func_80069CE4, Menu::details);
}

// USA func_80058798(menu): C up: scrolls the details back.
extern "C" void func_80058798(uint8_t* rdram, recomp_context* ctx) {
    call_part(rdram, ctx, func_80069D3C, Menu::details);
}

// USA func_800587BC(menu): left: the team's next car, the previous track,
// layout, setting or event round, or the previous Pak.
extern "C" void func_800587BC(uint8_t* rdram, recomp_context* ctx) {
    turn(rdram, ctx, true);
}

// USA func_800588CC(menu): right: the team's previous car, the next track,
// layout, setting or event round, or the next Pak.
extern "C" void func_800588CC(uint8_t* rdram, recomp_context* ctx) {
    turn(rdram, ctx, false);
}

// USA func_800589DC(menu): Z: repaints the car shown, or repairs a damaged Pak.
// With the race select cheat it moves the event to its next round.
extern "C" void func_800589DC(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = menu_argument(ctx), preview = ADD32(menu, Menu::preview);
    const Frame frame(rdram, ctx, 0x28);
    if (frame.call(func_8006969C, career) != 0 && int32_t(MEM_W(0, current_page)) == EventPage) {
        frame.call(func_800574E4, frame.call(func_80066D54, career));
        frame.call(func_8005C904, ADD32(menu, Menu::tracks), 0);
    }
    const int32_t page = MEM_W(0, current_page);
    if (shows_paks(page)) {
        frame.call(func_8006157C, ADD32(menu, Menu::notes));
    } else if (lists_teams(page) || page == CarOffer || page == TeamCars) {
        if (int32_t(frame.call(func_8005BFB8, preview)) != preview_showing) return;
        const int32_t paint = frame.call(func_800563D8, MEM_W(0, selected_car));
        const int32_t next = int32_t(uint32_t(paint) + 1) % paints;
        frame.call(func_800563E4, MEM_W(0, selected_car), next);
        frame.call(func_8005BFEC, preview, next);
    }
}

// USA func_80058AD0(menu, index): the text of a line of any page, or an empty
// one past the table. Its limit is one too high: 180 reads the words after it.
extern "C" void func_80058AD0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t index = ctx->r5;
    ctx->r2 = index >= entry_limit ? no_text : MEM_W(entry_text, page_entry(index));
}

// USA func_80058B08(menu): the line the next page opens at, or the selected one.
extern "C" void func_80058B08(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = menu_argument(ctx);
    ctx->r2 = MEM_BU(Menu::restore, menu) != 0 ? MEM_W(Menu::remembered, menu) : MEM_W(Menu::selected, menu);
}

// USA func_80058B28(menu): whether the car lists show the GT2 teams.
extern "C" void func_80058B28(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(Menu::gt2, menu_argument(ctx));
}

// USA func_80058B40(menu): takes a question of the Pak notes back; 0 if none is shown.
extern "C" void func_80058B40(uint8_t* rdram, recomp_context* ctx) {
    call_part(rdram, ctx, func_80061630, Menu::notes);
}

// USA func_80058B64(menu): whether the Pak notes have finished reading.
extern "C" void func_80058B64(uint8_t* rdram, recomp_context* ctx) {
    call_part(rdram, ctx, func_80060A60, Menu::notes);
}

// USA func_80058B88(menu): whether the Pak notes have finished writing.
extern "C" void func_80058B88(uint8_t* rdram, recomp_context* ctx) {
    call_part(rdram, ctx, func_80060A6C, Menu::notes);
}

// USA func_80058BAC(menu, page): goes back to a page. It shows that page's car
// again, and opens at the line that leads to the page it leaves.
extern "C" void func_80058BAC(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = menu_argument(ctx), preview = ADD32(menu, Menu::preview);
    const int32_t to = ctx->r5;
    const Frame frame(rdram, ctx, 0x40);
    const auto page = [&] { return int32_t(MEM_W(0, current_page)); };
    frame.call(func_8005C0E0, preview, to);
    play(frame, back_sound);
    MEM_W(Menu::next_page, menu) = to;
    const int32_t left = page();
    MEM_B(lines_only, menu) = left == ChampionshipPage || left == Page10 || left == CarOffer || left == ConfirmRetire;

    const auto choose_team_of = [&](gpr car) {
        MEM_W(0, selected_team) = frame.call(func_80066C7C, career, frame.call(func_800563FC, car));
    };
    // A car left on the list gives way to the one that was chosen before.
    const auto show_quick_car = [&](int car_page, bool again) {
        const auto car = [&] { return frame.call(func_800691B0, career); };
        if (page() == car_page) {
            frame.call(func_8005BE5C, preview, car(), 0, 0);
            choose_team_of(car());
        } else {
            frame.call(func_8005C038, preview, car(), again);
        }
    };
    switch (to) {
    case QuickRace: show_quick_car(QuickCar, false); break;
    case ArcadePage: show_quick_car(ArcadeCar, false); break;
    case AttackPage: show_quick_car(AttackCar, true); break;
    case CareerHub:
        if (frame.call(func_80066A10, career) != 0) frame.call(func_8005C038, preview, frame.call(func_80066A04, career), 0);
        break;
    case FirstVersusCar: {
        const gpr paint = frame.local(0x3C);
        const gpr car = frame.call(func_800673D0, career, frame.call(func_800682C0, career, paint));
        MEM_W(0, selected_car) = car;
        choose_team_of(car);
        frame.call(func_800563E4, MEM_W(0, selected_car), MEM_W(0, paint));
        frame.call(func_8005BE5C, preview, MEM_W(0, selected_car), 0, 1);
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
        frame.call(func_800691DC, career, MEM_W(Menu::track, menu));
        break;
    case LoadGame: case GhostPage: MEM_W(Menu::remembered, menu) = 0; break;
    case ArcadePage: MEM_W(Menu::remembered, menu) = 3; break;
    }
}

// USA func_80058F9C(menu): whether the titles stay when the page changes.
extern "C" void func_80058F9C(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(lines_only, menu_argument(ctx));
}

// USA func_80058FA8(menu): A: does what the selected line does and returns the
// page to open. When that is another page, the line's bar flashes.
extern "C" void func_80058FA8(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = menu_argument(ctx);
    const Frame frame(rdram, ctx, 0x20);
    const int32_t first = MEM_W(0, page_lines(MEM_W(0, current_page)));
    const gpr entry = page_entry(int32_t(uint32_t(first) + uint32_t(MEM_W(Menu::selected, menu))));
    const int32_t wanted = MEM_W(entry_page, entry);
    MEM_W(Menu::next_page, menu) = wanted;
    MEM_B(lines_only, menu) = MEM_BU(entry_lines_only, entry);
    frame.call(func_800598F4, menu, wanted);
    const auto next = [&] { return int32_t(MEM_W(Menu::next_page, menu)); };
    frame.call(func_8005C0E0, ADD32(menu, Menu::preview), next());
    if (next() != int32_t(MEM_W(0, current_page))) {
        play(frame, accept_sound);
        MEM_B(Menu::restore, menu) = 0;
        MEM_B(flashing, menu) = 1;
        MEM_W(flash_age, menu) = 0;
        MEM_W(Menu::remembered, menu) = MEM_W(Menu::selected, menu);
    }
    ctx->r2 = next();
}

// USA func_80059890(menu, name): names the driver of a new career.
extern "C" void func_80059890(uint8_t* rdram, recomp_context* ctx) {
    const gpr name = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_800665BC, career, name);
}

// USA func_800598B8(menu): the driver's name.
extern "C" void func_800598B8(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80056D24, frame.call(func_800665DC, career));
}

// USA func_800598E8(menu): its car preview.
extern "C" void func_800598E8(uint8_t*, recomp_context* ctx) {
    ctx->r2 = ADD32(ctx->r4, Menu::preview);
}
