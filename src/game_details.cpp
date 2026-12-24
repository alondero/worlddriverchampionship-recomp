#include "game_details.h"
#include "game_screen.h"

extern "C" {
void func_80002060(uint8_t*, recomp_context*); // out, ROM start, ROM end, bytes or 0: reads and waits
void func_800020B0(uint8_t*, recomp_context*); // packed file: how many bytes it unpacks to
void func_8003C9DC(uint8_t*, recomp_context*); // bytes: allocate
void func_80044504(uint8_t*, recomp_context*); // channel, sample, volume, pitch: plays a sound effect once
void func_80066D54(uint8_t*, recomp_context*); // career: current event
void func_80066DAC(uint8_t*, recomp_context*); // career, index: event of the open series
void func_80069E18(uint8_t*, recomp_context*); // details, motion: opens or closes the panel
void func_8006A06C(uint8_t*, recomp_context*); // details: draws a track's records
void func_8006A16C(uint8_t*, recomp_context*); // details: draws the career
void func_8006A64C(uint8_t*, recomp_context*); // details, car: draws the car's details
void func_8006A9E0(uint8_t*, recomp_context*); // details: draws an event's points
void func_8006AB74(uint8_t*, recomp_context*); // details: draws the grid or the standings
void func_8006AD94(uint8_t*, recomp_context*); // details: draws a team's story
void func_8006AF4C(uint8_t*, recomp_context*); // details: draws what a Controller Pak page needs
void func_8006AFDC(uint8_t*, recomp_context*); // details: sets what a Controller Pak page needs
void func_8006B18C(uint8_t*, recomp_context*); // details: sets the records of the selected track
void func_8006B4DC(uint8_t*, recomp_context*); // details: sets the career's texts
void func_8006B998(uint8_t*, recomp_context*); // details, team, car: sets the car's details
void func_8006BD64(uint8_t*, recomp_context*); // details, event: sets the event's points
void func_8006BF98(uint8_t*, recomp_context*); // details: sets the grid or the standings
void func_8006C378(uint8_t*, recomp_context*); // details: sets the selected team's story
void func_8006C580(uint8_t*, recomp_context*); // details: draws the request to insert Rumble Paks
void func_8006C5D8(uint8_t*, recomp_context*); // details: sets the request to insert Rumble Paks
void func_8006C870(uint8_t*, recomp_context*); // details: moves the panel until it is closed or open
void func_8006C910(uint8_t*, recomp_context*); // image, width, height, format: sizes in texels
void func_8006C928(uint8_t*, recomp_context*); // image, bytes: allocates its texels
void func_8006C958(uint8_t*, recomp_context*); // image, ROM address: loads packed texels
void func_8006C9C4(uint8_t*, recomp_context*); // image, red, green, blue
void func_8006CA1C(uint8_t*, recomp_context*); // image, palette
void func_8006CA28(uint8_t*, recomp_context*); // image: its texels
void func_8006CA58(uint8_t*, recomp_context*); // image, single lines: one line for each row of texels
void func_8006F63C(uint8_t*, recomp_context*); // format, ...: debug print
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
void play_scroll(const Frame& frame) { frame.call(func_80044504, 6, 0x3E, 0x4000, 0x20000); }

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

// USA func_800696C0(text): puts commas between the thousands of a whole number, in place.
// It handles up to nine digits; the text needs room for two more characters.
extern "C" void func_800696C0(uint8_t* rdram, recomp_context* ctx) {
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

// USA func_80069774(details): allocates the panel's images, each for its file. The three
// cups all get the size of the gold one.
extern "C" void func_80069774(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = details(ctx->r4);
    const Frame frame(rdram, ctx, 0x28);
    const auto reserve = [&](int image, uint32_t file) {
        frame.call(func_8006C928, ADD32(panel, image), frame.call(func_800020B0, file));
    };
    const auto reserve_palette = [&](int field, RomRange colors) {
        MEM_W(field, panel) = frame.call(func_8003C9DC, colors.end - colors.start);
    };
    reserve(Details::background, background);
    reserve(Details::rating, rating);
    frame.call(func_8006C928, ADD32(panel, Details::frame_line), frame_line_texels.end - frame_line_texels.start);
    reserve(Details::helmet, helmet);
    reserve(Details::logo, logo);
    reserve(Details::flag, flag);
    reserve_palette(flag_palette, flag_colors);
    reserve(Details::portrait, portrait);
    frame.call(func_8006CA58, ADD32(panel, Details::portrait), 1);
    reserve_palette(portrait_palette, portrait_colors);
    for (int cup : {Details::gold_cup, Details::silver_cup, Details::bronze_cup}) reserve(cup, gold_cup);
    reserve(Details::name_bar, name_bar);
    reserve(Details::name_outline, name_outline);
    reserve(Details::scroll_button, scroll_button);
    reserve(Details::scroll_shade, scroll_shade);
    reserve(Details::logo_backing, logo_backing);
}

// USA func_8006994C(details, page): loads the panel's images when the menu opens, and
// closes the panel. The page is only printed.
extern "C" void func_8006994C(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr opened = address(0x800A1340); // "screen in spec is %d\n"
    const gpr panel = details(ctx->r4);
    const int32_t page = ctx->r5;
    const Frame frame(rdram, ctx, 0x60);
    const auto image = [&](int offset) { return ADD32(panel, offset); };
    const auto load = [&](int offset, uint32_t file) { frame.call(func_8006C958, image(offset), file); };
    const auto read = [&](gpr to, RomRange from) { frame.call(func_80002060, to, from.start, from.end, 0); };
    const auto size = [&](int offset, int width, int height, Format format) {
        frame.call(func_8006C910, image(offset), width, height, int(format));
    };
    const auto tint = [&](int offset, Color value) {
        frame.call(func_8006C9C4, image(offset), value.red, value.green, value.blue);
    };
    const auto single_lines = [&](int offset) { frame.call(func_8006CA58, image(offset), 1); };

    load(Details::background, background);
    load(Details::rating, rating);
    read(frame.call(func_8006CA28, image(Details::frame_line)), frame_line_texels);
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
    frame.call(func_8006CA1C, image(Details::flag), MEM_W(flag_palette, panel));
    size(Details::portrait, 32, 64, Ci8);
    frame.call(func_8006CA1C, image(Details::portrait), MEM_W(portrait_palette, panel));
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
    frame.call(func_8006F63C, opened, page);
}

// USA func_80069CD0(): the menu starts at its main page.
extern "C" void func_80069CD0(uint8_t* rdram, recomp_context*) {
    MEM_W(0, current_page) = MainPage;
}

// USA func_80069CE4(details): scrolls the texts down by five lines, with a click.
extern "C" void func_80069CE4(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = details(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    if (int32_t(MEM_W(Details::scroll, panel)) >= int32_t(MEM_W(Details::last_scroll, panel))) return;
    play_scroll(frame);
    MEM_W(Details::scroll, panel) = MEM_W(Details::scroll, panel) + scroll_lines;
}

// USA func_80069D3C(details): scrolls the texts up by five lines, with a click.
extern "C" void func_80069D3C(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = details(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    if (int32_t(MEM_W(Details::scroll, panel)) <= 0) return;
    play_scroll(frame);
    MEM_W(Details::scroll, panel) = MEM_W(Details::scroll, panel) - scroll_lines;
}

// USA func_80069D8C(details): one update of the panel: it slides open or closed, or its
// texts move a picture line toward the scrolled place.
extern "C" void func_80069D8C(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = details(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    if (int32_t(MEM_W(Details::motion, panel)) != resting) {
        frame.call(func_8006C870, panel);
        return;
    }
    const gpr top = ADD32(text_tops, MEM_W(Details::scroll, panel) * 4);
    wdc_require_guest_range(top, 4, 4);
    const int32_t y = MEM_W(Details::text_y, panel), wanted = MEM_W(0, top);
    if (y < wanted) MEM_W(Details::text_y, panel) = y + 1;
    else if (y > wanted) MEM_W(Details::text_y, panel) = y - 1;
}

// USA func_80069E18(details, motion): opens the panel with 1 or closes it with 0. A panel
// without contents ignores this.
extern "C" void func_80069E18(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = details(ctx->r4);
    if (MEM_BU(has_contents, panel) != 0) MEM_W(Details::motion, panel) = ctx->r5;
}

// USA func_80069E30(details): draws the panel as the page needs it, and then gives the
// whole picture back to the scissor.
extern "C" void func_80069E30(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    switch (contents(rdram)) {
    case Nothing: return;
    case TrackRecords: frame.call(func_8006A06C, panel); break;
    case Rumble: frame.call(func_8006C580, panel); break;
    case Career: frame.call(func_8006A16C, panel); break;
    case Car: frame.call(func_8006A64C, panel, MEM_W(0, selected_car)); break;
    case TeamStory: frame.call(func_8006AD94, panel); break;
    case ListedEvent: case CurrentEvent: frame.call(func_8006A9E0, panel); break;
    case Rivals: frame.call(func_8006AB74, panel); break;
    case PakNeeds: frame.call(func_8006AF4C, panel); break;
    }
    frame.call(func_800245AC, 0, 0, 0x140, 0x1E0);
}

// USA func_80069F18(details, line): fills the panel for the page and its selected line,
// and opens it. Only the event list uses the line.
extern "C" void func_80069F18(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = details(ctx->r4);
    const int32_t line = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    MEM_B(has_contents, panel) = 1;
    switch (contents(rdram)) {
    case Nothing: MEM_B(has_contents, panel) = 0; break;
    case TrackRecords: frame.call(func_8006B18C, panel); break;
    case Rumble: frame.call(func_8006C5D8, panel); break;
    case Career: frame.call(func_8006B4DC, panel); break;
    case Car: frame.call(func_8006B998, panel, MEM_W(0, selected_team), MEM_W(0, selected_car)); break;
    case TeamStory: frame.call(func_8006C378, panel); break;
    case ListedEvent: frame.call(func_8006BD64, panel, frame.call(func_80066DAC, career, line)); break;
    case CurrentEvent: frame.call(func_8006BD64, panel, frame.call(func_80066D54, career)); break;
    case Rivals: frame.call(func_8006BF98, panel); break;
    case PakNeeds: frame.call(func_8006AFDC, panel); break;
    }
    if (MEM_BU(has_contents, panel) != 0) frame.call(func_80069E18, panel, int(opening));
}
