#include "blank_screen.h"
#include "game_warp.h"
#include "race_timebase.h"

extern "C" {
void display_select_mode(uint8_t*, recomp_context*); // display mode: set
void rumble_forbid_changes(uint8_t*, recomp_context*); // enters the section 8007D858 counts
void rumble_permit_changes(uint8_t*, recomp_context*); // leaves it
void cartridge_read(uint8_t*, recomp_context*); // out, ROM start, ROM end, async: read
void cartridge_unpacked_size(uint8_t*, recomp_context*); // ROM start: unpacked bytes
void unpack_offer_memory(uint8_t*, recomp_context*); // buffer, bytes: unpacker work area
void cartridge_unpack_file(uint8_t*, recomp_context*); // out, ROM start, async: read and unpack
void input_take_press(uint8_t*, recomp_context*); // pad, buttons: whether any is held
void rsp_leave_idle(uint8_t*, recomp_context*); // waits for the graphics tasks
void frame_arena_allocate(uint8_t*, recomp_context*); // command, packet and work arena bytes
void input_read_pads_now(uint8_t*, recomp_context*); // pads: read now
void boot_set_missing_controller_warning(uint8_t*, recomp_context*); // no-controller warning: open
void boot_set_wrong_console_warning(uint8_t*, recomp_context*); // memory warning: open
void boot_set_no_pak_question(uint8_t*, recomp_context*); // no-Pak dialog: open
void boot_ask_no_pak(uint8_t*, recomp_context*); // no-Pak dialog: 0 open, 1 retry, 2 go on
void boot_set_new_pak_notice(uint8_t*, recomp_context*); // new-Pak notice: open
void boot_show_new_pak_notice(uint8_t*, recomp_context*); // new-Pak notice: done
void boot_show_warning(uint8_t*, recomp_context*); // warning: one frame, 0 when done
void pak_manager_repair_pak(uint8_t*, recomp_context*); // repairs the Pak
void boot_ask_damaged_pak(uint8_t*, recomp_context*); // damaged-Pak dialog: choice
void pak_manager_read_notes_in_view(uint8_t*, recomp_context*); // Pak manager: open
void pak_manager_run(uint8_t*, recomp_context*); // Pak manager: done
void boot_check_pak_room(uint8_t*, recomp_context*); // whether the save fits the Pak
void boot_ask_no_pak_room(uint8_t*, recomp_context*); // no-room dialog: 0 open, 2 manage the Pak
void pak_manager_select_first_pak(uint8_t*, recomp_context*); // reads each Pak's state
void pak_manager_scan_ports(uint8_t*, recomp_context*); // scans for Paks: whether one is there
void heap_free_all(uint8_t*, recomp_context*); // empties the heap
void heap_allocate(uint8_t*, recomp_context*); // bytes: allocate
void font_load_letters(uint8_t*, recomp_context*); // text renderer setup
void image_set_size_and_format(uint8_t*, recomp_context*); // sprite, width, height, format
void image_set_color(uint8_t*, recomp_context*); // sprite, red, green, blue
void image_set_palette(uint8_t*, recomp_context*); // sprite, palette
void image_get_texels(uint8_t*, recomp_context*); // sprite: its image
void image_set_texels(uint8_t*, recomp_context*); // sprite, image
void image_set_hires_row_height(uint8_t*, recomp_context*); // sprite, blended
void image_draw_in_tiles(uint8_t*, recomp_context*); // sprite, x, y, width, rows, height: draw
}

// boot_scene(): the boot scene, run once on the game thread before the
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
        const uint32_t bytes = uint32_t(frame.call(cartridge_unpacked_size, rom));
        frame.call(image_set_texels, sprite, frame.call(heap_allocate, bytes));
    };
    const auto reserve_palette = [&](gpr palette) {
        MEM_W(0, palette) = int32_t(frame.call(heap_allocate, palette_bytes));
    };
    const auto unpack = [&](gpr sprite, uint32_t rom) {
        frame.call(cartridge_unpack_file, frame.call(image_get_texels, sprite), rom, 0);
    };
    const auto read_palette = [&](gpr palette, uint32_t rom) {
        frame.call(cartridge_read, int32_t(MEM_W(0, palette)), rom, rom + palette_bytes, 0);
    };
    constexpr uint32_t warning_rom = 0x99A770, logo_rom = 0xA1E8C0, button_a_rom = 0xA0E6C0, button_b_rom = 0xA0E340,
        button_c_rom = 0xA0E730, frame_rom = 0xA0E240, arrow_rom = 0x9B4E30;

    frame.call(image_set_texels, font, frame.call(heap_allocate, 0x130));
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

    frame.call(cartridge_read, frame.call(image_get_texels, font), 0x9B27F0, 0x9B2890, 0);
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
        frame.call(image_set_size_and_format, sprite, width, height, format);
    };
    const auto coloured = [&](gpr sprite, int width, int height, gpr palette) {
        shape(sprite, width, height, 4);
        frame.call(image_set_palette, sprite, int32_t(MEM_W(0, palette)));
    };
    shape(arrow, 16, 13, 2);
    frame.call(image_set_color, arrow, 175, 10, 10);
    shape(frame_art, 192, 15, 1);
    coloured(button_b, 32, 30, button_palette);
    coloured(button_a, 32, 18, button_palette);
    coloured(button_c, 32, 21, button_palette);
    coloured(logo, 640, 480, logo_palette);
    frame.call(image_set_hires_row_height, logo, 1);
    shape(font, 220, 1, 1);
    frame.call(image_set_color, font, 152, 189, 217);
    coloured(warning, 320, 240, warning_palette);
}

