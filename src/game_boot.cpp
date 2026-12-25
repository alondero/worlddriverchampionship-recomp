#include "blank_screen.h"
#include "game_warp.h"
#include "race_timebase.h"

extern "C" {
void func_8000110C(uint8_t*, recomp_context*); // display mode: set
void func_80001CA4(uint8_t*, recomp_context*); // enters the section 8007D858 counts
void func_80001CC8(uint8_t*, recomp_context*); // leaves it
void func_80002060(uint8_t*, recomp_context*); // out, ROM start, ROM end, async: read
void func_800020B0(uint8_t*, recomp_context*); // ROM start: unpacked bytes
void func_80002168(uint8_t*, recomp_context*); // buffer, bytes: unpacker work area
void func_80002200(uint8_t*, recomp_context*); // out, ROM start, async: read and unpack
void func_80003658(uint8_t*, recomp_context*); // pad, buttons: whether any is held
void func_800252D0(uint8_t*, recomp_context*); // waits for the graphics tasks
void func_80025378(uint8_t*, recomp_context*); // command, packet and work arena bytes
void func_8002C3B8(uint8_t*, recomp_context*); // pads: read now
void func_80038164(uint8_t*, recomp_context*); // no-controller warning: open
void func_8003824C(uint8_t*, recomp_context*); // memory warning: open
void func_800382FC(uint8_t*, recomp_context*); // no-Pak dialog: open
void func_80038454(uint8_t*, recomp_context*); // no-Pak dialog: 0 open, 1 retry, 2 go on
void func_800386C0(uint8_t*, recomp_context*); // new-Pak notice: open
void func_800387F8(uint8_t*, recomp_context*); // new-Pak notice: done
void func_8003897C(uint8_t*, recomp_context*); // warning: one frame, 0 when done
void func_80039318(uint8_t*, recomp_context*); // repairs the Pak
void func_80039608(uint8_t*, recomp_context*); // damaged-Pak dialog: choice
void func_8003A5F0(uint8_t*, recomp_context*); // Pak manager: open
void func_8003AB80(uint8_t*, recomp_context*); // Pak manager: done
void func_8003B264(uint8_t*, recomp_context*); // whether the save fits the Pak
void func_8003B6A0(uint8_t*, recomp_context*); // no-room dialog: 0 open, 2 manage the Pak
void func_8003B8DC(uint8_t*, recomp_context*); // reads each Pak's state
void func_8003B984(uint8_t*, recomp_context*); // scans for Paks: whether one is there
void func_8003C9A4(uint8_t*, recomp_context*); // empties the heap
void func_8003C9DC(uint8_t*, recomp_context*); // bytes: allocate
void func_80050810(uint8_t*, recomp_context*); // text renderer setup
void func_8006C910(uint8_t*, recomp_context*); // sprite, width, height, format
void func_8006C9C4(uint8_t*, recomp_context*); // sprite, red, green, blue
void func_8006CA1C(uint8_t*, recomp_context*); // sprite, palette
void func_8006CA28(uint8_t*, recomp_context*); // sprite: its image
void func_8006CA34(uint8_t*, recomp_context*); // sprite, image
void func_8006CA58(uint8_t*, recomp_context*); // sprite, blended
void func_8006DA18(uint8_t*, recomp_context*); // sprite, x, y, width, rows, height: draw
}

