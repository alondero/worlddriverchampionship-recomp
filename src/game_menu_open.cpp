#include "game_screen.h"
#include "race_timebase.h"

extern "C" {
void cartridge_read(uint8_t*, recomp_context*); // out, ROM start, ROM end, bytes or 0 for all: read
void cartridge_unpacked_size(uint8_t*, recomp_context*); // ROM start: unpacked bytes
void sound_enable_positional(uint8_t*, recomp_context*); // turns positional sound on
void heap_allocate(uint8_t*, recomp_context*); // bytes: allocate
void text_set_small(uint8_t*, recomp_context*); // text, slot, string, cell width: set
void menu_labels_move_together(uint8_t*, recomp_context*); // menu: update the flash of the selected label
void menu_labels_slide_out_and_in(uint8_t*, recomp_context*); // menu: move the labels
void car_preview_reset(uint8_t*, recomp_context*); // preview: reset
void car_preview_move_camera(uint8_t*, recomp_context*); // preview: update
void car_preview_request_car(uint8_t*, recomp_context*); // preview, car, load now
void car_preview_show_or_leave_for_page(uint8_t*, recomp_context*); // preview, page: set up
void track_panel_allocate_art(uint8_t*, recomp_context*); // tracks panel: allocate its art
void track_panel_load_art(uint8_t*, recomp_context*); // tracks panel: load its art and reset
void track_panel_update(uint8_t*, recomp_context*); // tracks panel: update
void track_panel_set_motion(uint8_t*, recomp_context*); // tracks panel, shown
void pak_page_allocate_art(uint8_t*, recomp_context*); // Pak notes: allocate their art
void pak_page_load_art(uint8_t*, recomp_context*); // Pak notes: load their art and reset
void pak_page_reset_first(uint8_t*, recomp_context*); // Pak notes: first reset
void pak_page_load_has_ended(uint8_t*, recomp_context*); // Pak notes: whether the read has finished
void pak_page_ports_with_accessory(uint8_t*, recomp_context*); // Pak notes: whether a Pak is there
void pak_page_open(uint8_t*, recomp_context*); // Pak notes: open
void pak_save_game_step(uint8_t*, recomp_context*); // Pak notes, records or a career: step of saving
void pak_load_game_step(uint8_t*, recomp_context*); // Pak notes, starting up: step of loading
void pak_save_replay_step(uint8_t*, recomp_context*); // Pak notes, ghost or replay: step of saving
void pak_load_replay_step(uint8_t*, recomp_context*); // Pak notes, ghost or replay: step of loading
void career_prepare(uint8_t*, recomp_context*); // career: prepare the whole object
void career_collect_team_news(uint8_t*, recomp_context*); // career
void career_own_car(uint8_t*, recomp_context*); // career: own car
void career_driver_is_employed(uint8_t*, recomp_context*); // career: a driver is signed
void career_quick_race_car(uint8_t*, recomp_context*); // career: quick race car
void details_allocate_images(uint8_t*, recomp_context*); // details panel: allocate its art
void details_load_images(uint8_t*, recomp_context*); // details panel, page: load its art and reset
void details_start_at_main_page(uint8_t*, recomp_context*); // details panel: first reset
void details_move(uint8_t*, recomp_context*); // details panel: update
void details_open_or_close(uint8_t*, recomp_context*); // details panel, shown
void image_set_size_and_format(uint8_t*, recomp_context*); // image, width, height, format
void image_allocate_texels(uint8_t*, recomp_context*); // image, bytes: allocate its texels
void image_load(uint8_t*, recomp_context*); // image, ROM address: load
void image_set_color(uint8_t*, recomp_context*); // image, red, green, blue
void image_set_palette(uint8_t*, recomp_context*); // image, palette
void image_set_hires_row_height(uint8_t*, recomp_context*); // image, single lines
void sdk_sprintf(uint8_t*, recomp_context*); // out, format, ...: format text
}

