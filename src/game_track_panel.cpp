#include "game_screen.h"
#include "game_track_panel.h"

extern "C" {
void func_800020B0(uint8_t*, recomp_context*); // ROM start: unpacked bytes
void func_8003C9DC(uint8_t*, recomp_context*); // bytes: allocate
void func_80044504(uint8_t*, recomp_context*); // channel, sample, volume, pitch: play a sound once
void func_80057514(uint8_t*, recomp_context*); // event: the current round, from 0
void func_8005D0A8(uint8_t*, recomp_context*); // panel: draw a team
void func_8005D12C(uint8_t*, recomp_context*); // panel: draw an event or one of its rounds
void func_8005D3F8(uint8_t*, recomp_context*); // panel: draw the current round
void func_8005D450(uint8_t*, recomp_context*); // panel: draw a setting
void func_8005D598(uint8_t*, recomp_context*); // panel: draw a track
void func_8005D684(uint8_t*, recomp_context*); // panel: draw the car's class
void func_8005D79C(uint8_t*, recomp_context*); // panel: draw the whole event
void func_8005DD60(uint8_t*, recomp_context*); // panel: draw the award
void func_8005DEF4(uint8_t*, recomp_context*); // panel: draw the versus score
void func_8005DF70(uint8_t*, recomp_context*); // panel: draw a versus option
void func_8005E088(uint8_t*, recomp_context*); // panel: draw a stored race
void func_8005E0E0(uint8_t*, recomp_context*); // panel: draw the main page's advice
void func_8005E148(uint8_t*, recomp_context*); // panel: load the main page's advice
void func_8005E248(uint8_t*, recomp_context*); // panel: load the selected team
void func_8005E384(uint8_t*, recomp_context*); // panel: load an event or one of its rounds
void func_8005E708(uint8_t*, recomp_context*); // panel: set the class of the car
void func_8005E7A8(uint8_t*, recomp_context*); // panel: load a setting
void func_8005ECEC(uint8_t*, recomp_context*); // panel: load a layout of the venue
void func_8005EF20(uint8_t*, recomp_context*); // panel: load a layout of the venue that is offered
void func_8005F11C(uint8_t*, recomp_context*); // panel, back: go to the next layout offered
void func_8005F2C4(uint8_t*, recomp_context*); // panel: load the whole event
void func_8005F5A4(uint8_t*, recomp_context*); // panel: load the award
void func_8005F7CC(uint8_t*, recomp_context*); // panel: load the versus score
void func_8005F910(uint8_t*, recomp_context*); // panel: load a versus option
void func_8005FC04(uint8_t*, recomp_context*); // panel: load a line of the replay list
void func_8005FE44(uint8_t*, recomp_context*); // panel: load a line of the ghost list
void func_8006018C(uint8_t*, recomp_context*); // panel, back: change the setting
void func_80060348(uint8_t*, recomp_context*); // panel, back: change the versus option
void func_80060564(uint8_t*, recomp_context*); // panel: one step of its motion
void func_80066D54(uint8_t*, recomp_context*); // career: current event
void func_8006C910(uint8_t*, recomp_context*); // image, width, height, format
void func_8006C928(uint8_t*, recomp_context*); // image, bytes: allocate its texels
void func_8006C9C4(uint8_t*, recomp_context*); // image, red, green, blue
void func_8006CA1C(uint8_t*, recomp_context*); // image, palette
void func_8006CA28(uint8_t*, recomp_context*); // image: its texels
void func_8006CA58(uint8_t*, recomp_context*); // image, single lines
}