// USA func_8003BC50(): the boot scene, run once on the game thread before the
// dispatcher. Loads the warning, Controller Pak and logo art, checks the pad,
// the Expansion Pak and the save Pak, then shows the publisher's logo.
namespace {
using wdc::guest::address;

constexpr uint32_t pads = wdc::timebase::current_snapshot; // +0x28 s32: disconnected
constexpr uint32_t pad_bytes = wdc::timebase::record_bytes;
constexpr uint32_t button_start = 0x4000;
constexpr gpr region = address(0x80000300); // osTvType
constexpr gpr unpack_buffer = address(0x8007ED50);
constexpr gpr main_pak = address(0x80092414);     // s32 port
constexpr uint32_t pak_ready = 0x80092410;        // u8 per port
constexpr uint32_t pak_state = 0x800C77A8;        // s32 per port
enum PakState { Usable = 0, Damaged = 2 };

// Sprite objects of the boot scene, and its palettes in ROM.
constexpr gpr frame_art = address(0x800C7600), font = address(0x800C7620), warning = address(0x800C7640),
    logo = address(0x800C7660), button_a = address(0x800C7680), button_b = address(0x800C76A0),
    button_c = address(0x800C76C0), arrow = address(0x800C76E0);
constexpr gpr button_palette = address(0x800C7700), warning_palette = address(0x800C7704),
    logo_palette = address(0x800C7708); // image pointers
constexpr uint32_t palette_bytes = 0x200;

void load_art(uint8_t* rdram, const wdc::guest::Frame& frame) {
    // Allocation order is the heap layout: buffers first, then the ROM reads.
    const auto reserve = [&](gpr sprite, uint32_t rom) {
        const uint32_t bytes = uint32_t(frame.call(func_800020B0, rom));
        frame.call(func_8006CA34, sprite, frame.call(func_8003C9DC, bytes));
    };
    const auto reserve_palette = [&](gpr palette) {
        MEM_W(0, palette) = int32_t(frame.call(func_8003C9DC, palette_bytes));
    };
    const auto unpack = [&](gpr sprite, uint32_t rom) {
        frame.call(func_80002200, frame.call(func_8006CA28, sprite), rom, 0);
    };
    const auto read_palette = [&](gpr palette, uint32_t rom) {
        frame.call(func_80002060, int32_t(MEM_W(0, palette)), rom, rom + palette_bytes, 0);
    };
    constexpr uint32_t warning_rom = 0x99A770, logo_rom = 0xA1E8C0, button_a_rom = 0xA0E6C0, button_b_rom = 0xA0E340,
        button_c_rom = 0xA0E730, frame_rom = 0xA0E240, arrow_rom = 0x9B4E30;

    frame.call(func_8006CA34, font, frame.call(func_8003C9DC, 0x130));
    reserve(warning, warning_rom);
    reserve_palette(warning_palette);
    reserve(logo, logo_rom);
    reserve_palette(logo_palette);
    reserve(button_b, button_b_rom);
    reserve(button_a, button_a_rom);
    reserve(button_c, button_c_rom);
    reserve_palette(button_palette);
    reserve(frame_art, frame_rom);
    reserve(arrow, arrow_rom);

    frame.call(func_80002060, frame.call(func_8006CA28, font), 0x9B27F0, 0x9B2890, 0);
    unpack(warning, warning_rom);
    read_palette(warning_palette, 0x9A1ED0);
    unpack(logo, logo_rom);
    read_palette(logo_palette, 0xA23B40);
    unpack(button_b, button_b_rom);
    unpack(button_a, button_a_rom);
    unpack(button_c, button_c_rom);
    read_palette(button_palette, 0xA0E4C0);
    unpack(frame_art, frame_rom);
    unpack(arrow, arrow_rom);

    const auto shape = [&](gpr sprite, int width, int height, int format) {
        frame.call(func_8006C910, sprite, width, height, format);
    };
    const auto coloured = [&](gpr sprite, int width, int height, gpr palette) {
        shape(sprite, width, height, 4);
        frame.call(func_8006CA1C, sprite, int32_t(MEM_W(0, palette)));
    };
    shape(arrow, 16, 13, 2);
    frame.call(func_8006C9C4, arrow, 175, 10, 10);
    shape(frame_art, 192, 15, 1);
    coloured(button_b, 32, 30, button_palette);
    coloured(button_a, 32, 18, button_palette);
    coloured(button_c, 32, 21, button_palette);
    coloured(logo, 640, 480, logo_palette);
    frame.call(func_8006CA58, logo, 1);
    shape(font, 220, 1, 1);
    frame.call(func_8006C9C4, font, 152, 189, 217);
    coloured(warning, 320, 240, warning_palette);
}

// Asks about a missing or damaged save Pak until there is a usable one or the
// player goes on without. False when they do.
bool find_pak(uint8_t* rdram, const wdc::guest::Frame& frame) {
    bool found = false;
    for (bool retry = true, first = true; retry;) {
        retry = false;
        found = uint8_t(frame.call(func_8003B984)) != 0;
        frame.call(func_8003B8DC);
        if (found) {
            const int32_t state = MEM_W(0, address(pak_state + uint32_t(MEM_W(0, main_pak)) * 4));
            if (state == Usable && !first) {
                frame.call(func_800386C0);
                while (frame.call(func_800387F8) == 0) {}
                return false;
            }
            if (state == Damaged) {
                const int32_t choice = int32_t(frame.call(func_80039608));
                if (choice != 0 && choice != 1) return false;
                if (choice == 0) frame.call(func_80039318);
                retry = true;
            }
        } else {
            first = false;
            frame.call(func_800382FC);
            int32_t choice;
            do choice = int32_t(frame.call(func_80038454));
            while (choice == 0);
            if (choice != 1) return false;
            retry = true;
        }
    }
    if (found) frame.call(func_8003B8DC);
    return true;
}

// Start opens the Pak manager. A Pak without room for the save opens it too.
void check_save_pak(uint8_t* rdram, const wdc::guest::Frame& frame) {
    bool manage = frame.call(func_80003658, address(pads), button_start) != 0;
    for (;;) {
        if (manage) {
            frame.call(func_8003A5F0);
            while (frame.call(func_8003AB80) == 0) {}
        }
        if (!find_pak(rdram, frame) || frame.call(func_8003B264) != 0) return;
        int32_t choice;
        do choice = int32_t(frame.call(func_8003B6A0));
        while (choice == 0);
        if (choice != 2) return;
        frame.call(func_8003B984);
        manage = true;
    }
}
}

