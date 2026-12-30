#include "game_screen.h"

extern "C" {
void cartridge_read(uint8_t*, recomp_context*); // out, ROM start, ROM end, async: read
void cartridge_unpacked_size(uint8_t*, recomp_context*); // ROM start: unpacked bytes
void unpack_offer_memory(uint8_t*, recomp_context*); // buffer, bytes: unpacker work area
void random_set_seed(uint8_t*, recomp_context*); // random seed: set
void random_next(uint8_t*, recomp_context*); // the next random number, 27 bits
void heap_allocate(uint8_t*, recomp_context*); // bytes: allocate
void music_request_song(uint8_t*, recomp_context*); // song: start
void music_start_when_loaded(uint8_t*, recomp_context*); // whether the started song is loaded
void ticker_load_art(uint8_t*, recomp_context*); // allocates and loads the tickers' art
void ticker_setup(uint8_t*, recomp_context*); // ticker, string, style, direction, y: set up
void ticker_move(uint8_t*, recomp_context*); // ticker: update
void title_band_allocate_art(uint8_t*, recomp_context*); // allocates the title bands' art
void title_band_setup(uint8_t*, recomp_context*); // title band, lower: set up
void title_band_load_picture(uint8_t*, recomp_context*); // title band, picture: load the picture
void title_band_update(uint8_t*, recomp_context*); // title band: update
void separator_bar_load_art(uint8_t*, recomp_context*); // allocates and loads the bars' art
void separator_bar_setup(uint8_t*, recomp_context*); // separator bar, y: set up
void font_load_numbers(uint8_t*, recomp_context*); // big, small number slots: load the font
void font_load_letters(uint8_t*, recomp_context*); // baby, small, ticker, game, small game slots: load the fonts
void text_draw(uint8_t*, recomp_context*); // text, x, y: draw
void text_draw_centered(uint8_t*, recomp_context*); // text, y, centre x (0: the picture's): draw
void screen_draw_title_page(uint8_t*, recomp_context*); // screen: draw the title page
void screen_draw_page_two_tickers(uint8_t*, recomp_context*); // screen: draw a page with both tickers
void screen_draw_page_one_ticker(uint8_t*, recomp_context*); // screen: draw a page with the upper ticker
void screen_draw_page_without_tickers(uint8_t*, recomp_context*); // screen: draw a page without tickers
void name_entry_animate_cursor(uint8_t*, recomp_context*); // screen: next picture of the name cursor
void name_entry_draw(uint8_t*, recomp_context*); // screen: draw the name entry
void screen_draw_team_message(uint8_t*, recomp_context*); // screen: draw a team's message
void screen_open_title_page(uint8_t*, recomp_context*); // screen: open the title page
void screen_transition_step(uint8_t*, recomp_context*); // screen: one step of its transition
void menu_allocate_art(uint8_t*, recomp_context*); // menu: allocate its art
void menu_load_art_and_prepare(uint8_t*, recomp_context*); // menu, page: load its art and set up
void menu_reset_first(uint8_t*, recomp_context*); // menu: first reset, reads the Controller Pak
void menu_update(uint8_t*, recomp_context*); // menu: update
void menu_page_draw(uint8_t*, recomp_context*); // menu: draw
void career_end_loaded_replay(uint8_t*, recomp_context*); // career: forgets that it plays a loaded replay
void image_set_size_and_format(uint8_t*, recomp_context*); // sprite, width, height, format
void image_allocate_texels(uint8_t*, recomp_context*); // sprite, bytes: allocate its image
void image_load(uint8_t*, recomp_context*); // sprite, ROM address: load
void image_set_color(uint8_t*, recomp_context*); // sprite, red, green, blue
void image_set_palette(uint8_t*, recomp_context*); // sprite, palette
void image_set_hires_row_height(uint8_t*, recomp_context*); // sprite, one screen line per row
void image_draw(uint8_t*, recomp_context*); // sprite, x, y, flip x, flip y: draw
void image_draw_in_tiles(uint8_t*, recomp_context*); // sprite, x, y, tiles, tile width, tile height: draw
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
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
    frame.call(random_set_seed, frame.call(wdc_get_count));
    const auto random = [&](int32_t count) { return (int32_t(frame.call(random_next)) >> 23) % count; };
    swap_words(rdram, song_order, ADD32(song_order, (3 + random(2)) * 4));
    swap_words(rdram, ADD32(song_order, 4), ADD32(song_order, (2 + random(3)) * 4));
    frame.call(random_set_seed, kept_seed);
}
}

