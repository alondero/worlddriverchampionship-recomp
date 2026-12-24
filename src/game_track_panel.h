#pragma once
#include "game_menu.h"

extern "C" {
void func_80002060(uint8_t*, recomp_context*); // out, ROM start, ROM end, bytes or 0: read
void func_80050B40(uint8_t*, recomp_context*); // text, slot, string: set, Baby font
void func_80050BDC(uint8_t*, recomp_context*); // text, slot, string, cell width: set, Small font
void func_80051010(uint8_t*, recomp_context*); // text, on: drop shadow
void func_8006C958(uint8_t*, recomp_context*); // image, ROM address: load
void func_80074274(uint8_t*, recomp_context*); // out, format, value...: sprintf
}

// The track panel, menu + 0xFA0: a picture of 120 by 45 texels with a line of
// text above and below it. It slides in from the right and shows what the
// selected line of a page stands for: a track, an event, a team, a setting or
// a stored race. Runtime-owned, word-swapped RDRAM; game thread; no pointer is
// retained. Positions are logical picture pixels.
namespace wdc::track_panel {
using guest::address;
using guest::Frame;
using menu::career;
using menu::Color;
using menu::light;

struct Panel {
    static constexpr int cups = 0x80;           // image[2], drawn over the pictures
    static constexpr int pictures = 0xC0, image_bytes = 0x20; // image[7], 256 colours
    static constexpr int palettes = 0x1E4;      // u32[7], the pictures' RAM addresses, 0x200 bytes each
    static constexpr int front = 0x204;         // s32, 0 or 1: the picture shown; the other is loaded
    static constexpr int texts = 0x208, text_bytes = 0x38; // text[16]
    static constexpr int choice = 0x588, choices = 0x58C;  // s32, what Left and Right step through
    static constexpr int texts_used = 0x590;    // s32
    static constexpr int line = 0x594;          // s32, the page's selected line; a venue on the track pages
    static constexpr int motion = 0x5A8;        // s32 Motion
    static constexpr int x = 0x5AC;             // s32, the panel's left edge
    static constexpr int slide_x = 0x5B0;       // s32, the outgoing picture's left edge
    static constexpr int ghost_line = 0x5B4;    // s32, `line` as the ghost list left it
    static constexpr int cup_shown = 0x5BA;     // u8
    static constexpr int bytes = 0x5C0;
};
enum Motion : int32_t { Leaving = 0, Entering = 1, SlidePrevious = 2, SlideNext = 3, Still = 4 };

inline constexpr int palette_bytes = 0x200;
// The Small font's slots for the panel's texts 0 to 3.
inline constexpr int small_slot = 10;

struct View {
    uint8_t* rdram;
    const Frame& frame;
    gpr panel;

    int32_t get(int field) const { return MEM_W(field, panel); }
    void set(int field, int32_t value) const { MEM_W(field, panel) = value; }
    void show_cup(bool shown) const { MEM_B(Panel::cup_shown, panel) = shown; }
    // The picture that is out of sight, 0 or 1.
    int32_t back() const { return get(Panel::front) == 0; }
    gpr picture(int32_t index) const { return ADD32(panel, Panel::pictures + index * Panel::image_bytes); }
    gpr palette(int32_t index) const { return MEM_W(Panel::palettes + index * 4, panel); }
    gpr text(int32_t index) const { return ADD32(panel, Panel::texts + index * Panel::text_bytes); }

    void load_picture(int32_t index, int32_t rom) const { frame.call(func_8006C958, picture(index), rom); }
    void load_palette(int32_t index, int32_t rom) const {
        frame.call(func_80002060, palette(index), rom, rom + palette_bytes, 0);
    }
    void load_cup(int32_t rom) const {
        frame.call(func_8006C958, ADD32(panel, Panel::cups + back() * Panel::image_bytes), rom);
    }
    void write(int32_t index, int slot, gpr string) const { frame.call(func_80050BDC, text(index), slot, string, 0); }
    void write(int32_t index, gpr string) const { write(index, small_slot + index, string); }
    void write_baby(int32_t index, int slot, gpr string) const { frame.call(func_80050B40, text(index), slot, string); }
    template <typename... Args>
    gpr format(gpr out, gpr pattern, Args... args) const {
        frame.call(func_80074274, out, pattern, args...);
        return out;
    }
    void color_texts(int count, Color value) const {
        for (int i = 0; i < count; ++i) menu::color(frame, text(i), value);
    }
    void shadow(int32_t index) const { frame.call(func_80051010, text(index), 1); }
    // Every text in use, light with a shadow.
    void finish_texts() const {
        for (int32_t i = 0; i < get(Panel::texts_used); ++i) {
            menu::color(frame, text(i), light);
            shadow(i);
        }
    }
};

inline gpr panel_object(gpr panel) {
    wdc_require_guest_range(panel, Panel::bytes, 4);
    return panel;
}
}
