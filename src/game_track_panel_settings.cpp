#include "game_track_panel.h"

extern "C" {
void text_set_big_number(uint8_t*, recomp_context*); // text, slot, string: set, Number font
void career_first_versus_wins(uint8_t*, recomp_context*); // career: versus races won by player 1
void career_second_versus_wins(uint8_t*, recomp_context*); // career: versus races won by player 2
void career_versus_laps(uint8_t*, recomp_context*); // : laps chosen for a versus race
void career_change_versus_laps(uint8_t*, recomp_context*); // career, back: the next number of versus laps
}

// The track panel as a page of settings: a title above, the value below and a
// picture. Left and Right change the setting of the selected line. Also the
// panel's motion. src/game_track_panel_pages.cpp has its other contents.
// Game thread; a0 is the panel.
namespace {
using namespace wdc::track_panel;

// The options a Controller Pak stores, at 80099970.
constexpr gpr options = address(0x80099970);
struct Options {
    static constexpr int music = 0x0, effects = 0x4;         // s32, 0 to 9
    static constexpr int transmission = 0x8;                 // s32: automatic, manual, ask
    static constexpr int view = 0xC;                         // s32: inside, inside with mirror, outside
    static constexpr int units = 0x10;                       // u8: 'M' for MPH, 'K' for KPH
    static constexpr int screen = 0x11;                      // u8: 'N' normal, 'L' hi-res letterbox
    static constexpr int gamma = 0x12;                       // u8
    static constexpr int rivals = 0x14, catch_up = 0x15;     // u8, for versus races
};
constexpr int most_volume = 9, volume_scale = 7;
constexpr gpr music_volume = address(0x800927A4), effects_volume = address(0x8009297C); // s32, 0 to 63

// The lines of the two pages.
enum Setting : uint32_t { Music, Effects, Speedometer, ScreenDisplay, Transmission, CarView, Gamma, settings };
enum VersusSetting : int32_t { Laps, ComputerCars, CatchUp, Score, versus_settings };

// A line's title and its packed picture in the ROM. All share one palette.
struct Line { uint32_t title; int32_t picture; };
constexpr int32_t settings_palette = 0xA4E190, versus_picture = 0xA50AF0;
constexpr Line setting_lines[settings] = {
    {0x8009FABC, 0xA4C500}, // "music"
    {0x8009FAD0, 0xA4E390}, // "sfx"
    {0x8009FAE0, 0xA4B940}, // "speedometer"
    {0x8009FAF4, 0xA4D8D0}, // "Screen display"
    {0x8009FB20, 0xA4B1C0}, // "Transmission"
    {0x8009FB48, 0xA4D330}, // "Car View"
    {0x8009FB78, 0xA4CC30}, // "gamma correct"
};
constexpr Line versus_lines[versus_settings] = {
    {0x8009FC9C, 0xA4FA20}, // "lap count"
    {0x8009FCAC, 0xA4EA90}, // "computer cars"
    {0x8009FCC4, 0xA4F140}, // "catch up"
    {0x8009FCD8, 0xA50010}, // "player 1 - %d"
};
constexpr uint32_t transmissions[] = {0x8009FB30, 0x8009FB3C, 0x8009FB44}; // "Automatic", "Manual", "Ask"
constexpr uint32_t views[] = {0x8009FB54, 0x8009FB5C, 0x8009FB70};         // "Inside", "Inside with Mirror", "outside"

// A number in the large font, below the title.
void write_number(const View& view, gpr line, gpr pattern, int32_t value) {
    view.format(line, pattern, value);
    view.frame.call(text_set_big_number, view.text(2), 0, line);
}

// Where the panel rests and how it moves, in pixels for each step.
constexpr int away_x = 320, rest_x = 175, panel_step = 8;
constexpr int slide_step = 6, first_x = 56, last_x = 295; // the picture leaves on either side
}

