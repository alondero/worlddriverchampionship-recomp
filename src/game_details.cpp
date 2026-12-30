#include "game_details.h"
#include "game_screen.h"

extern "C" {
void cartridge_read(uint8_t*, recomp_context*); // out, ROM start, ROM end, bytes or 0: reads and waits
void cartridge_unpacked_size(uint8_t*, recomp_context*); // packed file: how many bytes it unpacks to
void heap_allocate(uint8_t*, recomp_context*); // bytes: allocate
void sound_effect_play(uint8_t*, recomp_context*); // channel, sample, volume, pitch: plays a sound effect once
void career_current_event(uint8_t*, recomp_context*); // career: current event
void career_series_event(uint8_t*, recomp_context*); // career, index: event of the open series
void details_open_or_close(uint8_t*, recomp_context*); // details, motion: opens or closes the panel
void details_draw_track_records(uint8_t*, recomp_context*); // details: draws a track's records
void details_draw_career(uint8_t*, recomp_context*); // details: draws the career
void details_draw_car(uint8_t*, recomp_context*); // details, car: draws the car's details
void details_draw_event_points(uint8_t*, recomp_context*); // details: draws an event's points
void details_draw_grid_or_standings(uint8_t*, recomp_context*); // details: draws the grid or the standings
void details_draw_team_story(uint8_t*, recomp_context*); // details: draws a team's story
void details_draw_pak_advice(uint8_t*, recomp_context*); // details: draws what a Controller Pak page needs
void details_set_pak_advice(uint8_t*, recomp_context*); // details: sets what a Controller Pak page needs
void details_set_track_records(uint8_t*, recomp_context*); // details: sets the records of the selected track
void details_set_career(uint8_t*, recomp_context*); // details: sets the career's texts
void details_set_car(uint8_t*, recomp_context*); // details, team, car: sets the car's details
void details_set_event_points(uint8_t*, recomp_context*); // details, event: sets the event's points
void details_set_grid_or_standings(uint8_t*, recomp_context*); // details: sets the grid or the standings
void details_load_team_story(uint8_t*, recomp_context*); // details: sets the selected team's story
void details_draw_rumble_request(uint8_t*, recomp_context*); // details: draws the request to insert Rumble Paks
void details_set_rumble_request(uint8_t*, recomp_context*); // details: sets the request to insert Rumble Paks
void details_slide(uint8_t*, recomp_context*); // details: moves the panel until it is closed or open
void image_set_size_and_format(uint8_t*, recomp_context*); // image, width, height, format: sizes in texels
void image_allocate_texels(uint8_t*, recomp_context*); // image, bytes: allocates its texels
void image_load(uint8_t*, recomp_context*); // image, ROM address: loads packed texels
void image_set_color(uint8_t*, recomp_context*); // image, red, green, blue
void image_set_palette(uint8_t*, recomp_context*); // image, palette
void image_get_texels(uint8_t*, recomp_context*); // image: its texels
void image_set_hires_row_height(uint8_t*, recomp_context*); // image, single lines: one line for each row of texels
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
}

