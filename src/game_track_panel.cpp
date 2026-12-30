#include "game_screen.h"
#include "game_track_panel.h"
#include "guest_globals.h"

extern "C" {
void cartridge_unpacked_size(uint8_t*, recomp_context*); // ROM start: unpacked bytes
void heap_allocate(uint8_t*, recomp_context*); // bytes: allocate
void sound_effect_play(uint8_t*, recomp_context*); // channel, sample, volume, pitch: play a sound once
void career_event_current_round(uint8_t*, recomp_context*); // event: the current round, from 0
void track_panel_draw_team(uint8_t*, recomp_context*); // panel: draw a team
void track_panel_draw_event_or_round(uint8_t*, recomp_context*); // panel: draw an event or one of its rounds
void track_panel_draw_current_round(uint8_t*, recomp_context*); // panel: draw the current round
void track_panel_draw_setting(uint8_t*, recomp_context*); // panel: draw a setting
void track_panel_draw_track(uint8_t*, recomp_context*); // panel: draw a track
void track_panel_draw_car_class(uint8_t*, recomp_context*); // panel: draw the car's class
void track_panel_draw_whole_event(uint8_t*, recomp_context*); // panel: draw the whole event
void track_panel_draw_award(uint8_t*, recomp_context*); // panel: draw the award
void track_panel_draw_versus_score(uint8_t*, recomp_context*); // panel: draw the versus score
void track_panel_draw_versus_option(uint8_t*, recomp_context*); // panel: draw a versus option
void track_panel_draw_stored_race(uint8_t*, recomp_context*); // panel: draw a stored race
void track_panel_draw_rumble_advice(uint8_t*, recomp_context*); // panel: draw the main page's advice
void track_panel_load_rumble_advice(uint8_t*, recomp_context*); // panel: load the main page's advice
void track_panel_load_team(uint8_t*, recomp_context*); // panel: load the selected team
void track_panel_load_event_or_round(uint8_t*, recomp_context*); // panel: load an event or one of its rounds
void track_panel_load_car_class(uint8_t*, recomp_context*); // panel: set the class of the car
void track_panel_load_setting(uint8_t*, recomp_context*); // panel: load a setting
void track_panel_load_venue_track(uint8_t*, recomp_context*); // panel: load a layout of the venue
void track_panel_show_venue(uint8_t*, recomp_context*); // panel: load a layout of the venue that is offered
void track_panel_change_layout(uint8_t*, recomp_context*); // panel, back: go to the next layout offered
void track_panel_load_event_page(uint8_t*, recomp_context*); // panel: load the whole event
void track_panel_load_award(uint8_t*, recomp_context*); // panel: load the award
void track_panel_load_versus_score(uint8_t*, recomp_context*); // panel: load the versus score
void track_panel_load_versus_option(uint8_t*, recomp_context*); // panel: load a versus option
void track_panel_load_replay_line(uint8_t*, recomp_context*); // panel: load a line of the replay list
void track_panel_load_ghost_line(uint8_t*, recomp_context*); // panel: load a line of the ghost list
void track_panel_change_setting(uint8_t*, recomp_context*); // panel, back: change the setting
void track_panel_change_versus_option(uint8_t*, recomp_context*); // panel, back: change the versus option
void track_panel_move(uint8_t*, recomp_context*); // panel: one step of its motion
void career_current_event(uint8_t*, recomp_context*); // career: current event
void image_set_size_and_format(uint8_t*, recomp_context*); // image, width, height, format
void image_allocate_texels(uint8_t*, recomp_context*); // image, bytes: allocate its texels
void image_set_color(uint8_t*, recomp_context*); // image, red, green, blue
void image_set_palette(uint8_t*, recomp_context*); // image, palette
void image_get_texels(uint8_t*, recomp_context*); // image: its texels
void image_set_hires_row_height(uint8_t*, recomp_context*); // image, single lines
}

