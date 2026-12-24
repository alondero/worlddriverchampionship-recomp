#include "game_screen.h"

extern "C" {
void func_80002060(uint8_t*, recomp_context*); // out, ROM start, ROM end, async: read
void func_800020B0(uint8_t*, recomp_context*); // ROM start: unpacked bytes
void func_80002168(uint8_t*, recomp_context*); // buffer, bytes: unpacker work area
void func_80015108(uint8_t*, recomp_context*); // random seed: set
void func_80015118(uint8_t*, recomp_context*); // the next random number, 27 bits
void func_8003C9DC(uint8_t*, recomp_context*); // bytes: allocate
void func_800441D8(uint8_t*, recomp_context*); // song: start
void func_80044264(uint8_t*, recomp_context*); // whether the started song is loaded
void func_8004F43C(uint8_t*, recomp_context*); // allocates and loads the tickers' art
void func_8004F508(uint8_t*, recomp_context*); // ticker, string, style, direction, y: set up
void func_8004F7D4(uint8_t*, recomp_context*); // ticker: update
void func_8004FC70(uint8_t*, recomp_context*); // allocates the title bands' art
void func_8004FD1C(uint8_t*, recomp_context*); // title band, lower: set up
void func_8004FE4C(uint8_t*, recomp_context*); // title band, picture: load the picture
void func_800502E0(uint8_t*, recomp_context*); // title band: update
void func_800504F8(uint8_t*, recomp_context*); // allocates and loads the bars' art
void func_80050674(uint8_t*, recomp_context*); // separator bar, y: set up
void func_80050710(uint8_t*, recomp_context*); // big, small number slots: load the font
void func_80050810(uint8_t*, recomp_context*); // baby, small, ticker, game, small game slots: load the fonts
void func_80051028(uint8_t*, recomp_context*); // text, x, y: draw
void func_80051114(uint8_t*, recomp_context*); // text, y, centre x (0: the picture's): draw
void func_800532D0(uint8_t*, recomp_context*); // screen: draw the title page
void func_80053328(uint8_t*, recomp_context*); // screen: draw a page with both tickers
void func_800533C8(uint8_t*, recomp_context*); // screen: draw a page with the upper ticker
void func_80053448(uint8_t*, recomp_context*); // screen: draw a page without tickers
void func_80053494(uint8_t*, recomp_context*); // screen: next picture of the name cursor
void func_8005359C(uint8_t*, recomp_context*); // screen: draw the name entry
void func_800538BC(uint8_t*, recomp_context*); // screen: draw a team's message
void func_80053A2C(uint8_t*, recomp_context*); // screen: open the title page
void func_800559BC(uint8_t*, recomp_context*); // screen: one step of its transition
void func_80057690(uint8_t*, recomp_context*); // menu: allocate its art
void func_800577EC(uint8_t*, recomp_context*); // menu, page: load its art and set up
void func_80057BFC(uint8_t*, recomp_context*); // menu: first reset, reads the Controller Pak
void func_80057E18(uint8_t*, recomp_context*); // menu: update
void func_80057FD4(uint8_t*, recomp_context*); // menu: draw
void func_8006912C(uint8_t*, recomp_context*); // career: forgets that it plays a loaded replay
void func_8006C910(uint8_t*, recomp_context*); // sprite, width, height, format
void func_8006C928(uint8_t*, recomp_context*); // sprite, bytes: allocate its image
void func_8006C958(uint8_t*, recomp_context*); // sprite, ROM address: load
void func_8006C9C4(uint8_t*, recomp_context*); // sprite, red, green, blue
void func_8006CA1C(uint8_t*, recomp_context*); // sprite, palette
void func_8006CA58(uint8_t*, recomp_context*); // sprite, one screen line per row
void func_8006CCD4(uint8_t*, recomp_context*); // sprite, x, y, flip x, flip y: draw
void func_8006DA18(uint8_t*, recomp_context*); // sprite, x, y, tiles, tile width, tile height: draw
void func_8006F63C(uint8_t*, recomp_context*); // format, ...: debug print
void wdc_get_count(uint8_t*, recomp_context*); // the CPU's count register
}

