#include "game_menu.h"
#include "game_framerate.h"
#include "game_picture_lines.h"
#include "race_timebase.h"

#include <initializer_list>

extern "C" {
void func_800020B0(uint8_t*, recomp_context*); // ROM start: unpacked bytes
void func_80002060(uint8_t*, recomp_context*); // out, ROM start, ROM end, bytes or 0: read
void func_80002200(uint8_t*, recomp_context*); // out, ROM start, async: read and unpack
void func_80003658(uint8_t*, recomp_context*); // pad, buttons: takes a press, 0 when there is none
void func_8000FBE0(uint8_t*, recomp_context*); // layout, players: requests a new view layout
void func_800217CC(uint8_t*, recomp_context*); // voices without music
void func_80021850(uint8_t*, recomp_context*); // voices beside music
void func_800241C0(uint8_t*, recomp_context*); // clears the whole picture in the next 3 frames
void func_800245AC(uint8_t*, recomp_context*); // left, top, width, height: scissor
void func_8003C9DC(uint8_t*, recomp_context*); // bytes: allocate
void func_80044504(uint8_t*, recomp_context*); // channel, sample, volume, pitch: plays a sound effect
void func_8004654C(uint8_t*, recomp_context*); // sets the pause menu's texts
void func_80046A04(uint8_t*, recomp_context*); // lower: changes the selected setting
void func_80050710(uint8_t*, recomp_context*); // big slots, small slots: loads the number font
void func_80050810(uint8_t*, recomp_context*); // baby, small, ticker, game, small game slots: loads the letter fonts
void func_80050E24(uint8_t*, recomp_context*); // text, slot, string: set
void func_80051028(uint8_t*, recomp_context*); // text, x, y: draw
void func_80051114(uint8_t*, recomp_context*); // text, y, centre x (0: the picture's): draw
void func_8006C910(uint8_t*, recomp_context*); // image, width, height, format
void func_8006C9C4(uint8_t*, recomp_context*); // image, red, green, blue
void func_8006CA28(uint8_t*, recomp_context*); // image: its texels
void func_8006CA34(uint8_t*, recomp_context*); // image, texels
void func_8006CA7C(uint8_t*, recomp_context*); // image, x, y, width, height: fill
void func_8006D22C(uint8_t*, recomp_context*); // image, x, y, first column, width: draw
void func_80074274(uint8_t*, recomp_context*); // out, format, value: sprintf
}