// The track panel's own art, and what each page of the menus does with it.
// src/game_track_panel_pages.cpp and src/game_track_panel_settings.cpp load
// what the pages show, src/game_track_panel_draw.cpp draws it. Game thread; a0
// is the panel.
namespace {
using wdc::screen::Page;
using namespace wdc::track_panel;
using enum Page;

// The art around the pictures, and the bar with a car's class.
constexpr int arrow = 0x00, arrow_shape = 0x20, text_backing = 0x40, frame_line = 0x60;
constexpr int class_bar = 0x1A0, class_bar_end = 0x1C0;
constexpr int class_bar_palette = 0x1E0, cup_palette = 0x200; // u32
constexpr int picture_count = 7, class_palette_bytes = 0x20;
constexpr int32_t text_backing_rom = 0xA0E290, arrow_rom = 0xA0ED50, arrow_shape_rom = 0xA0EDE0;
constexpr int32_t class_bar_rom = 0xA0E9B0, class_palette_rom = 0xA0E9E0, class_bar_end_rom = 0xA0EA00;
constexpr int32_t frame_line_rom = 0x9B27F0, frame_line_bytes = 0xA0; // not packed
constexpr int32_t cup_rom = 0xA7BDA0, cup_palette_rom = 0xA7C240;
constexpr int32_t largest_picture_rom = 0xA16C80, first_palette_rom = 0xA54130, first_picture_rom = 0xA54330;
enum Format { RGBA16 = 0, I4 = 1, CI4 = 3, CI8 = 4 };

constexpr int has_content = 0x5B8;  // u8: the page shows something here
constexpr int loaded = 0x5B9;       // u8: the other picture comes to the front after the next draw
constexpr int previous_offered = 0x5BD, next_offered = 0x5BE; // u8, as the arrows were last drawn
constexpr int outside = 0x147, slide_start = 0xAF; // left edges, pixels

int32_t page(uint8_t* rdram) { return globals::menu_page(rdram); }

bool shows_layouts(int32_t page) {
    return page == VersusTrack || page == AttackTrack || page == ArcadeTrack || page == PracticeTrack;
}
bool shows_class(int32_t page) {
    return page == FirstVersusCar || page == SecondVersusCar || page == QuickCar || page == AttackCar || page == ArcadeCar;
}

// Left and Right. Only the pages of events and records slide the pictures here;
// track_panel_change_layout does it for the layouts that are offered.
void step(uint8_t* rdram, recomp_context* ctx, bool back) {
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x20);
    const View view{rdram, frame, panel};
    if (view.get(Panel::motion) != Still) return;
    const auto move = [&] {
        view.set(Panel::choice, view.get(Panel::choice) + (back ? -1 : 1));
        return view.get(Panel::choice);
    };
    const auto slide = [&] {
        const int32_t choice = move();
        const bool exists = back ? choice >= 0 : choice < view.get(Panel::choices);
        if (exists) view.set(Panel::motion, back ? SlidePrevious : SlideNext);
    };
    const int32_t at = page(rdram);
    if (at == VersusOptions || at == SettingsPage) {
        move();
        frame.call(at == VersusOptions ? track_panel_change_versus_option : track_panel_change_setting, panel, back);
        frame.call(at == VersusOptions ? track_panel_load_versus_option : track_panel_load_setting, panel);
    } else if (at == EventList || at == RecordTrack) {
        slide();
        frame.call(at == EventList ? track_panel_load_event_or_round : track_panel_load_venue_track, panel);
    } else if (shows_layouts(at)) {
        frame.call(track_panel_change_layout, panel, back);
        frame.call(track_panel_show_venue, panel);
    }
    const bool bright = MEM_BU(back ? previous_offered : next_offered, panel) != 0;
    if (bright) frame.call(sound_effect_play, 6, 0x3E, 0x4000, 0x20000);
}

// What a page draws, or null.
recomp_func_t* draw_of(int32_t page) {
    if (shows_layouts(page)) return track_panel_draw_track;
    if (shows_class(page)) return track_panel_draw_car_class;
    switch (page) {
    case MainPage: return track_panel_draw_rumble_advice;
    case VersusOptions: return track_panel_draw_versus_option;
    case VersusPage: return track_panel_draw_versus_score;
    case TeamList: return track_panel_draw_team;
    case EventList: return track_panel_draw_event_or_round;
    case EventPage: case ConfirmRetire: return track_panel_draw_current_round;
    case SettingsPage: return track_panel_draw_setting;
    case RecordTrack: return track_panel_draw_track;
    case EventPreview: return track_panel_draw_whole_event;
    case EventWon: return track_panel_draw_award;
    case GhostList: case GhostPage: case ReplayList: return track_panel_draw_stored_race;
    default: return nullptr;
    }
}