// The front end's screen: its memory and art, its update and its drawing.
// src/game_menu_frame.cpp runs it; the screen is always a0.
namespace {
using namespace wdc::screen;

struct Art { int sprite; int32_t rom; };
// In the order in which the ROM allocates them, with the palettes between.
constexpr Art row_backing{Screen::row_backing, 0x9B2790}, cursor{Screen::cursor, 0xA51C10};
constexpr Art wide_ring{Screen::wide_ring, 0xA51CF0}, small_ring{Screen::small_ring, 0xA51EB0};
constexpr Art logo{Screen::logo, 0x9B28C0}, portrait{Screen::portrait, 0xA2BF50};
constexpr Art helmet{Screen::helmet, 0xA104E0}, team_logo{Screen::team_logo, 0xA14300};
constexpr Art flag{Screen::flag, 0xA49730};
constexpr int palette_bytes = 0x200;
constexpr int32_t portrait_palette_rom = 0xA23D40, flag_palette_rom = 0xA4AFC0;
constexpr int rgba16 = 0, i4 = 1, ci8 = 4;

constexpr gpr work_area = address(0x8007ED50);    // s32 pointer
constexpr int work_bytes = 0x20000;
constexpr gpr detail_steps = address(0x8007F748); // how far src/game_car_draw.cpp lowers a car's detail
constexpr gpr random_seed = address(0x8007E700);
constexpr gpr song_order = address(0x80092ED0);   // s32[5]: the race songs in the order they play
constexpr gpr skip_update = address(0x80095688);  // s32: transitions run in every other update

constexpr gpr space_text = address(0x8009E094);   // " "; the ROM holds a copy for each use
constexpr gpr page_message[] = {address(0x8009E074), address(0x8009E084), address(0x8009E0B0)}; // "screen is %d\n"
constexpr int top_bar_y = 60, bottom_bar_y = 175, upper_ticker_y = 32, lower_ticker_y = 196;
constexpr int plain = 0, with_emblem = 2;         // ticker styles

// How long the song of a won event plays, in every other update.
constexpr int win_song_fades = 0x2CC, win_song_ends = 0x2D6;

void swap_words(uint8_t* rdram, gpr first, gpr second) {
    const int32_t kept = MEM_W(0, first);
    MEM_W(0, first) = MEM_W(0, second);
    MEM_W(0, second) = kept;
}
// Moves another song to the first and then to the second place. The seed is
// the CPU's clock, and the game's own random numbers go on as before.
void shuffle_songs(uint8_t* rdram, const Frame& frame) {
    const int32_t kept_seed = MEM_W(0, random_seed);
    frame.call(func_80015108, frame.call(wdc_get_count));
    const auto random = [&](int32_t count) { return (int32_t(frame.call(func_80015118)) >> 23) % count; };
    swap_words(rdram, song_order, ADD32(song_order, (3 + random(2)) * 4));
    swap_words(rdram, ADD32(song_order, 4), ADD32(song_order, (2 + random(3)) * 4));
    frame.call(func_80015108, kept_seed);
}
}

// USA func_80051E18(screen): allocates everything the menus draw with. The
// memory stays theirs until a race loads.
extern "C" void func_80051E18(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    const auto allocate = [&](const Art& art) {
        frame.call(func_8006C928, ADD32(screen, art.sprite), int32_t(frame.call(func_800020B0, art.rom)));
    };
    const auto allocate_palette = [&](int field) {
        MEM_W(field, screen) = frame.call(func_8003C9DC, palette_bytes);
    };
    frame.call(func_8006F63C, address(0x8009E030)); // "Memory Allocation ...\n"
    frame.call(func_80002168, int32_t(MEM_W(0, work_area)), work_bytes);
    frame.call(func_80050710, 5, 0);
    frame.call(func_80050810, 30, 20, 1, 0, 0);
    frame.call(func_800504F8);
    frame.call(func_8004FC70);
    frame.call(func_8004F43C);
    frame.call(func_80057690, ADD32(screen, Screen::menu));
    for (const Art& art : {row_backing, cursor, wide_ring, small_ring, logo, portrait}) allocate(art);
    allocate_palette(Screen::portrait_palette);
    for (const Art& art : {helmet, team_logo, flag}) allocate(art);
    allocate_palette(Screen::flag_palette);
    frame.call(func_8006F63C, address(0x8009E048)); // "Memory Allocation complete\n"
}