// The race's pause panel: its start, its settings and its picture.
// src/game_pause_menu.cpp sets the texts, handles the pads and lists the lines.
// Game thread; fixed USA addresses.
namespace {
using namespace wdc::menu;

// 14 texts: lines 0 to 5, the values 6 to 9 of lines 1 to 4, the answers 10
// "no" and 11 "yes", 12 the question, and 13 unused.
constexpr gpr texts = address(0x800DE630);
constexpr int text_count = 14, first_value = 6, music_value = 7, effects_value = 8, resolution_value = 9;
constexpr int no_text = 10, yes_text = 11, question_text = 12;
enum Line { Resume, Restart, MusicVolume, EffectsVolume, Resolution, Leave };

constexpr gpr selected = address(0x800DE940);        // s32, a line, or 0 "no" and 1 "yes"
constexpr gpr edge_image = address(0x800DE948), panel_image = address(0x800DE968); // I4 images
constexpr gpr top = address(0x800DE988), left = address(0x800DE98C); // s32, pixels
constexpr gpr unknown_990 = address(0x800DE990);     // s32, cleared here and never read
constexpr gpr confirming = address(0x800DE994);      // u8
constexpr gpr raise_requested = address(0x800DE995); // u8, set by func_8004580C
constexpr gpr line_count = address(0x800DE998);
constexpr gpr paused = address(wdc::timebase::race_held), next_paused = address(0x80092C50);
constexpr gpr blink = address(0x80092C54), only_player = address(0x80092C58); // s32; -1 for no player
constexpr gpr kind = address(0x800923E4), replay = address(0x800923E8);
constexpr int championship = 2, last_kind = 9;
constexpr gpr results_page = address(0x80092CB0);
constexpr gpr pads = address(wdc::timebase::current_snapshot), pad_count = address(0x80080D94);
constexpr int pad_bytes = wdc::timebase::record_bytes, accept = 0x10;

// Layout 1 is the letterboxed H-RES picture; `high_resolution` is the texts' copy.
constexpr gpr layout = address(0x8007E578), view_count = address(0x8007E574);
constexpr gpr high_resolution = address(0x80099C60);
constexpr gpr display = address(0x8007D75C); // descriptor: s32 width, height

// The settings: s32 volumes of 0 to 9 and a letter for the resolution.
constexpr gpr music_setting = address(0x80099970), effects_setting = address(0x80099974);
constexpr gpr resolution_setting = address(0x80099981);
constexpr int most_volume = 9, volume_scale = 7, high_letter = 'L', normal_letter = 'N';
constexpr gpr music_volume = address(0x800927A4), effects_volume = address(0x8009297C); // 0 to 64

constexpr Color gold{0xFF, 0x9C, 0x19}, silver{0xC8, 0xC8, 0xC8};
constexpr Color upper_edge{0x98, 0xBD, 0xD9}, second_edge{3, 0x16, 0x2E}, lower_edge{0x70, 0x8A, 0xA0};
constexpr int strips = 3, strip_height = 22, panel_width = 130, side_height = 67;

constexpr uint32_t panel_file = 0xA0E240;                      // packed, 192 by 22
constexpr uint32_t edge_file = 0x9B27F0, edge_end = 0x9B2890;  // 304 by 1

constexpr gpr high_text = address(0x8009D640), normal_text = address(0x8009D648); // "hi-res", "norm"
constexpr gpr no = address(0x8009D738), yes = address(0x8009D73C);                // "no", "yes"
constexpr gpr really_exit = address(0x8009D740), really_retire = address(0x8009D750); // "really exit ?", "really retire ?"
constexpr gpr music_format = address(0x8009D760), effects_format = address(0x8009D764); // "%d"

gpr text(int32_t index) { return ADD32(texts, uint32_t(index) * Menu::label_bytes); }

struct Panel {
    uint8_t* rdram;
    const Frame& frame;
    int32_t shown_from = 0; // see CentredLines

    int32_t get(gpr global) const { return MEM_W(0, global); }
    void set_text(int index, gpr string) const { frame.call(func_80050E24, text(index), index, string); }
    void click() const { frame.call(func_80044504, 6, 0x3E, 0x4000, 0x20000); }

    // The panel sits 60 lines higher on the letterboxed picture. Returns whether
    // that is what is shown.
    bool place(int32_t normal_top) const {
        MEM_W(0, high_resolution) = get(layout) == 1;
        const bool high = get(high_resolution) != 0;
        MEM_W(0, top) = high ? 0x1E : normal_top;
        MEM_W(0, left) = high ? 0x61 : 0x5F;
        return high;
    }

    // The line of the picture that is `down` from the panel's top.
    int32_t row(int32_t down) const { return shown_from + get(top) + down; }

    void draw_strip(gpr image, int32_t down, int32_t width) const {
        frame.call(func_8006D22C, image, get(left), row(down), 0, width);
    }
    void draw_edge(Color value, int32_t down, int32_t width) const {
        frame.call(func_8006C9C4, edge_image, value.red, value.green, value.blue);
        draw_strip(edge_image, down, width);
    }
    void draw_background() const {
        for (int i = 0; i < strips; ++i) draw_strip(panel_image, i * strip_height, panel_width);
        draw_edge(upper_edge, -2, panel_width + 1);
        draw_edge(second_edge, -1, panel_width);
        draw_edge(lower_edge, 65, panel_width + 1);
        for (int across : {0, panel_width})
            frame.call(func_8006CA7C, edge_image, get(left) + across, row(-1), 1, side_height);
    }