// The menu's own art, reset and update. src/game_screen.cpp calls the first
// two when the menus begin. Game thread; a0 is the menu.
namespace {
using namespace wdc::screen;

// The images at the start of the menu, and their packed art in the ROM. A
// label has a background, 176 by 10 texels of 16 colours, and a right end.
struct Art {
    static constexpr int label = 0x00, label_end = 0x20, selected = 0x40, selected_end = 0x60,
        disabled = 0x80, disabled_end = 0xA0, flash = 0xC0, lock = 0xE0;
    static constexpr int32_t label_rom = 0xA0E9B0, label_end_rom = 0xA0EA00, selected_rom = 0xA0EA90,
        selected_end_rom = 0xA0EAE0, disabled_rom = 0xA0EB70, disabled_end_rom = 0xA0EBC0,
        flash_rom = 0xA0EC50, lock_rom = 0xA7C440;
    static constexpr int palette_offset = 0x30, palette_bytes = 0x20; // plain, after a background's art
};
constexpr gpr label_palette = address(0x800DF920), selected_palette = address(0x800DF924),
    disabled_palette = address(0x800DF928); // pointers
struct Background { int image; int32_t rom; gpr palette; };
constexpr Background backgrounds[] = {
    {Art::label, Art::label_rom, label_palette},
    {Art::selected, Art::selected_rom, selected_palette},
    {Art::disabled, Art::disabled_rom, disabled_palette},
};

// How the labels stand. They leave and enter one by one or together.
struct Labels {
    static constexpr int unknown_17AC = 0x17AC;      // u8
    static constexpr int indents = 0x17B4, most = 10; // s32[10]: pixels each label is moved
    static constexpr int first_moving = 0x17DC, end_moving = 0x17E0; // s32: labels that move one by one
    static constexpr int step = 0x17E8;              // s32
    static constexpr int pak_busy = 0x17EC;          // u8
    static constexpr int away = -199;
};
enum Move : int32_t { LeaveTogether = 0, LeaveOneByOne = 1, Still = 4 };

constexpr int versus_label = 2;                      // of the main page
constexpr gpr second_pad_missing =
    address(wdc::timebase::current_snapshot + wdc::timebase::record_bytes + 0x28); // s32, in the second pad's record
constexpr gpr effects_setting = ADD32(music_setting, 4); // s32, 0 to 9
constexpr gpr effects_volume = address(0x8009297C);  // s32, 0 to 63
constexpr int volume_step = 7;
constexpr int ending_race = 10;                      // race kind, only until the menus open

gpr menu_object(gpr menu) {
    wdc_require_guest_range(menu, Menu::bytes, 4);
    return menu;
}
}

// menu_allocate_art(menu): allocates memory for the images and palettes of the
// menu and its panels. The end of a disabled label gets the bytes of its
// background, more than it needs.
extern "C" void menu_allocate_art(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = menu_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x20);
    const auto allocate = [&](int image, int32_t rom) {
        frame.call(image_allocate_texels, ADD32(menu, image), frame.call(cartridge_unpacked_size, rom));
    };
    for (const int i : {0, 2, 1}) {
        allocate(backgrounds[i].image, backgrounds[i].rom);
        MEM_W(0, backgrounds[i].palette) = frame.call(heap_allocate, Art::palette_bytes);
    }
    allocate(Art::label_end, Art::label_end_rom);
    allocate(Art::selected_end, Art::selected_end_rom);
    allocate(Art::disabled_end, Art::disabled_rom);
    allocate(Art::flash, Art::flash_rom);
    allocate(Art::lock, Art::lock_rom);
    frame.call(details_allocate_images, ADD32(menu, Menu::details));
    frame.call(track_panel_allocate_art, ADD32(menu, Menu::tracks));
    frame.call(pak_page_allocate_art, ADD32(menu, Menu::notes));
}