// What a page loads into the other picture, or null.
recomp_func_t* load_of(int32_t page) {
    if (shows_layouts(page)) return track_panel_show_venue;
    switch (page) {
    case MainPage: return track_panel_load_rumble_advice;
    case VersusOptions: return track_panel_load_versus_option;
    case VersusPage: return track_panel_load_versus_score;
    case TeamList: return track_panel_load_team;
    case EventList: case EventPage: case ConfirmRetire: return track_panel_load_event_or_round;
    case SettingsPage: return track_panel_load_setting;
    case RecordTrack: return track_panel_load_venue_track;
    case EventWon: return track_panel_load_award;
    case ReplayList: return track_panel_load_replay_line;
    case GhostList: case GhostPage: return track_panel_load_ghost_line;
    default: return nullptr;
    }
}
}

// track_panel_allocate_art(panel): allocates memory for its images and palettes.
extern "C" void track_panel_allocate_art(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x38);
    const auto allocate = [&](int image, int32_t rom) {
        frame.call(image_allocate_texels, ADD32(panel, image), frame.call(cartridge_unpacked_size, rom));
    };
    const auto allocate_palette = [&](int field, int bytes) { MEM_W(field, panel) = frame.call(heap_allocate, bytes); };
    allocate(text_backing, text_backing_rom);
    frame.call(image_allocate_texels, ADD32(panel, frame_line), frame_line_bytes);
    for (int i = 0; i < 2; ++i) allocate(Panel::cups + i * Panel::image_bytes, cup_rom);
    allocate_palette(cup_palette, palette_bytes);
    for (int i = 0; i < picture_count; ++i) {
        allocate(Panel::pictures + i * Panel::image_bytes, largest_picture_rom);
        allocate_palette(Panel::palettes + i * 4, palette_bytes);
    }
    allocate(arrow, arrow_rom);
    allocate(arrow_shape, arrow_shape_rom);
    allocate(class_bar, class_bar_rom);
    allocate_palette(class_bar_palette, class_palette_bytes);
    allocate(class_bar_end, class_bar_end_rom);
}

// track_panel_load_art(panel): loads its art and puts it outside the picture.
extern "C" void track_panel_load_art(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x50);
    const auto part = [&](int image) { return ADD32(panel, image); };
    const auto load = [&](int image, int32_t rom) { frame.call(image_load, part(image), rom); };
    const auto read = [&](gpr out, int32_t rom, int bytes) { frame.call(cartridge_read, out, rom, rom + bytes, 0); };
    const auto shape = [&](int image, int width, int height, int format) {
        frame.call(image_set_size_and_format, part(image), width, height, format);
    };
    const auto pointer = [&](int field) { return MEM_W(field, panel); };
    load(class_bar, class_bar_rom);
    read(pointer(class_bar_palette), class_palette_rom, class_palette_bytes);
    load(class_bar_end, class_bar_end_rom);
    load(text_backing, text_backing_rom);
    read(frame.call(image_get_texels, part(frame_line)), frame_line_rom, frame_line_bytes);
    read(pointer(Panel::palettes), first_palette_rom, palette_bytes);
    load(Panel::pictures, first_picture_rom);
    load(arrow, arrow_rom);
    load(arrow_shape, arrow_shape_rom);
    shape(frame_line, 304, 1, I4);
    shape(text_backing, 128, 10, I4);
    frame.call(image_set_color, part(text_backing), 0, 0, 0);

    const int cups[] = {Panel::cups, Panel::cups + Panel::image_bytes};
    for (const int cup : cups) load(cup, cup_rom);
    read(pointer(cup_palette), cup_palette_rom, palette_bytes);
    for (const int cup : cups) frame.call(image_set_palette, part(cup), pointer(cup_palette));
    for (const int cup : cups) shape(cup, 40, 45, CI8);
    for (int i = 0; i < picture_count; ++i) {
        const int picture = Panel::pictures + i * Panel::image_bytes;
        shape(picture, 120, 45, CI8);
        frame.call(image_set_palette, part(picture), pointer(Panel::palettes + i * 4));
    }
    shape(class_bar, 176, 10, CI4);
    frame.call(image_set_palette, part(class_bar), pointer(class_bar_palette));
    const auto single_lines = [&](int image, int width, int height, int format) {
        shape(image, width, height, format);
        frame.call(image_set_hires_row_height, part(image), 1);
    };
    single_lines(class_bar_end, 8, 20, RGBA16);
    single_lines(arrow, 8, 16, RGBA16);
    single_lines(arrow_shape, 16, 16, I4);
    MEM_W(Panel::choice, panel) = 0;
    MEM_W(Panel::texts_used, panel) = 0;
    MEM_W(Panel::front, panel) = 0;
    MEM_W(Panel::motion, panel) = Still;
    MEM_W(Panel::x, panel) = outside;
}

