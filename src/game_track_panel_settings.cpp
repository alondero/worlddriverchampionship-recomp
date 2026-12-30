#include "game_track_panel.h"
#include "guest_globals.h"
#include "guest_texts.h"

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

// The options a Controller Pak stores, at options.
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

// The lines of the two pages.
enum Setting : uint32_t { Music, Effects, Speedometer, ScreenDisplay, Transmission, CarView, Gamma, settings };
enum VersusSetting : int32_t { Laps, ComputerCars, CatchUp, Score, versus_settings };

// A line's title and its packed picture in the ROM. All share one palette.
struct Line { uint32_t title; int32_t picture; };
constexpr int32_t settings_palette = 0xA4E190, versus_picture = 0xA50AF0;
constexpr Line setting_lines[settings] = {
    {rom_text::music.address, 0xA4C500}, // "music"
    {rom_text::sfx.address, 0xA4E390}, // "sfx"
    {rom_text::speedometer.address, 0xA4B940}, // "speedometer"
    {rom_text::screen_display.address, 0xA4D8D0}, // "Screen display"
    {rom_text::transmission.address, 0xA4B1C0}, // "Transmission"
    {rom_text::car_view.address, 0xA4D330}, // "Car View"
    {rom_text::gamma_correct.address, 0xA4CC30}, // "gamma correct"
};
constexpr Line versus_lines[versus_settings] = {
    {rom_text::lap_count.address, 0xA4FA20}, // "lap count"
    {rom_text::computer_cars.address, 0xA4EA90}, // "computer cars"
    {rom_text::catch_up.address, 0xA4F140}, // "catch up"
    {rom_text::player_1_number.address, 0xA50010}, // "player 1 - %d"
};
constexpr uint32_t transmissions[] = {rom_text::automatic.address, rom_text::manual.address, rom_text::ask.address}; // "Automatic", "Manual", "Ask"
constexpr uint32_t views[] = {rom_text::inside.address, rom_text::inside_with_mirror.address, rom_text::outside.address};         // "Inside", "Inside with Mirror", "outside"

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
    static constexpr uint32_t blanks[] = {globals::settings_blank_1.address, globals::settings_blank_2.address, globals::settings_blank_3.address};
    static constexpr uint32_t volume_names[] = {rom_text::volume.address, rom_text::volume_2.address}, volume_formats[] = {rom_text::number_format_25.address, rom_text::number_format_26.address};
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
            write_number(view, frame.local(0x34), address(volume_formats[line]), MEM_W(Options::music + line * 4, globals::options));
            break;
        case Speedometer:
            view.write(1, MEM_BU(Options::units, globals::options) == 'M' ? rom_text::mph : rom_text::kph);
            break;
        case ScreenDisplay: {
            const int screen = MEM_BU(Options::screen, globals::options);
            if (screen == 'L' || screen == 'N') view.write(1, screen == 'L' ? rom_text::hi_res_letterbox : rom_text::normal);
            break;
        }
        case Transmission:
            if (const uint32_t value = MEM_W(Options::transmission, globals::options); value < 3) view.write(1, address(transmissions[value]));
            break;
        case CarView:
            if (const uint32_t value = MEM_W(Options::view, globals::options); value < 3) view.write(1, address(views[value]));
            break;
        case Gamma:
            view.write(1, MEM_BU(Options::gamma, globals::options) != 0 ? rom_text::on : rom_text::off);
            break;
        }
        view.load_picture(view.back(), setting_lines[line].picture);
    }
    view.color_texts(3, light);
    globals::music_volume(rdram) = uint32_t(MEM_W(Options::music, globals::options)) * volume_scale;
    globals::effects_volume(rdram) = uint32_t(MEM_W(Options::effects, globals::options)) * volume_scale;
}

// track_panel_load_versus_score(panel): the versus page: how many races each player has won.
extern "C" void track_panel_load_versus_score(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x40);
    const View view{rdram, frame, panel};
    const gpr line = frame.local(0x38);
    view.load_palette(view.back(), settings_palette);
    view.load_picture(view.back(), versus_picture);
    view.write(0, rom_text::player_1_2);
    view.write(1, rom_text::player_2_2);
    view.write(2, view.format(line, rom_text::number_format_27, frame.call(career_first_versus_wins, globals::career)));
    view.write(3, view.format(line, rom_text::number_format_28, frame.call(career_second_versus_wins, globals::career)));
    view.color_texts(4, light);
}

// track_panel_load_versus_option(panel): the selected line of the versus options. The last
// line shows the score.
extern "C" void track_panel_load_versus_option(uint8_t* rdram, recomp_context* ctx) {
    static constexpr uint32_t blanks[] = {rom_text::space_12.address, rom_text::space_13.address, rom_text::space_14.address};
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x48);
    const View view{rdram, frame, panel};
    const gpr text = frame.local(0x34);
    view.load_palette(view.back(), settings_palette);
    for (int i = 0; i < 3; ++i) view.write(i, address(blanks[i]));
    const uint32_t line = view.get(Panel::line);
    if (line < versus_settings) {
        const gpr title = address(versus_lines[line].title);
        view.write(0, line == Score ? view.format(text, title, frame.call(career_first_versus_wins, globals::career)) : title);
        switch (line) {
        case Laps:
            write_number(view, text, rom_text::number_format_29, frame.call(career_versus_laps));
            break;
        case ComputerCars:
            view.write(1, MEM_BU(Options::rivals, globals::options) != 0 ? rom_text::on_2 : rom_text::off_2);
            break;
        case CatchUp:
            view.write(1, MEM_BU(Options::catch_up, globals::options) != 0 ? rom_text::on_3 : rom_text::off_3);
            break;
        case Score:
            view.write(1, view.format(text, rom_text::player_2_number, frame.call(career_second_versus_wins, globals::career)));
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
        MEM_B(option, globals::options) = MEM_BU(option, globals::options) == one ? other : one;
    };
    switch (line) {
    case Music:
    case Effects: {
        const gpr volume = ADD32(globals::options, Options::music + line * 4);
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
        MEM_W(option, globals::options) = int32_t(uint32_t(MEM_W(option, globals::options)) + (back ? 1 : 2)) % 3;
        break;
    }
    case Gamma:
        MEM_B(Options::gamma, globals::options) = MEM_BU(Options::gamma, globals::options) == 0;
        break;
    }
}

// track_panel_change_versus_option(panel, back): changes the selected versus option.
extern "C" void track_panel_change_versus_option(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = panel_object(ctx->r4);
    const int32_t back = ctx->r5 & 0xFF;
    const Frame frame(rdram, ctx, 0x18);
    const auto toggle = [&](int option) { MEM_B(option, globals::options) = MEM_BU(option, globals::options) == 0; };
    switch (int32_t(MEM_W(Panel::line, panel))) {
    case Laps: frame.call(career_change_versus_laps, globals::career, back); break;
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