// The details panel's images, scrolling and choice of contents. The texts are set
// by src/game_details_texts.cpp and src/game_car_details.cpp, and drawn by
// src/game_details_draw.cpp.
namespace {
using namespace wdc::screen;

constexpr int portrait_palette = 0x240, flag_palette = 0x244; // in Details: 256 colours each
constexpr int has_contents = 0x7D4;                           // in Details: u8
constexpr int closed_y = 241;
constexpr gpr text_tops = address(0x80099C10); // s32[20]: `text_y` for each scrolled line, 184 less 7 a line
constexpr int scroll_lines = 5;

// Files in the ROM.
struct RomRange { uint32_t start, end; };
constexpr RomRange frame_line_texels{0x9B27F0, 0x9B2890};
constexpr RomRange portrait_colors{0xA23D40, 0xA23F40}, flag_colors{0xA4AFC0, 0xA4B1C0}; // until a team is shown
constexpr uint32_t background = 0xA0E240, rating = 0xA0E270, scroll_button = 0xA0ECC0, scroll_shade = 0xA0EDE0;
constexpr uint32_t helmet = 0xA0F740, logo = 0xA139A0, logo_backing = 0xA16C50, flag = 0xA49730, portrait = 0xA23F40;
constexpr uint32_t gold_cup = 0xA0EE10, silver_cup = 0xA0F150, bronze_cup = 0xA0F460;
constexpr uint32_t name_bar = 0xA0E2C0, name_outline = 0xA0E300;
enum Format { Rgba16 = 0, I4 = 1, Ci8 = 4 }; // as in src/game_image.cpp

gpr details(gpr panel) {
    wdc_require_guest_range(panel, Details::bytes, 4);
    return panel;
}
void play_scroll(const Frame& frame) { frame.call(sound_effect_play, 6, 0x3E, 0x4000, 0x20000); }

// What the panel shows on a page.
enum Contents { Nothing, TrackRecords, Rumble, Career, Car, TeamStory, ListedEvent, CurrentEvent, Rivals, PakNeeds };
Contents contents(uint8_t* rdram) {
    switch (int32_t(MEM_W(0, current_page))) {
    case RecordTrack: case AttackTrack: case ArcadeTrack: case PracticeTrack: return TrackRecords;
    case VersusTrack: return Rumble;
    case CareerHub: return Career;
    case FirstVersusCar: case SecondVersusCar: case QuickRace: case CarOffer: case TeamCars:
    case QuickCar: case AttackCar: case ArcadePage: case ArcadeCar: return Car;
    case TeamList: return TeamStory;
    case EventList: return ListedEvent;
    case EventPreview: return CurrentEvent;
    case EventPage: case ConfirmRetire: return Rivals;
    case LoadGame: case SaveGame: case SaveRecords: case LoadGhost: case SaveGhost:
    case LoadReplay: case SaveReplay: return PakNeeds;
    default: return Nothing;
    }
}
}

// number_insert_commas(text): puts commas between the thousands of a whole number, in place.
// It handles up to nine digits; the text needs room for two more characters.
extern "C" void number_insert_commas(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4;
    wdc_require_guest_range(text, 1);
    int digits = 0;
    while (MEM_BU(digits, text) != 0) ++digits;
    int end = digits; // the text's zero
    for (int group = 3; group <= 6; group += 3) {
        if (digits <= group) return;
        const int comma = digits - group;
        for (int i = ++end; i > comma; --i) MEM_B(i, text) = MEM_BU(i - 1, text);
        MEM_B(comma, text) = ',';
    }
}

// details_allocate_images(details): allocates the panel's images, each for its file. The three
// cups all get the size of the gold one.
extern "C" void details_allocate_images(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = details(ctx->r4);
    const Frame frame(rdram, ctx, 0x28);
    const auto reserve = [&](int image, uint32_t file) {
        frame.call(image_allocate_texels, ADD32(panel, image), frame.call(cartridge_unpacked_size, file));
    };
    const auto reserve_palette = [&](int field, RomRange colors) {
        MEM_W(field, panel) = frame.call(heap_allocate, colors.end - colors.start);
    };
    reserve(Details::background, background);
    reserve(Details::rating, rating);
    frame.call(image_allocate_texels, ADD32(panel, Details::frame_line), frame_line_texels.end - frame_line_texels.start);
    reserve(Details::helmet, helmet);
    reserve(Details::logo, logo);
    reserve(Details::flag, flag);
    reserve_palette(flag_palette, flag_colors);
    reserve(Details::portrait, portrait);
    frame.call(image_set_hires_row_height, ADD32(panel, Details::portrait), 1);
    reserve_palette(portrait_palette, portrait_colors);
    for (int cup : {Details::gold_cup, Details::silver_cup, Details::bronze_cup}) reserve(cup, gold_cup);
    reserve(Details::name_bar, name_bar);
    reserve(Details::name_outline, name_outline);
    reserve(Details::scroll_button, scroll_button);
    reserve(Details::scroll_shade, scroll_shade);
    reserve(Details::logo_backing, logo_backing);
}