// The track panel's own art, and what each page of the menus does with it.
// src/game_track_panel_pages.cpp and src/game_track_panel_settings.cpp load
// what the pages show, src/game_track_panel_draw.cpp draws it. Game thread; a0
// is the panel.
namespace {
using wdc::screen::Page;
using namespace wdc::track_panel;
using enum Page;
using wdc::menu::current_page;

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

int32_t page(uint8_t* rdram) { return MEM_W(0, current_page); }

bool shows_layouts(int32_t page) {
    return page == VersusTrack || page == AttackTrack || page == ArcadeTrack || page == PracticeTrack;
}
bool shows_class(int32_t page) {
    return page == FirstVersusCar || page == SecondVersusCar || page == QuickCar || page == AttackCar || page == ArcadeCar;
}

// Left and Right. Only the pages of events and records slide the pictures here;
// func_8005F11C does it for the layouts that are offered.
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
        frame.call(at == VersusOptions ? func_80060348 : func_8006018C, panel, back);
        frame.call(at == VersusOptions ? func_8005F910 : func_8005E7A8, panel);
    } else if (at == EventList || at == RecordTrack) {
        slide();
        frame.call(at == EventList ? func_8005E384 : func_8005ECEC, panel);
    } else if (shows_layouts(at)) {
        frame.call(func_8005F11C, panel, back);
        frame.call(func_8005EF20, panel);
    }
    const bool bright = MEM_BU(back ? previous_offered : next_offered, panel) != 0;
    if (bright) frame.call(func_80044504, 6, 0x3E, 0x4000, 0x20000);
}

// What a page draws, or null.
recomp_func_t* draw_of(int32_t page) {
    if (shows_layouts(page)) return func_8005D598;
    if (shows_class(page)) return func_8005D684;
    switch (page) {
    case MainPage: return func_8005E0E0;
    case VersusOptions: return func_8005DF70;
    case VersusPage: return func_8005DEF4;
    case TeamList: return func_8005D0A8;
    case EventList: return func_8005D12C;
    case EventPage: case ConfirmRetire: return func_8005D3F8;
    case SettingsPage: return func_8005D450;
    case RecordTrack: return func_8005D598;
    case EventPreview: return func_8005D79C;
    case EventWon: return func_8005DD60;
    case GhostList: case GhostPage: case ReplayList: return func_8005E088;
    default: return nullptr;
    }
}

// What a page loads into the other picture, or null.
recomp_func_t* load_of(int32_t page) {
    if (shows_layouts(page)) return func_8005EF20;
    switch (page) {
    case MainPage: return func_8005E148;
    case VersusOptions: return func_8005F910;
    case VersusPage: return func_8005F7CC;
    case TeamList: return func_8005E248;
    case EventList: case EventPage: case ConfirmRetire: return func_8005E384;
    case SettingsPage: return func_8005E7A8;
    case RecordTrack: return func_8005ECEC;
    case EventWon: return func_8005F5A4;
    case ReplayList: return func_8005FC04;
    case GhostList: case GhostPage: return func_8005FE44;
    default: return nullptr;
    }
}
}

// USA func_8005C360(panel): allocates memory for its images and palettes.
extern "C" void func_8005C360(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x38);
    const auto allocate = [&](int image, int32_t rom) {
        frame.call(func_8006C928, ADD32(panel, image), frame.call(func_800020B0, rom));
    };
    const auto allocate_palette = [&](int field, int bytes) { MEM_W(field, panel) = frame.call(func_8003C9DC, bytes); };
    allocate(text_backing, text_backing_rom);
    frame.call(func_8006C928, ADD32(panel, frame_line), frame_line_bytes);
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