    // Lines from `down` on, `spacing` apart, each with its value beside it.
    void draw_lines(std::initializer_list<int> lines, int32_t down, int32_t spacing) const {
        for (int line : lines) {
            frame.call(func_80051028, text(line), get(left) + 5, row(down));
            if (line >= Restart && line <= Resolution) {
                const int32_t across = line == Resolution ? 0x5B : 0x6A;
                frame.call(func_80051028, text(first_value + line - 1), get(left) + across, row(down));
            }
            down += spacing;
        }
    }
    void draw_menu() const {
        // Practice, qualifying and test drives cannot restart; a replay cannot
        // be left here either.
        const auto is = [&](int race) { return get(kind) == race; };
        const bool no_restart = is(0) || is(8) || is(9) || is(1);
        if (get(replay) != 0) draw_lines({Resume, MusicVolume, EffectsVolume, Resolution}, 7, 14);
        else if (no_restart) draw_lines({Resume, MusicVolume, EffectsVolume, Resolution, Leave}, 5, 11);
        else draw_lines({Resume, Restart, MusicVolume, EffectsVolume, Resolution, Leave}, 2, 10);
    }
    void draw_question() const {
        if (wdc::framerate::counts_picture()) MEM_W(0, blink) = get(blink) + 1;
        if (get(blink) >= 4) MEM_W(0, blink) = 0;
        if (get(blink) == 1) color(frame, text(no_text + get(selected)), gold);
        if (get(blink) == 0) color(frame, text(no_text + get(selected)), silver);
        frame.call(func_80051114, text(question_text), row(0xA), 0);
        frame.call(func_80051028, text(no_text), 0x7D, row(0x25));
        frame.call(func_80051028, text(yes_text), 0xAF, row(0x25));
    }

    // Moves a volume one down or up, if it can. Returns whether it did.
    bool step(gpr setting, bool lower) const {
        if (lower ? get(setting) <= 0 : get(setting) >= most_volume) return false;
        move(setting, lower);
        return true;
    }
    void move(gpr setting, bool lower) const { MEM_W(0, setting) = get(setting) + (lower ? -1 : 1); }
    void show_volume(gpr setting, gpr volume, gpr format, int value_text) const {
        const gpr line = frame.local(0x28);
        MEM_W(0, volume) = get(setting) * volume_scale;
        frame.call(func_80074274, line, format, get(setting));
        set_text(value_text, line);
    }
};
}

// USA func_80044F60(): the panel's update after the race's. A press of the
// button that raises a setting takes effect here.
extern "C" void func_80044F60(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0, paused) != 0 && MEM_BU(0, raise_requested) != 0) frame.call(func_80046A04, 0);
}

// USA func_80044FA8(): called before the race is drawn. It tests whether the
// race is paused and does nothing with the answer.
extern "C" void func_80044FA8(uint8_t*, recomp_context*) {
}

// USA func_80044FC8(): draws the panel, last in the frame: the menu, or the
// question before leaving with its chosen answer blinking every four frames.
extern "C" void func_80044FC8(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    const Panel panel{rdram, frame};
    if (panel.get(paused) == 0) return;
    frame.call(func_800241C0);
    if ((panel.get(layout) == 1) != panel.get(high_resolution))
        panel.set_text(resolution_value, panel.place(0x5A) ? high_text : normal_text);
    const gpr picture = MEM_W(0, display);
    frame.call(func_800245AC, 0, 0, MEM_W(0, picture), MEM_W(4, picture));
    const wdc::hud::CentredLines lines(rdram);
    const Panel shown{rdram, frame, lines(0)};
    shown.draw_background();
    if (MEM_BU(0, confirming) == 0) shown.draw_menu();
    else shown.draw_question();
}

// USA func_800461C8(): starts a frame. A pause or its end takes effect here.
extern "C" void func_800461C8(uint8_t* rdram, recomp_context*) {
    MEM_W(0, paused) = MEM_W(0, next_paused);
}