// Asks about a missing or damaged save Pak until there is a usable one or the
// player goes on without. False when they do.
bool find_pak(uint8_t* rdram, const wdc::guest::Frame& frame) {
    bool found = false;
    for (bool retry = true, first = true; retry;) {
        retry = false;
        found = uint8_t(frame.call(pak_manager_scan_ports)) != 0;
        frame.call(pak_manager_select_first_pak);
        if (found) {
            const int32_t state = MEM_W(0, address(pak_state + uint32_t(MEM_W(0, main_pak)) * 4));
            if (state == Usable && !first) {
                frame.call(boot_set_new_pak_notice);
                while (frame.call(boot_show_new_pak_notice) == 0) {}
                return false;
            }
            if (state == Damaged) {
                const int32_t choice = int32_t(frame.call(boot_ask_damaged_pak));
                if (choice != 0 && choice != 1) return false;
                if (choice == 0) frame.call(pak_manager_repair_pak);
                retry = true;
            }
        } else {
            first = false;
            frame.call(boot_set_no_pak_question);
            int32_t choice;
            do choice = int32_t(frame.call(boot_ask_no_pak));
            while (choice == 0);
            if (choice != 1) return false;
            retry = true;
        }
    }
    if (found) frame.call(pak_manager_select_first_pak);
    return true;
}

// Start opens the Pak manager. A Pak without room for the save opens it too.
void check_save_pak(uint8_t* rdram, const wdc::guest::Frame& frame) {
    bool manage = frame.call(input_take_press, address(pads), button_start) != 0;
    for (;;) {
        if (manage) {
            frame.call(pak_manager_read_notes_in_view);
            while (frame.call(pak_manager_run) == 0) {}
        }
        if (!find_pak(rdram, frame) || frame.call(boot_check_pak_room) != 0) return;
        int32_t choice;
        do choice = int32_t(frame.call(boot_ask_no_pak_room));
        while (choice == 0);
        if (choice != 2) return;
        frame.call(pak_manager_scan_ports);
        manage = true;
    }
}
}

extern "C" void boot_scene(uint8_t* rdram, recomp_context* ctx) {
    const wdc::guest::Frame frame(rdram, ctx, 0x48);
    const auto black = [&](auto draw) { wdc::scene::clear_screen(rdram, frame, 0, 0, 0, draw); };
    // Black frames until the display mode has changed.
    const auto settle = [&] {
        do black([] {});
        while (MEM_W(0, wdc::scene::display_settled) == 0);
        frame.call(rsp_leave_idle);
    };
    const auto warn = [&](recomp_func_t* open, int kind) {
        frame.call(open);
        while (frame.call(boot_show_warning, kind) != 0) {}
    };

    frame.call(heap_free_all);
    frame.call(frame_arena_allocate, 0x38000, 0x38000, 0x8000);
    frame.call(unpack_offer_memory, int32_t(MEM_W(0, unpack_buffer)), 0x20000);
    frame.call(font_load_letters, 0, 0, 0, 0x28, 0);
    load_art(rdram, frame);
    frame.call(display_select_mode, 3);
    black([] {});
    settle();

    frame.call(input_read_pads_now, address(pads));
    frame.call(rumble_forbid_changes);
    if (!wdc::warp::boot_pending()) {
        if (MEM_W(0x28, address(pads)) != 0) warn(boot_set_missing_controller_warning, 0);
        if (const int32_t type = MEM_W(0, region); type != 1 && type != 2) warn(boot_set_wrong_console_warning, 3);
    }
    frame.call(input_read_pads_now, address(pads));
    frame.call(pak_manager_scan_ports);
    frame.call(pak_manager_select_first_pak);
    for (uint32_t port = 1; port < 4; ++port)
        if (MEM_W(0x28, address(pads + port * pad_bytes)) != 0) MEM_B(0, address(pak_ready + port)) = 0;
    if (!wdc::warp::boot_pending()) check_save_pak(rdram, frame);
    frame.call(rumble_permit_changes);

    settle();
    frame.call(display_select_mode, 5);
    settle();
    if (!wdc::warp::boot_pending())
        for (int shown = 0; shown < 60; ++shown)
            black([&] { frame.call(image_draw_in_tiles, logo, 0, 0, 480, 32, 20); });
    settle();
    frame.call(display_select_mode, 3);
    settle();
}