// USA func_80051FA8(screen): loads the art and sets up the screen for the
// current page: the title, or the page to return to after a race. The title
// also shuffles the race songs.
extern "C" void func_80051FA8(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x60);
    const View view{rdram, frame, screen};
    const auto print_page = [&](gpr message) { frame.call(func_8006F63C, message, view.page()); };
    const auto picture = [&](int sprite, int width, int height, int format) {
        frame.call(func_8006C910, view.part(sprite), width, height, format);
    };
    const auto tint = [&](int sprite, Color value) {
        frame.call(func_8006C9C4, view.part(sprite), value.red, value.green, value.blue);
    };
    frame.call(func_8006F63C, address(0x8009E064)); // "Screen Init...\n"
    MEM_W(0, detail_steps) = 0;
    for (int i = 0; i < 12; ++i) view.flag(Screen::name + i, 0);
    print_page(page_message[0]);
    frame.call(func_800577EC, view.part(Screen::menu), view.page());
    print_page(page_message[1]);

    for (const Art& art : {row_backing, cursor, wide_ring, small_ring, logo, helmet, team_logo, portrait, flag})
        frame.call(func_8006C958, view.part(art.sprite), art.rom);
    const auto load_palette = [&](int field, int32_t rom) {
        frame.call(func_80002060, view.get(field), rom, rom + palette_bytes, 0);
    };
    load_palette(Screen::portrait_palette, portrait_palette_rom);
    load_palette(Screen::flag_palette, flag_palette_rom);
    picture(Screen::flag, 32, 24, ci8);
    frame.call(func_8006CA1C, view.part(Screen::flag), view.get(Screen::flag_palette));
    picture(Screen::portrait, 64, 64, ci8);
    frame.call(func_8006CA1C, view.part(Screen::portrait), view.get(Screen::portrait_palette));
    picture(Screen::logo, 224, 78, rgba16);
    picture(Screen::row_backing, 304, 22, i4);
    tint(Screen::row_backing, {0, 0, 0});
    picture(Screen::cursor, 32, 62, i4);
    frame.call(func_8006CA58, view.part(Screen::cursor), 1);
    tint(Screen::cursor, {0xFE, 0xD2, 0x52});
    picture(Screen::wide_ring, 48, 55, i4);
    tint(Screen::wide_ring, {0xA0, 0xC3, 0xE5});
    picture(Screen::small_ring, 32, 32, i4);
    tint(Screen::small_ring, {0x96, 0xB4, 0xDC});
    picture(Screen::helmet, 32, 32, rgba16);
    picture(Screen::team_logo, 32, 32, rgba16);

    const gpr top_title = view.part(Screen::top_title), bottom_title = view.part(Screen::bottom_title);
    frame.call(func_8004FD1C, top_title, 0);
    frame.call(func_8004FD1C, bottom_title, 1);
    frame.call(func_8004FE4C, top_title, main_title);
    frame.call(func_8004FE4C, bottom_title, menu_title);
    frame.call(func_80050674, view.part(Screen::top_bar), top_bar_y);
    frame.call(func_80050674, view.part(Screen::bottom_bar), bottom_bar_y);
    frame.call(func_8004F508, view.part(Screen::lower_ticker), space_text, with_emblem, 0, lower_ticker_y);
    view.flag(Screen::transition_frame, 0);
    view.flag(Screen::cursor_waits, 0);
    view.set(Screen::cursor_picture, 0);
    view.set(Screen::page, view.page());
    frame.call(func_8006F63C, address(0x8009E098)); // "Screen Init complete\n"
    print_page(page_message[2]);
    view.set(Screen::song, -1);
    view.set(Screen::wanted_song, MenuSong);
    view.set(Screen::song_updates, 0);

    if (view.page() != TitlePage) {
        view.set(Screen::transition, EnterMenu);
        frame.call(func_8004F508, view.part(Screen::upper_ticker), address(0x8009E0C0), with_emblem, 1, upper_ticker_y);
        return;
    }
    frame.call(func_8006912C, career);
    view.set(Screen::transition, EnterTitle);
    frame.call(func_8004F508, view.part(Screen::upper_ticker), address(0x8009E0C4), plain, 1, upper_ticker_y);
    shuffle_songs(rdram, frame);
}