// details_load_images(details, page): loads the panel's images when the menu opens, and
// closes the panel. The page is only printed.
extern "C" void details_load_images(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr opened = address(0x800A1340); // "screen in spec is %d\n"
    const gpr panel = details(ctx->r4);
    const int32_t page = ctx->r5;
    const Frame frame(rdram, ctx, 0x60);
    const auto image = [&](int offset) { return ADD32(panel, offset); };
    const auto load = [&](int offset, uint32_t file) { frame.call(image_load, image(offset), file); };
    const auto read = [&](gpr to, RomRange from) { frame.call(cartridge_read, to, from.start, from.end, 0); };
    const auto size = [&](int offset, int width, int height, Format format) {
        frame.call(image_set_size_and_format, image(offset), width, height, int(format));
    };
    const auto tint = [&](int offset, Color value) {
        frame.call(image_set_color, image(offset), value.red, value.green, value.blue);
    };
    const auto single_lines = [&](int offset) { frame.call(image_set_hires_row_height, image(offset), 1); };

    load(Details::background, background);
    load(Details::rating, rating);
    read(frame.call(image_get_texels, image(Details::frame_line)), frame_line_texels);
    load(Details::scroll_button, scroll_button);
    load(Details::scroll_shade, scroll_shade);
    load(Details::helmet, helmet);
    load(Details::logo, logo);
    load(Details::flag, flag);
    load(Details::portrait, portrait);
    load(Details::gold_cup, gold_cup);
    load(Details::silver_cup, silver_cup);
    load(Details::bronze_cup, bronze_cup);
    load(Details::name_bar, name_bar);
    load(Details::name_outline, name_outline);
    load(Details::logo_backing, logo_backing);
    read(MEM_W(portrait_palette, panel), portrait_colors);
    read(MEM_W(flag_palette, panel), flag_colors);

    size(Details::flag, 32, 24, Ci8);
    frame.call(image_set_palette, image(Details::flag), MEM_W(flag_palette, panel));
    size(Details::portrait, 32, 64, Ci8);
    frame.call(image_set_palette, image(Details::portrait), MEM_W(portrait_palette, panel));
    single_lines(Details::portrait);
    size(Details::frame_line, 304, 1, I4);
    size(Details::rating, 64, 2, I4);
    size(Details::background, 192, 22, I4);
    tint(Details::background, {0, 0, 0});
    size(Details::scroll_button, 8, 16, Rgba16);
    single_lines(Details::scroll_button);
    size(Details::scroll_shade, 16, 16, I4);
    single_lines(Details::scroll_shade);
    tint(Details::scroll_shade, {0, 0, 0});
    size(Details::helmet, 32, 32, Rgba16);
    size(Details::logo, 32, 32, Rgba16);
    size(Details::logo_backing, 32, 32, I4);
    tint(Details::logo_backing, {0xA0, 0xA0, 0xA0});
    for (int cup : {Details::gold_cup, Details::silver_cup, Details::bronze_cup}) size(cup, 32, 31, Rgba16);
    size(Details::name_bar, 160, 10, I4);
    tint(Details::name_bar, {0x0C, 0x30, 0x51});
    size(Details::name_outline, 160, 10, I4);
    tint(Details::name_outline, light);
    MEM_W(Details::text_y, panel) = closed_y;
    MEM_W(Details::panel_y, panel) = closed_y;
    frame.call(sdk_rmonPrintf_empty, opened, page);
}

// details_start_at_main_page(): the menu starts at its main page.
extern "C" void details_start_at_main_page(uint8_t* rdram, recomp_context*) {
    MEM_W(0, current_page) = MainPage;
}