extern "C" void func_8003BC50(uint8_t* rdram, recomp_context* ctx) {
    const wdc::guest::Frame frame(rdram, ctx, 0x48);
    const auto black = [&](auto draw) { wdc::scene::clear_screen(rdram, frame, 0, 0, 0, draw); };
    // Black frames until the display mode has changed.
    const auto settle = [&] {
        do black([] {});
        while (MEM_W(0, wdc::scene::display_settled) == 0);
        frame.call(func_800252D0);
    };
    const auto warn = [&](recomp_func_t* open, int kind) {
        frame.call(open);
        while (frame.call(func_8003897C, kind) != 0) {}
    };

    frame.call(func_8003C9A4);
    frame.call(func_80025378, 0x38000, 0x38000, 0x8000);
    frame.call(func_80002168, int32_t(MEM_W(0, unpack_buffer)), 0x20000);
    frame.call(func_80050810, 0, 0, 0, 0x28, 0);
    load_art(rdram, frame);
    frame.call(func_8000110C, 3);
    black([] {});
    settle();

    frame.call(func_8002C3B8, address(pads));
    frame.call(func_80001CA4);
    if (!wdc::warp::boot_pending()) {
        if (MEM_W(0x28, address(pads)) != 0) warn(func_80038164, 0);
        if (const int32_t type = MEM_W(0, region); type != 1 && type != 2) warn(func_8003824C, 3);
    }
    frame.call(func_8002C3B8, address(pads));
    frame.call(func_8003B984);
    frame.call(func_8003B8DC);
    for (uint32_t port = 1; port < 4; ++port)
        if (MEM_W(0x28, address(pads + port * pad_bytes)) != 0) MEM_B(0, address(pak_ready + port)) = 0;
    if (!wdc::warp::boot_pending()) check_save_pak(rdram, frame);
    frame.call(func_80001CC8);

    settle();
    frame.call(func_8000110C, 5);
    settle();
    if (!wdc::warp::boot_pending())
        for (int shown = 0; shown < 60; ++shown)
            black([&] { frame.call(func_8006DA18, logo, 0, 0, 480, 32, 20); });
    settle();
    frame.call(func_8000110C, 3);
    settle();
}
