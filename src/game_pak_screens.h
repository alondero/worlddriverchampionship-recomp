#pragma once
#include "blank_screen.h"
#include "guest_memory.h"
#include "race_timebase.h"

extern "C" {
void input_take_press(uint8_t*, recomp_context*); // controller, actions: take presses; those held
void text_set_game(uint8_t*, recomp_context*); // text, slot, string: set, Game font
void text_set_color(uint8_t*, recomp_context*); // text, red, green, blue
void text_draw_centered(uint8_t*, recomp_context*); // text, y, centre x (0: the picture's): draw
void image_draw_in_tiles(uint8_t*, recomp_context*); // image, x, y, tiles, tile width, tile height: draw
void boot_draw_text_box(uint8_t*, recomp_context*); // height, lines: draws a box with texts 30 and up
}

// The Controller Pak screens of the boot scene: the warnings and questions of
// src/game_pak_prompts.cpp and the note manager of src/game_pak_manager.cpp.
// src/game_boot.cpp loads their images and decides which of them appear. They
// share one set of texts and call the Pak library directly, unlike the menu's
// Pak page (src/game_pak_page.cpp). Runtime-owned, word-swapped RDRAM; game
// thread. Logical picture coordinates, 320 by 240.
namespace wdc::pak_screens {
using guest::address;
using guest::Frame;

inline constexpr int ports = 4;
inline constexpr gpr controllers = address(wdc::timebase::current_snapshot); // records of src/game_pads.cpp
inline constexpr int controller_bytes = wdc::timebase::record_bytes;
inline constexpr int no_controller = 0x28;              // s32 in a record
enum Action : int32_t { Right = 1, Down = 2, Left = 4, Up = 8, A = 0x10, B = 0x20, CDown = 0x400, Start = 0x4000, Z = 0x8000 };

inline constexpr gpr bus_queue = address(0x800AAAB0);   // OSMesgQueue of the controller bus
inline constexpr gpr pak_handles = address(0x800AAC98); // OSPfs[4]
inline constexpr int handle_bytes = 0x68, handle_id = 0xC, id_bytes = 0x20;
inline constexpr gpr port = address(0x80092414);        // s32, the port in use
inline constexpr gpr accessories = address(0x800C77A8); // s32[4], Accessory
enum Accessory : int32_t { GoodPak = 0, RumblePak = 1, DamagedPak = 2, NoAccessory = 3 };

inline constexpr gpr texts = address(0x800C6D40);       // text objects of 0x38 bytes
inline constexpr int box_text = 30;                     // the first line in a box
inline constexpr int line_step = 10;
inline constexpr gpr line_image = address(0x800C7620);  // 220 by 1, I4, all white
inline constexpr gpr backdrop_image = address(0x800C7640);

struct Color { int red, green, blue; };
inline constexpr Color gold{255, 156, 25}, grey{175, 175, 175}, dark_grey{100, 100, 100};

inline gpr text(int32_t index) { return ADD32(texts, index * 0x38); }
inline gpr accessory_at(int32_t index) { return ADD32(accessories, index * 4); }
inline bool is_pak(int32_t accessory) { return accessory == GoodPak || accessory == DamagedPak; }

struct Screen {
    uint8_t* rdram;
    const Frame& frame;

    int32_t active_port() const { return MEM_W(0, port); }
    gpr active_pak() const { return ADD32(pak_handles, active_port() * handle_bytes); }
    int32_t accessory(int32_t index) const { return MEM_W(0, accessory_at(index)); }
    int32_t active_accessory() const { return accessory(active_port()); }

    bool pressed(Action action) const { return frame.call(input_take_press, controllers, int32_t(action)) != 0; }

    void set(int index, gpr string) const { frame.call(text_set_game, text(index), index, string); }
    template <std::size_t Count>
    void set(int first, const uint32_t (&strings)[Count]) const {
        for (std::size_t i = 0; i < Count; ++i) set(first + int(i), address(strings[i]));
    }
    void color(int32_t index, Color value) const {
        frame.call(text_set_color, text(index), value.red, value.green, value.blue);
    }
    void color(int first, int end, Color value) const {
        for (int i = first; i < end; ++i) color(i, value);
    }
    void centre(int32_t index, int y) const { frame.call(text_draw_centered, text(index), y, 0); }

    // The selected line changes between two greys every frame. `dark` is a u8.
    void blink(gpr dark, int32_t index) const {
        color(index, MEM_BU(0, dark) != 0 ? dark_grey : grey);
        MEM_B(0, dark) = MEM_BU(0, dark) == 0;
    }

    void begin_list() const {
        frame.call(frame_begin_scene_list);
        frame.call(frame_run_scene_list);
    }
    void set_up_picture() const {
        frame.call(frame_begin_list);
        const gpr size = MEM_W(0, address(0x8007D75C)); // s32 width, height
        frame.call(frame_set_scissor, 0, 0, int32_t(MEM_W(0, size)), int32_t(MEM_W(4, size)));
    }
    void clear() const { frame.call(frame_fill_picture, 0, 0, 0); }
    void backdrop() const {
        clear();
        frame.call(image_draw_in_tiles, backdrop_image, 0, 0, 120, 32, 20);
    }
    void box(int height, int lines) const { frame.call(boot_draw_text_box, height, lines); }
    void submit() const { frame.call(frame_submit); }

    // A whole picture with nothing but a box.
    void show_box(int height, int lines) const {
        begin_list();
        set_up_picture();
        backdrop();
        box(height, lines);
        submit();
    }
};
}