// USA func_8005240C(screen): the first start after power on: resets the menu
// and opens the title page in GT2.
extern "C" void func_8005240C(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80057BFC, ADD32(screen, Screen::menu));
    MEM_W(Screen::page, screen) = TitlePage;
    MEM_W(0, current_page) = TitlePage;
    frame.call(func_80053A2C, screen);
    MEM_W(0, series) = 1;
}

// USA func_80052458(screen): updates it for one input sample. Every other
// update also moves the transition, the name cursor and the music: a song that
// was started sets the volume once it is loaded, and the song of a won event
// gives way to its series' own.
extern "C" void func_80052458(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const View view{rdram, frame, screen};
    frame.call(func_8004F7D4, view.part(Screen::upper_ticker));
    frame.call(func_8004F7D4, view.part(Screen::lower_ticker));
    frame.call(func_80057E18, view.part(Screen::menu));
    frame.call(func_800502E0, view.part(Screen::top_title));
    frame.call(func_800502E0, view.part(Screen::bottom_title));
    const bool due = MEM_W(0, skip_update) == 0;
    MEM_W(0, skip_update) = due;
    if (!due) return;

    if (!view.settled()) frame.call(func_800559BC, screen);
    if (view.on(NewGame, NamePage5, NamePage6, RecordName)) frame.call(func_80053494, screen);
    if (view.flag(Screen::song_starting) != 0 && frame.call(func_80044264) != 0) {
        MEM_W(0, music_volume) = uint32_t(MEM_W(0, music_setting)) * 7;
        view.flag(Screen::song_starting, 0);
        view.set(Screen::song_updates, 0);
    }
    if (!view.on(EventWon) || view.flag(Screen::song_starting) != 0 || view.get(Screen::song) != WinSong) return;
    view.set(Screen::song_updates, view.get(Screen::song_updates) + 1);
    if (view.get(Screen::song_updates) >= win_song_fades) MEM_W(0, music_volume) = MEM_W(0, music_volume) >> 1;
    if (view.get(Screen::song_updates) >= win_song_ends) {
        MEM_W(0, music_volume) = 0;
        view.set(Screen::wanted_song, MEM_W(0, series) == 1 ? Gt2Song : Gt1Song);
        view.flag(Screen::song_starting, 1);
        view.set(Screen::song, view.get(Screen::wanted_song));
        frame.call(func_800441D8, view.get(Screen::song));
    }
}

// USA func_800525E0(screen): the frame its transition is in.
extern "C" void func_800525E0(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    ctx->r2 = MEM_BU(Screen::transition_frame, screen);
}

// USA func_800525EC(screen): the page it shows or is about to open.
extern "C" void func_800525EC(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    ctx->r2 = MEM_W(Screen::page, screen);
}