// menu_load_art_and_prepare(menu, page): loads the art and prepares the menu and its
// panels for the first page, then sets the volumes from the settings.
extern "C" void menu_load_art_and_prepare(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = menu_object(ctx->r4);
    const int32_t page = ctx->r5;
    const Frame frame(rdram, ctx, 0x40);
    const auto load = [&](int image, int32_t rom) { frame.call(image_load, ADD32(menu, image), rom); };
    for (const Background& background : backgrounds) {
        load(background.image, background.rom);
        const int32_t palette = background.rom + Art::palette_offset;
        frame.call(cartridge_read, MEM_W(0, background.palette), palette, palette + Art::palette_bytes, 0);
    }
    load(Art::disabled_end, Art::disabled_end_rom);
    load(Art::label_end, Art::label_end_rom);
    load(Art::selected_end, Art::selected_end_rom);
    load(Art::flash, Art::flash_rom);
    load(Art::lock, Art::lock_rom);

    constexpr int rgba16 = 0, i4 = 1, ia4 = 2, ci4 = 3;
    const auto shape = [&](int image, int width, int height, int format) {
        frame.call(image_set_size_and_format, ADD32(menu, image), width, height, format);
    };
    const auto tint = [&](int image, Color value) {
        frame.call(image_set_color, ADD32(menu, image), value.red, value.green, value.blue);
    };
    const auto single_lines = [&](int image) { frame.call(image_set_hires_row_height, ADD32(menu, image), 1); };
    const auto background = [&](const Background& it) {
        shape(it.image, 0xB0, 0xA, ci4);
        frame.call(image_set_palette, ADD32(menu, it.image), MEM_W(0, it.palette));
    };
    shape(Art::lock, 0x70, 0x27, ia4);
    tint(Art::lock, {0xFF, 0x9C, 0x19});
    shape(Art::flash, 0xB0, 0x18, i4);
    single_lines(Art::flash);
    tint(Art::flash, {0xFF, 0xDF, 0x7F});
    background(backgrounds[0]);
    background(backgrounds[1]);
    shape(Art::label_end, 8, 0x14, rgba16);
    single_lines(Art::label_end);
    shape(Art::selected_end, 8, 0x14, rgba16);
    single_lines(Art::selected_end);
    background(backgrounds[2]);
    single_lines(Art::disabled_end);
    shape(Art::disabled_end, 8, 0x14, rgba16);

    MEM_W(Labels::step, menu) = 0;
    MEM_B(Labels::unknown_17AC, menu) = 0;
    MEM_W(Menu::selected, menu) = 0;
    MEM_W(Menu::remembered, menu) = 0;
    MEM_B(Menu::restore, menu) = 0;
    MEM_B(Menu::new_team, menu) = 0;
    MEM_W(Menu::transition, menu) = Still;
    MEM_W(Menu::next_page, menu) = page;

    const gpr preview = ADD32(menu, Menu::preview);
    frame.call(pak_page_load_art, ADD32(menu, Menu::notes));
    frame.call(details_load_images, ADD32(menu, Menu::details), page);
    frame.call(track_panel_load_art, ADD32(menu, Menu::tracks));
    frame.call(car_preview_reset, preview);
    frame.call(car_preview_show_or_leave_for_page, preview, page);
    if (int32_t(MEM_W(race_kind, race_config)) == ending_race) MEM_W(race_kind, race_config) = 0;

    const auto show_car = [&](gpr car) { frame.call(car_preview_request_car, preview, car, 1); };
    switch (page) {
    case QuickRace: case ArcadePage: show_car(frame.call(career_quick_race_car, career)); break;
    case CarOffer:
        if (MEM_W(0, selected_car) != 0) show_car(MEM_W(0, selected_car));
        break;
    case EventWon:
        if (frame.call(career_driver_is_employed, career) != 0) show_car(frame.call(career_own_car, career));
        break;
    case TeamMessage: frame.call(career_collect_team_news, career); break;
    case AttackPage:
        set_page_lines(rdram, AttackPage, 0x60, 5); // from the menus it has fewer
        show_car(frame.call(career_quick_race_car, career));
        break;
    case VersusPage: set_page_lines(rdram, VersusPage, 0x8D, 5); break; // from the menus it has fewer
    }
    MEM_W(0, music_volume) = MEM_W(0, music_setting) * volume_step;
    MEM_W(0, effects_volume) = MEM_W(0, effects_setting) * volume_step;
    frame.call(sound_enable_positional);
}

// menu_reset_first(menu): the first reset. Prepares the career, then waits for
// the Controller Pak's saved settings and records if there is one.
extern "C" void menu_reset_first(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = menu_object(ctx->r4), notes = ADD32(menu, Menu::notes);
    const Frame frame(rdram, ctx, 0x20);
    MEM_B(Menu::gt2, menu) = 1;
    MEM_W(0, selected_car) = 0;
    MEM_W(0, selected_team) = 0;
    MEM_W(Menu::count, menu) = 0;
    MEM_W(Menu::selected, menu) = 0;
    MEM_W(Menu::remembered, menu) = 0;
    for (int i = 0; i < Labels::most; ++i) MEM_W(Labels::indents + i * 4, menu) = 0;
    MEM_W(0, current_page) = MainPage;
    MEM_W(Menu::next_page, menu) = MainPage;
    frame.call(career_prepare, career);
    frame.call(pak_page_reset_first, notes);
    frame.call(details_start_at_main_page);

    MEM_B(Labels::pak_busy, menu) = 1;
    if (frame.call(pak_page_ports_with_accessory, notes) != 0) {
        frame.call(pak_page_open, notes);
        while (MEM_BU(Labels::pak_busy, menu) != 0) {
            if (frame.call(pak_page_load_has_ended, notes) == 0) frame.call(pak_load_game_step, notes, 1);
            else MEM_B(Labels::pak_busy, menu) = 0;
        }
    }
    MEM_B(Labels::pak_busy, menu) = 0;
}