// screen_allocate_memory(screen): allocates everything the menus draw with. The
// memory stays theirs until a race loads.
extern "C" void screen_allocate_memory(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    const auto allocate = [&](const Art& art) {
        frame.call(image_allocate_texels, ADD32(screen, art.sprite), int32_t(frame.call(cartridge_unpacked_size, art.rom)));
    };
    const auto allocate_palette = [&](int field) {
        MEM_W(field, screen) = frame.call(heap_allocate, palette_bytes);
    };
    frame.call(sdk_rmonPrintf_empty, address(0x8009E030)); // "Memory Allocation ...\n"
    frame.call(unpack_offer_memory, int32_t(MEM_W(0, work_area)), work_bytes);
    frame.call(font_load_numbers, 5, 0);
    frame.call(font_load_letters, 30, 20, 1, 0, 0);
    frame.call(separator_bar_load_art);
    frame.call(title_band_allocate_art);
    frame.call(ticker_load_art);
    frame.call(menu_allocate_art, ADD32(screen, Screen::menu));
    for (const Art& art : {row_backing, cursor, wide_ring, small_ring, logo, portrait}) allocate(art);
    allocate_palette(Screen::portrait_palette);
    for (const Art& art : {helmet, team_logo, flag}) allocate(art);
    allocate_palette(Screen::flag_palette);
    frame.call(sdk_rmonPrintf_empty, address(0x8009E048)); // "Memory Allocation complete\n"
}

// screen_setup(screen): loads the art and sets up the screen for the
// current page: the title, or the page to return to after a race. The title
// also shuffles the race songs.
extern "C" void screen_setup(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x60);
    const View view{rdram, frame, screen};
    const auto print_page = [&](gpr message) { frame.call(sdk_rmonPrintf_empty, message, view.page()); };
    const auto picture = [&](int sprite, int width, int height, int format) {
        frame.call(image_set_size_and_format, view.part(sprite), width, height, format);
    };
    const auto tint = [&](int sprite, Color value) {
        frame.call(image_set_color, view.part(sprite), value.red, value.green, value.blue);
    };
    frame.call(sdk_rmonPrintf_empty, address(0x8009E064)); // "Screen Init...\n"
    MEM_W(0, detail_steps) = 0;
    for (int i = 0; i < 12; ++i) view.flag(Screen::name + i, 0);
    print_page(page_message[0]);
    frame.call(menu_load_art_and_prepare, view.part(Screen::menu), view.page());
    print_page(page_message[1]);

    for (const Art& art : {row_backing, cursor, wide_ring, small_ring, logo, helmet, team_logo, portrait, flag})
        frame.call(image_load, view.part(art.sprite), art.rom);
    const auto load_palette = [&](int field, int32_t rom) {
        frame.call(cartridge_read, view.get(field), rom, rom + palette_bytes, 0);
    };
    load_palette(Screen::portrait_palette, portrait_palette_rom);
    load_palette(Screen::flag_palette, flag_palette_rom);
    picture(Screen::flag, 32, 24, ci8);
    frame.call(image_set_palette, view.part(Screen::flag), view.get(Screen::flag_palette));
    picture(Screen::portrait, 64, 64, ci8);
    frame.call(image_set_palette, view.part(Screen::portrait), view.get(Screen::portrait_palette));
    picture(Screen::logo, 224, 78, rgba16);
    picture(Screen::row_backing, 304, 22, i4);
    tint(Screen::row_backing, {0, 0, 0});
    picture(Screen::cursor, 32, 62, i4);
    frame.call(image_set_hires_row_height, view.part(Screen::cursor), 1);
    tint(Screen::cursor, {0xFE, 0xD2, 0x52});
    picture(Screen::wide_ring, 48, 55, i4);
    tint(Screen::wide_ring, {0xA0, 0xC3, 0xE5});
    picture(Screen::small_ring, 32, 32, i4);
    tint(Screen::small_ring, {0x96, 0xB4, 0xDC});
    picture(Screen::helmet, 32, 32, rgba16);
    picture(Screen::team_logo, 32, 32, rgba16);

    const gpr top_title = view.part(Screen::top_title), bottom_title = view.part(Screen::bottom_title);
    frame.call(title_band_setup, top_title, 0);
    frame.call(title_band_setup, bottom_title, 1);
    frame.call(title_band_load_picture, top_title, main_title);
    frame.call(title_band_load_picture, bottom_title, menu_title);
    frame.call(separator_bar_setup, view.part(Screen::top_bar), top_bar_y);
    frame.call(separator_bar_setup, view.part(Screen::bottom_bar), bottom_bar_y);
    frame.call(ticker_setup, view.part(Screen::lower_ticker), space_text, with_emblem, 0, lower_ticker_y);
    view.flag(Screen::transition_frame, 0);
    view.flag(Screen::cursor_waits, 0);
    view.set(Screen::cursor_picture, 0);
    view.set(Screen::page, view.page());
    frame.call(sdk_rmonPrintf_empty, address(0x8009E098)); // "Screen Init complete\n"
    print_page(page_message[2]);
    view.set(Screen::song, -1);
    view.set(Screen::wanted_song, MenuSong);
    view.set(Screen::song_updates, 0);

    if (view.page() != TitlePage) {
        view.set(Screen::transition, EnterMenu);
        frame.call(ticker_setup, view.part(Screen::upper_ticker), address(0x8009E0C0), with_emblem, 1, upper_ticker_y);
        return;
    }
    frame.call(career_end_loaded_replay, career);
    view.set(Screen::transition, EnterTitle);
    frame.call(ticker_setup, view.part(Screen::upper_ticker), address(0x8009E0C4), plain, 1, upper_ticker_y);
    shuffle_songs(rdram, frame);
}