// USA func_8005C508(panel): loads its art and puts it outside the picture.
extern "C" void func_8005C508(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x50);
    const auto part = [&](int image) { return ADD32(panel, image); };
    const auto load = [&](int image, int32_t rom) { frame.call(func_8006C958, part(image), rom); };
    const auto read = [&](gpr out, int32_t rom, int bytes) { frame.call(func_80002060, out, rom, rom + bytes, 0); };
    const auto shape = [&](int image, int width, int height, int format) {
        frame.call(func_8006C910, part(image), width, height, format);
    };
    const auto pointer = [&](int field) { return MEM_W(field, panel); };
    load(class_bar, class_bar_rom);
    read(pointer(class_bar_palette), class_palette_rom, class_palette_bytes);
    load(class_bar_end, class_bar_end_rom);
    load(text_backing, text_backing_rom);
    read(frame.call(func_8006CA28, part(frame_line)), frame_line_rom, frame_line_bytes);
    read(pointer(Panel::palettes), first_palette_rom, palette_bytes);
    load(Panel::pictures, first_picture_rom);
    load(arrow, arrow_rom);
    load(arrow_shape, arrow_shape_rom);
    shape(frame_line, 304, 1, I4);
    shape(text_backing, 128, 10, I4);
    frame.call(func_8006C9C4, part(text_backing), 0, 0, 0);

    const int cups[] = {Panel::cups, Panel::cups + Panel::image_bytes};
    for (const int cup : cups) load(cup, cup_rom);
    read(pointer(cup_palette), cup_palette_rom, palette_bytes);
    for (const int cup : cups) frame.call(func_8006CA1C, part(cup), pointer(cup_palette));
    for (const int cup : cups) shape(cup, 40, 45, CI8);
    for (int i = 0; i < picture_count; ++i) {
        const int picture = Panel::pictures + i * Panel::image_bytes;
        shape(picture, 120, 45, CI8);
        frame.call(func_8006CA1C, part(picture), pointer(Panel::palettes + i * 4));
    }
    shape(class_bar, 176, 10, CI4);
    frame.call(func_8006CA1C, part(class_bar), pointer(class_bar_palette));
    const auto single_lines = [&](int image, int width, int height, int format) {
        shape(image, width, height, format);
        frame.call(func_8006CA58, part(image), 1);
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

// USA func_8005C7B4(panel): moves it while it is on its way.
extern "C" void func_8005C7B4(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    if (int32_t(MEM_W(Panel::motion, panel)) != Still) frame.call(func_80060564, panel);
}

// USA func_8005C7E4(panel): draws what the page shows, and then brings a newly
// loaded picture to the front. That is why it appears one frame late.
extern "C" void func_8005C7E4(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x20);
    if (recomp_func_t* const draw = draw_of(page(rdram))) frame.call(draw, panel);
    if (MEM_BU(loaded, panel) == 0) return;
    MEM_B(loaded, panel) = 0;
    MEM_W(Panel::front, panel) = MEM_W(Panel::front, panel) == 0;
}

// USA func_8005C904(panel, line): loads what the selected line of the page
// stands for and lets the panel come in. A page without a picture leaves it
// where it is.
extern "C" void func_8005C904(uint8_t* rdram, recomp_context* ctx) {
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
        const int32_t round = frame.call(func_80057514, frame.call(func_80066D54, career));
        view.set(Panel::choice, round + 1);
    } else if (at == GhostList) {
        view.set(Panel::ghost_line, view.get(Panel::line));
    }
    if (recomp_func_t* const load = load_of(at)) {
        frame.call(load, panel);
        MEM_B(loaded, panel) = 1;
    } else if (shows_class(at)) {
        frame.call(func_8005E708, panel);
    } else if (at == EventPreview) {
        frame.call(func_8005F2C4, panel);
    } else {
        MEM_B(has_content, panel) = 0;
    }
    for (int32_t i = 0; i < view.get(Panel::texts_used); ++i) wdc::menu::color(frame, view.text(i), light);
    if (MEM_BU(has_content, panel) != 0) view.set(Panel::motion, Entering);
}

// USA func_8005CADC(panel): right: the next round or layout, or another value of the setting.
extern "C" void func_8005CADC(uint8_t* rdram, recomp_context* ctx) {
    step(rdram, ctx, false);
}

// USA func_8005CC1C(panel): left: the previous round or layout, or another value of the setting.
extern "C" void func_8005CC1C(uint8_t* rdram, recomp_context* ctx) {
    step(rdram, ctx, true);
}

// USA func_8005CD4C(panel, motion): starts a motion. The menus only use 0, to let it leave.
extern "C" void func_8005CD4C(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(Panel::motion, panel_object(ctx->r4)) = ctx->r5;
}

// USA func_8005CD58(panel): the round, layout or other choice it shows.
extern "C" void func_8005CD58(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(Panel::choice, panel_object(ctx->r4));
}