// details_scroll_down(details): scrolls the texts down by five lines, with a click.
extern "C" void details_scroll_down(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = details(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    if (int32_t(MEM_W(Details::scroll, panel)) >= int32_t(MEM_W(Details::last_scroll, panel))) return;
    play_scroll(frame);
    MEM_W(Details::scroll, panel) = MEM_W(Details::scroll, panel) + scroll_lines;
}

// details_scroll_up(details): scrolls the texts up by five lines, with a click.
extern "C" void details_scroll_up(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = details(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    if (int32_t(MEM_W(Details::scroll, panel)) <= 0) return;
    play_scroll(frame);
    MEM_W(Details::scroll, panel) = MEM_W(Details::scroll, panel) - scroll_lines;
}

// details_move(details): one update of the panel: it slides open or closed, or its
// texts move a picture line toward the scrolled place.
extern "C" void details_move(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = details(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    if (int32_t(MEM_W(Details::motion, panel)) != resting) {
        frame.call(details_slide, panel);
        return;
    }
    const gpr top = ADD32(text_tops, MEM_W(Details::scroll, panel) * 4);
    wdc_require_guest_range(top, 4, 4);
    const int32_t y = MEM_W(Details::text_y, panel), wanted = MEM_W(0, top);
    if (y < wanted) MEM_W(Details::text_y, panel) = y + 1;
    else if (y > wanted) MEM_W(Details::text_y, panel) = y - 1;
}

// details_open_or_close(details, motion): opens the panel with 1 or closes it with 0. A panel
// without contents ignores this.
extern "C" void details_open_or_close(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = details(ctx->r4);
    if (MEM_BU(has_contents, panel) != 0) MEM_W(Details::motion, panel) = ctx->r5;
}

// details_draw(details): draws the panel as the page needs it, and then gives the
// whole picture back to the scissor.
extern "C" void details_draw(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    switch (contents(rdram)) {
    case Nothing: return;
    case TrackRecords: frame.call(details_draw_track_records, panel); break;
    case Rumble: frame.call(details_draw_rumble_request, panel); break;
    case Career: frame.call(details_draw_career, panel); break;
    case Car: frame.call(details_draw_car, panel, MEM_W(0, selected_car)); break;
    case TeamStory: frame.call(details_draw_team_story, panel); break;
    case ListedEvent: case CurrentEvent: frame.call(details_draw_event_points, panel); break;
    case Rivals: frame.call(details_draw_grid_or_standings, panel); break;
    case PakNeeds: frame.call(details_draw_pak_advice, panel); break;
    }
    frame.call(frame_set_scissor, 0, 0, 0x140, 0x1E0);
}

// details_fill_for_page(details, line): fills the panel for the page and its selected line,
// and opens it. Only the event list uses the line.
extern "C" void details_fill_for_page(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = details(ctx->r4);
    const int32_t line = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    MEM_B(has_contents, panel) = 1;
    switch (contents(rdram)) {
    case Nothing: MEM_B(has_contents, panel) = 0; break;
    case TrackRecords: frame.call(details_set_track_records, panel); break;
    case Rumble: frame.call(details_set_rumble_request, panel); break;
    case Career: frame.call(details_set_career, panel); break;
    case Car: frame.call(details_set_car, panel, MEM_W(0, selected_team), MEM_W(0, selected_car)); break;
    case TeamStory: frame.call(details_load_team_story, panel); break;
    case ListedEvent: frame.call(details_set_event_points, panel, frame.call(career_series_event, career, line)); break;
    case CurrentEvent: frame.call(details_set_event_points, panel, frame.call(career_current_event, career)); break;
    case Rivals: frame.call(details_set_grid_or_standings, panel); break;
    case PakNeeds: frame.call(details_set_pak_advice, panel); break;
    }
    if (MEM_BU(has_contents, panel) != 0) frame.call(details_open_or_close, panel, int(opening));
}