// track_panel_load_setting(panel): the selected line of the settings page. It also
// applies both volumes.
extern "C" void track_panel_load_setting(uint8_t* rdram, recomp_context* ctx) {
    static constexpr uint32_t blanks[] = {0x8009FAB0, 0x8009FAB4, 0x8009FAB8};
    static constexpr uint32_t volume_names[] = {0x8009FAC4, 0x8009FAD4}, volume_formats[] = {0x8009FACC, 0x8009FADC};
    constexpr gpr miles = address(0x8009FAEC), kilometres = address(0x8009FAF0);    // "MPH", "KPH"
    constexpr gpr normal = address(0x8009FB04), letterbox = address(0x8009FB0C);    // "normal", "hi-res letterbox"
    constexpr gpr on = address(0x8009FB88), off = address(0x8009FB8C);
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x48);
    const View view{rdram, frame, panel};
    view.load_palette(view.back(), settings_palette);
    view.set(Panel::texts_used, 0);
    for (int i = 0; i < 3; ++i) view.write(i, address(blanks[i]));
    const uint32_t line = view.get(Panel::line);
    if (line < settings) {
        view.write(0, address(setting_lines[line].title));
        switch (line) {
        case Music:
        case Effects:
            view.write(1, address(volume_names[line]));
            write_number(view, frame.local(0x34), address(volume_formats[line]), MEM_W(Options::music + line * 4, options));
            break;
        case Speedometer:
            view.write(1, MEM_BU(Options::units, options) == 'M' ? miles : kilometres);
            break;
        case ScreenDisplay: {
            const int screen = MEM_BU(Options::screen, options);
            if (screen == 'L' || screen == 'N') view.write(1, screen == 'L' ? letterbox : normal);
            break;
        }
        case Transmission:
            if (const uint32_t value = MEM_W(Options::transmission, options); value < 3) view.write(1, address(transmissions[value]));
            break;
        case CarView:
            if (const uint32_t value = MEM_W(Options::view, options); value < 3) view.write(1, address(views[value]));
            break;
        case Gamma:
            view.write(1, MEM_BU(Options::gamma, options) != 0 ? on : off);
            break;
        }
        view.load_picture(view.back(), setting_lines[line].picture);
    }
    view.color_texts(3, light);
    MEM_W(0, music_volume) = uint32_t(MEM_W(Options::music, options)) * volume_scale;
    MEM_W(0, effects_volume) = uint32_t(MEM_W(Options::effects, options)) * volume_scale;
}

// track_panel_load_versus_score(panel): the versus page: how many races each player has won.
extern "C" void track_panel_load_versus_score(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr player_1 = address(0x8009FC70), player_2 = address(0x8009FC7C);     // "player 1", "player 2"
    constexpr gpr wins_1 = address(0x8009FC88), wins_2 = address(0x8009FC8C);         // "%d"
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x40);
    const View view{rdram, frame, panel};
    const gpr line = frame.local(0x38);
    view.load_palette(view.back(), settings_palette);
    view.load_picture(view.back(), versus_picture);
    view.write(0, player_1);
    view.write(1, player_2);
    view.write(2, view.format(line, wins_1, frame.call(career_first_versus_wins, career)));
    view.write(3, view.format(line, wins_2, frame.call(career_second_versus_wins, career)));
    view.color_texts(4, light);
}

// track_panel_load_versus_option(panel): the selected line of the versus options. The last
// line shows the score.
extern "C" void track_panel_load_versus_option(uint8_t* rdram, recomp_context* ctx) {
    static constexpr uint32_t blanks[] = {0x8009FC90, 0x8009FC94, 0x8009FC98};
    constexpr gpr laps_format = address(0x8009FCA8), player_2_format = address(0x8009FCE8); // "%d", "player 2 - %d"
    constexpr gpr rivals_on = address(0x8009FCBC), rivals_off = address(0x8009FCC0);
    constexpr gpr catch_up_on = address(0x8009FCD0), catch_up_off = address(0x8009FCD4);
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x48);
    const View view{rdram, frame, panel};
    const gpr text = frame.local(0x34);
    view.load_palette(view.back(), settings_palette);
    for (int i = 0; i < 3; ++i) view.write(i, address(blanks[i]));
    const uint32_t line = view.get(Panel::line);
    if (line < versus_settings) {
        const gpr title = address(versus_lines[line].title);
        view.write(0, line == Score ? view.format(text, title, frame.call(career_first_versus_wins, career)) : title);
        switch (line) {
        case Laps:
            write_number(view, text, laps_format, frame.call(career_versus_laps));
            break;
        case ComputerCars:
            view.write(1, MEM_BU(Options::rivals, options) != 0 ? rivals_on : rivals_off);
            break;
        case CatchUp:
            view.write(1, MEM_BU(Options::catch_up, options) != 0 ? catch_up_on : catch_up_off);
            break;
        case Score:
            view.write(1, view.format(text, player_2_format, frame.call(career_second_versus_wins, career)));
            break;
        }
        view.load_picture(view.back(), versus_lines[line].picture);
    }
    view.color_texts(2, light);
}