// screen_show_first_title(screen): the first start after power on: resets the menu
// and opens the title page in GT2.
extern "C" void screen_show_first_title(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(menu_reset_first, ADD32(screen, Screen::menu));
    MEM_W(Screen::page, screen) = TitlePage;
    MEM_W(0, current_page) = TitlePage;
    frame.call(screen_open_title_page, screen);
    MEM_W(0, series) = 1;
}

// screen_update(screen): updates it for one input sample. Every other
// update also moves the transition, the name cursor and the music: a song that
// was started sets the volume once it is loaded, and the song of a won event
// gives way to its series' own.
extern "C" void screen_update(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const View view{rdram, frame, screen};
    frame.call(ticker_move, view.part(Screen::upper_ticker));
    frame.call(ticker_move, view.part(Screen::lower_ticker));
    frame.call(menu_update, view.part(Screen::menu));
    frame.call(title_band_update, view.part(Screen::top_title));
    frame.call(title_band_update, view.part(Screen::bottom_title));
    const bool due = MEM_W(0, skip_update) == 0;
    MEM_W(0, skip_update) = due;
    if (!due) return;

    if (!view.settled()) frame.call(screen_transition_step, screen);
    if (view.on(NewGame, NamePage5, NamePage6, RecordName)) frame.call(name_entry_animate_cursor, screen);
    if (view.flag(Screen::song_starting) != 0 && frame.call(music_start_when_loaded) != 0) {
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
        frame.call(music_request_song, view.get(Screen::song));
    }
}

// screen_transition_frame(screen): the frame its transition is in.
extern "C" void screen_transition_frame(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    ctx->r2 = MEM_BU(Screen::transition_frame, screen);
}

// screen_page(screen): the page it shows or is about to open.
extern "C" void screen_page(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    ctx->r2 = MEM_W(Screen::page, screen);
}