// menu_show_build_date(menu): puts the ROM's build date in the first label. Uncalled.
extern "C" void menu_show_build_date(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr build_date = address(0x800A1CB0); // "30Apr99 10:44:31"
    constexpr gpr plain_text = address(0x8009F038); // "%s"
    const gpr menu = menu_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x30);
    frame.call(sdk_sprintf, frame.local(0x1C), plain_text, build_date);
    frame.call(text_set_small, ADD32(menu, Menu::labels), 0, frame.local(0x1C), 0);
}

// menu_send_labels_away(menu, one by one): the labels leave. Together, they take the
// details and tracks panels with them.
extern "C" void menu_send_labels_away(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = menu_object(ctx->r4);
    const bool one_by_one = (ctx->r5 & 0xFF) != 0;
    const Frame frame(rdram, ctx, 0x18);
    const int32_t labels = MEM_W(Menu::count, menu);
    wdc_require_guest_index(labels, Labels::most + 1);
    MEM_W(Labels::first_moving, menu) = 0;
    MEM_W(Labels::end_moving, menu) = 1;
    for (int32_t i = 0; i < Labels::most; ++i)
        MEM_W(Labels::indents + i * 4, menu) = i == 0 || i < labels ? 0 : Labels::away;
    MEM_W(Menu::transition, menu) = one_by_one ? LeaveOneByOne : LeaveTogether;
    if (!one_by_one) {
        frame.call(details_open_or_close, ADD32(menu, Menu::details), 0);
        frame.call(track_panel_set_motion, ADD32(menu, Menu::tracks), 0);
    }
    MEM_W(Labels::step, menu) = 0;
}

// menu_update(menu): one update of the panels, the Controller Pak's work
// and the labels. The main page offers versus only with a second pad.
extern "C" void menu_update(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = menu_object(ctx->r4), notes = ADD32(menu, Menu::notes);
    const Frame frame(rdram, ctx, 0x28);
    frame.call(details_move, ADD32(menu, Menu::details));
    frame.call(track_panel_update, ADD32(menu, Menu::tracks));
    frame.call(car_preview_move_camera, ADD32(menu, Menu::preview));

    const auto load_step = [&](recomp_func_t* step, int argument) {
        if (frame.call(pak_page_load_has_ended, notes) == 0) frame.call(step, notes, argument);
        else MEM_B(Labels::pak_busy, menu) = 0;
    };
    switch (int32_t(MEM_W(0, current_page))) {
    case MainPage:
        if (MEM_W(0, second_pad_missing) != 0) {
            disable(rdram, frame, menu, versus_label);
            if (int32_t(MEM_W(Menu::selected, menu)) == versus_label) MEM_W(Menu::selected, menu) = 0;
        } else if (MEM_BU(Menu::enabled + versus_label, menu) == 0) {
            MEM_B(Menu::enabled + versus_label, menu) = 1;
            color(frame, label(menu, versus_label), light);
        }
        break;
    case SaveRecords: frame.call(pak_save_game_step, notes, 1); break;
    case SaveGame: frame.call(pak_save_game_step, notes, 0); break;
    case SaveReplay: frame.call(pak_save_replay_step, notes, 0); break;
    case SaveGhost: frame.call(pak_save_replay_step, notes, 1); break;
    case LoadGame: load_step(pak_load_game_step, 0); break;
    case LoadReplay: load_step(pak_load_replay_step, 0); break;
    case LoadGhost: load_step(pak_load_replay_step, 1); break;
    }
    if (int32_t(MEM_W(Menu::transition, menu)) != Still) frame.call(menu_labels_slide_out_and_in, menu);
    frame.call(menu_labels_move_together, menu);
}