// USA func_800525F8(screen): draws the current page.
extern "C" void func_800525F8(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    const View view{rdram, frame, screen};
    switch (view.page()) {
    case TitlePage:
        frame.call(func_800532D0, screen);
        break;
    case MainPage: case ChampionshipPage: case Page10:
        frame.call(func_80053328, screen);
        break;
    case NamePage5: case NamePage6: case NewGame: case RecordName:
        frame.call(func_8005359C, screen);
        break;
    case TeamMessage:
        frame.call(func_800538BC, screen);
        break;
    case VersusTrack: case FirstVersusCar: case SecondVersusCar: case QuickRace: case RecordTrack:
    case OptionsPage: case SettingsPage: case CareerHub: case CarOffer: case TeamList: case TeamCars:
    case EventList: case EventPreview: case EventPage: case EventWon: case ConfirmRetire: case QuickCar:
    case AttackTrack: case AttackPage: case AttackCar: case GhostPage: case ArcadeCar: case ArcadeTrack:
    case PracticeTrack:
        frame.call(func_800533C8, screen);
        break;
    case VersusPage: case VersusOptions: case LoadGame: case SaveGame: case SaveRecords: case GhostList:
    case LoadGhost: case SaveGhost: case ArcadePage: case ReplayList: case LoadReplay: case SaveReplay:
        frame.call(func_80053448, screen);
        break;
    case ExitPage:
        view.draw_titles();
        view.draw_bars();
        break;
    case EmptyPage:
        break;
    default:
        frame.call(func_8006F63C, address(0x8009E0C8), screen);      // "error in IFaceScreen::Display\n"
        frame.call(func_8006F63C, address(0x8009E0E8), view.page()); // "eiScreen = %d\n"
        break;
    }
}

// USA func_800532D0(screen): draws the title page: the logo in 21 tiles and
// "Press Start".
extern "C" void func_800532D0(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_8006DA18, ADD32(screen, Screen::logo), 50, 80, 21, 32, 26);
    frame.call(func_80051114, ADD32(screen, Screen::texts), 162, 0);
}

// USA func_80053328(screen): draws a page whose lines run in the lower ticker.
extern "C" void func_80053328(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const View view{rdram, frame, screen};
    view.draw_titles();
    frame.call(func_80057FD4, view.part(Screen::menu));
    view.draw_ticker(Screen::upper_ticker, Screen::upper_left, 50, 70);
    view.draw_ticker(Screen::lower_ticker, Screen::lower_left, 0, 480);
    view.clip_picture();
    view.draw_bars();
}

// USA func_800533C8(screen): draws a page with only the upper ticker.
extern "C" void func_800533C8(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const View view{rdram, frame, screen};
    view.draw_titles();
    frame.call(func_80057FD4, view.part(Screen::menu));
    view.draw_ticker(Screen::upper_ticker, Screen::upper_left, 50, 70);
    view.clip_picture();
    view.draw_bars();
}

// USA func_80053448(screen): draws a page without tickers.
extern "C" void func_80053448(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    const View view{rdram, frame, screen};
    view.draw_titles();
    frame.call(func_80057FD4, view.part(Screen::menu));
    view.draw_bars();
}

// USA func_800538BC(screen): draws a team's message: once the page has settled,
// its five lines, the team's two names and its pictures.
extern "C" void func_800538BC(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x30);
    const View view{rdram, frame, screen};
    const auto draw = [&](int sprite, int x, int y) { frame.call(func_8006CCD4, view.part(sprite), x, y, 0, 0); };
    view.draw_titles();
    view.draw_bars();
    view.clip(133, 50, 179, 70);
    frame.call(func_8004F840, view.part(Screen::upper_ticker));
    view.clip_picture();
    for (int y = 65; y < 175; y += 22) draw(Screen::row_backing, 8, y);
    frame.call(func_80057FD4, view.part(Screen::menu));
    if (!view.settled()) return;
    frame.call(func_8006DA18, view.part(Screen::portrait), 230, 105, 4, 32, 32);
    draw(Screen::helmet, 262, 68);
    draw(Screen::team_logo, 230, 68);
    draw(Screen::flag, 30, 90);
    frame.call(func_80051028, view.text(5), 70, 92);
    frame.call(func_80051028, view.text(6), 70, 102);
    for (int line = 0; line < 5; ++line) frame.call(func_80051028, view.text(line), 30, 115 + line * 10);
}