// USA func_800461F8(player): pauses the race for that player, who alone works
// the menu, or resumes it, from the next frame on.
extern "C" void func_800461F8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t player = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    const Panel panel{rdram, frame};
    MEM_W(0, next_paused) = panel.get(paused) == 0;
    if (panel.get(next_paused) == 0) {
        MEM_W(0, only_player) = -1;
        return;
    }
    MEM_W(0, only_player) = player;
    MEM_W(0, selected) = Resume;
    MEM_W(0, unknown_990) = 0;
    MEM_W(0, line_count) = panel.get(replay) != 0 ? 5 : 6;
    frame.call(func_8004654C);
    for (int i = 0; i < text_count; ++i) color(frame, text(i), silver);
    color(frame, text(Resume), gold);
    // A press from the race does not choose a line.
    for (int32_t i = 0; i < panel.get(pad_count); ++i) frame.call(func_80003658, ADD32(pads, i * pad_bytes), accept);
}

// USA func_80046374(): sets the panel up for a race: its fonts, its two images,
// for which it allocates memory, and its texts.
extern "C" void func_80046374(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    const Panel panel{rdram, frame};
    MEM_W(0, paused) = 0;
    MEM_W(0, next_paused) = 0;
    MEM_W(0, only_player) = -1;
    panel.place(0x59);
    frame.call(func_80050710, 8, 8);
    frame.call(func_80050810, 0, 0, 0, text_count, 8);
    const int32_t panel_bytes = frame.call(func_800020B0, panel_file);
    frame.call(func_8006CA34, panel_image, frame.call(func_8003C9DC, panel_bytes));
    frame.call(func_8006CA34, edge_image, frame.call(func_8003C9DC, edge_end - edge_file));
    frame.call(func_80002200, frame.call(func_8006CA28, panel_image), panel_file, 0);
    frame.call(func_8006C910, panel_image, 192, strip_height, 1);
    frame.call(func_8006C9C4, panel_image, 0, 0, 0);
    frame.call(func_80002060, frame.call(func_8006CA28, edge_image), edge_file, edge_end, 0);
    frame.call(func_8006C910, edge_image, 304, 1, 1);
    frame.call(func_8004654C);
}

// USA func_80046900(): asks before leaving the race, with "no" chosen.
extern "C" void func_80046900(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const Panel panel{rdram, frame};
    MEM_W(0, selected) = 0;
    MEM_B(0, confirming) = 1;
    panel.set_text(no_text, no);
    panel.set_text(yes_text, yes);
    if (const uint32_t race = panel.get(kind); race <= last_kind)
        panel.set_text(question_text, race == championship ? really_retire : really_exit);
    color(frame, text(no_text), gold);
}

// USA func_80046A04(lower): changes the setting on the selected line. A volume
// goes one down if `lower`, else up; music voices are given up at volume 0 and
// taken back at 1. The resolution just changes over, from what is shown now.
extern "C" void func_80046A04(uint8_t* rdram, recomp_context* ctx) {
    const bool lower = uint8_t(ctx->r4) != 0;
    const Frame frame(rdram, ctx, 0x30);
    const Panel panel{rdram, frame};
    MEM_B(0, raise_requested) = 0;
    switch (panel.get(selected)) {
    case MusicVolume:
        if (lower ? panel.get(music_setting) > 0 : panel.get(music_setting) < most_volume) {
            panel.click();
            panel.move(music_setting, lower);
            if (lower && panel.get(music_setting) == 0) frame.call(func_800217CC);
            if (!lower && panel.get(music_setting) == 1) frame.call(func_80021850);
        }
        panel.show_volume(music_setting, music_volume, music_format, music_value);
        break;
    case EffectsVolume:
        if (panel.step(effects_setting, lower)) panel.click();
        panel.show_volume(effects_setting, effects_volume, effects_format, effects_value);
        break;
    case Resolution: {
        panel.click();
        const bool high = panel.get(high_resolution) != 0;
        MEM_B(0, resolution_setting) = high ? normal_letter : high_letter;
        frame.call(func_8000FBE0, high ? 0 : 1, panel.get(view_count) / 2);
        break;
    }
    }
}

// USA func_80046D00(): called after the race's update. It tests whether the
// results are shown and does nothing with the answer.
extern "C" void func_80046D00(uint8_t*, recomp_context*) {
}

// USA func_80046D20(): the same, called before the race is drawn.
extern "C" void func_80046D20(uint8_t*, recomp_context*) {
}