// track_panel_change_setting(panel, back): changes the selected setting. Volumes stop at
// their ends. Transmission and view go round, and there Left (`back`) steps
// forwards. The others have two values.
extern "C" void track_panel_change_setting(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = panel_object(ctx->r4);
    const bool back = (ctx->r5 & 0xFF) != 0;
    const uint32_t line = MEM_W(Panel::line, panel);
    const auto flip = [&](int option, char one, char other) {
        MEM_B(option, options) = MEM_BU(option, options) == one ? other : one;
    };
    switch (line) {
    case Music:
    case Effects: {
        const gpr volume = ADD32(options, Options::music + line * 4);
        const int32_t value = MEM_W(0, volume);
        if (back ? value > 0 : value < most_volume) MEM_W(0, volume) = value + (back ? -1 : 1);
        break;
    }
    case Speedometer:
        flip(Options::units, 'M', 'K');
        break;
    case ScreenDisplay:
        flip(Options::screen, 'L', 'N');
        break;
    case Transmission:
    case CarView: {
        const int option = line == Transmission ? Options::transmission : Options::view;
        MEM_W(option, options) = int32_t(uint32_t(MEM_W(option, options)) + (back ? 1 : 2)) % 3;
        break;
    }
    case Gamma:
        MEM_B(Options::gamma, options) = MEM_BU(Options::gamma, options) == 0;
        break;
    }
}

// track_panel_change_versus_option(panel, back): changes the selected versus option.
extern "C" void track_panel_change_versus_option(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = panel_object(ctx->r4);
    const int32_t back = ctx->r5 & 0xFF;
    const Frame frame(rdram, ctx, 0x18);
    const auto toggle = [&](int option) { MEM_B(option, options) = MEM_BU(option, options) == 0; };
    switch (int32_t(MEM_W(Panel::line, panel))) {
    case Laps: frame.call(career_change_versus_laps, career, back); break;
    case ComputerCars: toggle(Options::rivals); break;
    case CatchUp: toggle(Options::catch_up); break;
    }
}

// track_panel_move(panel): one step of its motion. The panel enters and leaves
// on the right. When a slide ends, the other picture becomes the front one.
extern "C" void track_panel_move(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = panel_object(ctx->r4);
    const auto get = [&](int field) { return int32_t(MEM_W(field, panel)); };
    const auto set = [&](int field, int32_t value) { MEM_W(field, panel) = value; };
    const auto end_slide = [&] {
        set(Panel::motion, Still);
        set(Panel::front, get(Panel::front) == 0);
        set(Panel::slide_x, get(Panel::x));
    };
    const int32_t x = get(Panel::x), slide = get(Panel::slide_x);
    switch (get(Panel::motion)) {
    case Leaving:
        if (x < away_x) {
            set(Panel::x, x + panel_step);
        } else {
            set(Panel::motion, Still);
            set(Panel::choice, 0);
        }
        break;
    case Entering:
        if (x > rest_x) set(Panel::x, x - panel_step);
        else set(Panel::motion, Still);
        break;
    case SlideNext:
        if (slide >= first_x) set(Panel::slide_x, slide - slide_step);
        else end_slide();
        break;
    case SlidePrevious:
        if (slide < last_x) set(Panel::slide_x, slide + slide_step);
        else end_slide();
        break;
    }
}