// screen_draw_page(screen): draws the current page.
extern "C" void screen_draw_page(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    const View view{rdram, frame, screen};
    switch (view.page()) {
    case TitlePage:
        frame.call(screen_draw_title_page, screen);
        break;
    case MainPage: case ChampionshipPage: case Page10:
        frame.call(screen_draw_page_two_tickers, screen);
        break;
    case NamePage5: case NamePage6: case NewGame: case RecordName:
        frame.call(name_entry_draw, screen);
        break;
    case TeamMessage:
        frame.call(screen_draw_team_message, screen);
        break;
    case VersusTrack: case FirstVersusCar: case SecondVersusCar: case QuickRace: case RecordTrack:
    case OptionsPage: case SettingsPage: case CareerHub: case CarOffer: case TeamList: case TeamCars:
    case EventList: case EventPreview: case EventPage: case EventWon: case ConfirmRetire: case QuickCar:
    case AttackTrack: case AttackPage: case AttackCar: case GhostPage: case ArcadeCar: case ArcadeTrack:
    case PracticeTrack:
        frame.call(screen_draw_page_one_ticker, screen);
        break;
    case VersusPage: case VersusOptions: case LoadGame: case SaveGame: case SaveRecords: case GhostList:
    case LoadGhost: case SaveGhost: case ArcadePage: case ReplayList: case LoadReplay: case SaveReplay:
        frame.call(screen_draw_page_without_tickers, screen);
        break;
    case ExitPage:
        view.draw_titles();
        view.draw_bars();
        break;
    case EmptyPage:
        break;
    default:
        frame.call(sdk_rmonPrintf_empty, address(0x8009E0C8), screen);      // "error in IFaceScreen::Display\n"
        frame.call(sdk_rmonPrintf_empty, address(0x8009E0E8), view.page()); // "eiScreen = %d\n"
        break;
    }
}

// screen_draw_title_page(screen): draws the title page: the logo in 21 tiles and
// "Press Start".
extern "C" void screen_draw_title_page(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(image_draw_in_tiles, ADD32(screen, Screen::logo), 50, 80, 21, 32, 26);
    frame.call(text_draw_centered, ADD32(screen, Screen::texts), 162, 0);
}

// screen_draw_page_two_tickers(screen): draws a page whose lines run in the lower ticker.
extern "C" void screen_draw_page_two_tickers(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const View view{rdram, frame, screen};
    view.draw_titles();
    frame.call(menu_page_draw, view.part(Screen::menu));
    view.draw_ticker(Screen::upper_ticker, Screen::upper_left, 50, 70);
    view.draw_ticker(Screen::lower_ticker, Screen::lower_left, 0, 480);
    view.clip_picture();
    view.draw_bars();
}

// screen_draw_page_one_ticker(screen): draws a page with only the upper ticker.
extern "C" void screen_draw_page_one_ticker(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const View view{rdram, frame, screen};
    view.draw_titles();
    frame.call(menu_page_draw, view.part(Screen::menu));
    view.draw_ticker(Screen::upper_ticker, Screen::upper_left, 50, 70);
    view.clip_picture();
    view.draw_bars();
}

// screen_draw_page_without_tickers(screen): draws a page without tickers.
extern "C" void screen_draw_page_without_tickers(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    const View view{rdram, frame, screen};
    view.draw_titles();
    frame.call(menu_page_draw, view.part(Screen::menu));
    view.draw_bars();
}

// screen_draw_team_message(screen): draws a team's message: once the page has settled,
// its five lines, the team's two names and its pictures.
extern "C" void screen_draw_team_message(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x30);
    const View view{rdram, frame, screen};
    const auto draw = [&](int sprite, int x, int y) { frame.call(image_draw, view.part(sprite), x, y, 0, 0); };
    view.draw_titles();
    view.draw_bars();
    view.clip(133, 50, 179, 70);
    frame.call(ticker_draw_news, view.part(Screen::upper_ticker));
    view.clip_picture();
    for (int y = 65; y < 175; y += 22) draw(Screen::row_backing, 8, y);
    frame.call(menu_page_draw, view.part(Screen::menu));
    if (!view.settled()) return;
    frame.call(image_draw_in_tiles, view.part(Screen::portrait), 230, 105, 4, 32, 32);
    draw(Screen::helmet, 262, 68);
    draw(Screen::team_logo, 230, 68);
    draw(Screen::flag, 30, 90);
    frame.call(text_draw, view.text(5), 70, 92);
    frame.call(text_draw, view.text(6), 70, 102);
    for (int line = 0; line < 5; ++line) frame.call(text_draw, view.text(line), 30, 115 + line * 10);
}