// track_panel_update(panel): moves it while it is on its way.
extern "C" void track_panel_update(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    if (int32_t(MEM_W(Panel::motion, panel)) != Still) frame.call(track_panel_move, panel);
}

// track_panel_draw(panel): draws what the page shows, and then brings a newly
// loaded picture to the front. That is why it appears one frame late.
extern "C" void track_panel_draw(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x20);
    if (recomp_func_t* const draw = draw_of(page(rdram))) frame.call(draw, panel);
    if (MEM_BU(loaded, panel) == 0) return;
    MEM_B(loaded, panel) = 0;
    MEM_W(Panel::front, panel) = MEM_W(Panel::front, panel) == 0;
}

// track_panel_show_line(panel, line): loads what the selected line of the page
// stands for and lets the panel come in. A page without a picture leaves it
// where it is.
extern "C" void track_panel_show_line(uint8_t* rdram, recomp_context* ctx) {
    const int32_t line = ctx->r5;
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x28);
    const View view{rdram, frame, panel};
    view.set(Panel::choice, 0);
    view.set(Panel::slide_x, slide_start);
    view.set(Panel::line, line);
    MEM_B(has_content, panel) = 1;
    const int32_t at = page(rdram);
    if (at == EventPage || at == ConfirmRetire) {
        const int32_t round = frame.call(career_event_current_round, frame.call(career_current_event, globals::career));
        view.set(Panel::choice, round + 1);
    } else if (at == GhostList) {
        view.set(Panel::ghost_line, view.get(Panel::line));
    }
    if (recomp_func_t* const load = load_of(at)) {
        frame.call(load, panel);
        MEM_B(loaded, panel) = 1;
    } else if (shows_class(at)) {
        frame.call(track_panel_load_car_class, panel);
    } else if (at == EventPreview) {
        frame.call(track_panel_load_event_page, panel);
    } else {
        MEM_B(has_content, panel) = 0;
    }
    for (int32_t i = 0; i < view.get(Panel::texts_used); ++i) wdc::menu::color(frame, view.text(i), light);
    if (MEM_BU(has_content, panel) != 0) view.set(Panel::motion, Entering);
}

// track_panel_move_right(panel): right: the next round or layout, or another value of the setting.
extern "C" void track_panel_move_right(uint8_t* rdram, recomp_context* ctx) {
    step(rdram, ctx, false);
}

// track_panel_move_left(panel): left: the previous round or layout, or another value of the setting.
extern "C" void track_panel_move_left(uint8_t* rdram, recomp_context* ctx) {
    step(rdram, ctx, true);
}

// track_panel_set_motion(panel, motion): starts a motion. The menus only use 0, to let it leave.
extern "C" void track_panel_set_motion(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(Panel::motion, panel_object(ctx->r4)) = ctx->r5;
}

// track_panel_choice(panel): the round, layout or other choice it shows.
extern "C" void track_panel_choice(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(Panel::choice, panel_object(ctx->r4));
}
