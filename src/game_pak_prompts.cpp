#include "game_pak_screens.h"
#include "guest_globals.h"
#include "guest_texts.h"
#include <initializer_list>

extern "C" {
void stick_as_dpad(uint8_t*, recomp_context*); // controller: the stick acts as the D-Pad
void input_read_pads_without_worker(uint8_t*, recomp_context*); // controllers: stamp the time and read now
void input_read_pads_now(uint8_t*, recomp_context*); // controllers: read now
void pak_manager_scan_ports(uint8_t*, recomp_context*); // scans the ports for Paks: whether there is one
void image_draw_upright_line(uint8_t*, recomp_context*); // image, x, y, width, height: fill, turned a quarter
void image_draw(uint8_t*, recomp_context*); // image, x, y, flip x, flip y: draw
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
void sdk_sprintf(uint8_t*, recomp_context*); // out, format, value...: sprintf
void wdc_pfs_find_file(uint8_t*, recomp_context*); // Pak, company, game, name, extension, out number: status
void wdc_pfs_free_blocks(uint8_t*, recomp_context*); // Pak, out free bytes: status
void wdc_pfs_is_plug(uint8_t*, recomp_context*); // queue, out u8 port bits: which ports have an accessory
void wdc_pfs_num_files(uint8_t*, recomp_context*); // Pak, out notes it can hold, out notes in use: status
}

// The boot scene's warnings and questions. Opening one sets its texts; the
// function that shows it draws one frame per call and returns 0 until the
// player has decided. Only the damaged-Pak question keeps control meanwhile.
namespace {
using namespace wdc::pak_screens;

constexpr uint32_t no_controller_lines[] = {
    rom_text::warning.address, // "warning !"
    rom_text::no_controller_in_controller.address, // "no controller in controller"
    rom_text::socket_1_please_power_off_and.address, // "socket #1. please power off and"
    rom_text::attach_a_controller.address, // "attach a controller."
};
constexpr uint32_t wrong_system_lines[] = {
    rom_text::this_game_is_not_designed.address, // "This game is not designed"
    rom_text::for_use_on_this_system.address, // "for use on this system."
};

// No Pak: the last two lines are the choices.
constexpr uint32_t no_pak_lines[] = {
    rom_text::warning_2.address, // "warning !"
    rom_text::no_controller_pak_found.address, // "no controller pak found."
    rom_text::it_will_not_be_possible.address, // "it will not be possible"
    rom_text::to_save_your_game.address, // "to save your game."
    rom_text::try_again.address, // "try again"
    rom_text::play_anyway.address, // "play anyway"
};
constexpr int no_pak_choices = box_text + 4;

constexpr uint32_t new_pak_rest[] = {
    rom_text::this_controller_pak_will.address, // "this controller pak will"
    rom_text::now_be_used.address, // "now be used."
    rom_text::confirm.address, // "confirm"
};
constexpr int confirm_text = box_text + 4;

// A damaged Pak. The numbers are text objects.
enum DamagedText {
    Attention = 25, OrCorrupt, DetectedIn, Blank, MayResult = 30, RepairChoice, RetryChoice, IgnoreChoice, MayNotSave,
    LossOfData, YourGame, DamagedTextEnd
};
constexpr int damaged_choices = 3;               // repair, retry, ignore
constexpr int ignore = 2;
struct Line { int index, y; };
constexpr Line damaged_lines[] = {
    {Attention, 57}, {OrCorrupt, 67}, {DetectedIn, 77}, {Blank, 87}, {RepairChoice, 97}, {MayResult, 107},
    {LossOfData, 117}, {Blank, 127}, {RetryChoice, 137}, {Blank, 147}, {IgnoreChoice, 157}, {MayNotSave, 167},
    {YourGame, 177},
};

// No room for the save: the last two lines are the choices.
constexpr uint32_t no_room_lines[] = {
    rom_text::warning_insufficient_free.address, // "warning !  insufficient free"
    rom_text::notes_or_pages_to_save_game.address, // "notes or pages to save game."
    rom_text::text_1_note_and_11_pages_needed.address, // "1 note and 11 pages needed"
    rom_text::to_save_game_data_1_note_and_112.address, // "to save game data. 1 note and 112"
    rom_text::pages_needed_to_save_replay_data.address, // "pages needed to save replay data."
    rom_text::space_3.address,
    rom_text::continue_without_saving.address, // "continue without saving"
    rom_text::controller_pak_menu.address, // "controller pak menu"
};
constexpr int no_room_choices = box_text + 6;

// The game's two notes: "NWOE" for company "5D", with no extension.
constexpr int32_t game_code = 0x4E574F45, company_code = 0x3544;
constexpr int game_pages = 11, replay_pages = 112;
constexpr int page_shift = 8;                    // bytes to pages
}

// boot_set_missing_controller_warning(): sets the texts of the warning that controller 1 is
// missing.
extern "C" void boot_set_missing_controller_warning(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const Screen screen{rdram, frame};
    screen.set(box_text, no_controller_lines);
    screen.color(box_text, box_text + 4, gold);
}

// boot_set_wrong_console_warning(): sets the texts of the warning that the console is
// neither an NTSC nor an MPAL one.
extern "C" void boot_set_wrong_console_warning(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const Screen screen{rdram, frame};
    screen.set(box_text, wrong_system_lines);
    screen.color(box_text, box_text + 2, gold);
}

// boot_set_no_pak_question(): sets the texts of the question what to do without a Pak.
extern "C" void boot_set_no_pak_question(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const Screen screen{rdram, frame};
    screen.set(box_text, no_pak_lines);
    screen.color(box_text, no_pak_choices, gold);
    screen.color(no_pak_choices, no_pak_choices + 2, grey);
}

// boot_ask_no_pak(): one frame of that question. Returns 0 while it is open,
// 1 to look for a Pak again and 2 to play without one. The choice stays for the
// next time.
extern "C" void boot_ask_no_pak(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x40);
    const Screen screen{rdram, frame};
    const auto selected = [&] { return no_pak_choices + int32_t(globals::no_pak_choice(rdram)); };
    frame.call(input_read_pads_now, globals::current_snapshot);
    frame.call(stick_as_dpad, globals::current_snapshot);
    const bool start = screen.pressed(Start), a = screen.pressed(A), up = screen.pressed(Up), down = screen.pressed(Down);
    if (start || a) {
        ctx->r2 = ADD32(globals::no_pak_choice(rdram), 1);
        return;
    }
    if (up || down) {
        screen.color(selected(), grey);
        globals::no_pak_choice(rdram) = globals::no_pak_choice(rdram) == 0;
    }
    screen.begin_list();
    screen.set_up_picture();
    screen.blink(globals::no_pak_dark, selected());
    screen.backdrop();
    screen.box(75, 4);
    screen.centre(no_pak_choices, 135);
    screen.centre(no_pak_choices + 1, 145);
    screen.submit();
    ctx->r2 = 0;
}

// boot_set_new_pak_notice(): sets the texts of the notice that a Pak was found on a
// second look, and in which controller.
extern "C" void boot_set_new_pak_notice(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x48);
    const Screen screen{rdram, frame};
    const gpr line = frame.local(0x20);
    screen.set(box_text, rom_text::a_controller_pak_has_been);
    frame.call(sdk_sprintf, line, rom_text::inserted_into_controller_number, screen.active_port() + 1);
    screen.set(box_text + 1, line);
    screen.set(box_text + 2, new_pak_rest);
    screen.color(box_text, confirm_text, gold);
    screen.color(confirm_text, grey);
}

// boot_show_new_pak_notice(): one frame of that notice. Returns 1 once it is confirmed.
extern "C" void boot_show_new_pak_notice(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    const Screen screen{rdram, frame};
    frame.call(input_read_pads_now, globals::current_snapshot);
    const bool start = screen.pressed(Start), a = screen.pressed(A);
    if (start || a) {
        ctx->r2 = 1;
        return;
    }
    screen.begin_list();
    screen.set_up_picture();
    screen.blink(globals::new_pak_dark, confirm_text);
    screen.backdrop();
    screen.box(55, 4);
    screen.centre(confirm_text, 135);
    screen.submit();
    ctx->r2 = 0;
}

// boot_show_warning(warning): one frame of a warning: 0 for the missing
// controller, 3 for the wrong console. Kind 1 shows the first three texts
// without a box; nothing uses it. Returns 1, so that these never end, and 0
// after a black frame for any other number.
extern "C" void boot_show_warning(uint8_t* rdram, recomp_context* ctx) {
    enum Warning : int32_t { MissingController = 0, PlainTexts = 1, WrongSystem = 3 };
    const int32_t warning = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    const Screen screen{rdram, frame};
    bool known = true;
    frame.call(input_read_pads_without_worker, globals::current_snapshot);
    screen.begin_list();
    screen.set_up_picture();
    switch (warning) {
    case MissingController:
        screen.backdrop();
        screen.box(45, 4);
        break;
    case WrongSystem:
        screen.backdrop();
        screen.box(25, 2);
        break;
    case PlainTexts:
        screen.clear();
        for (int i = 0; i < 3; ++i) screen.centre(i, 100 + i * line_step);
        break;
    default:
        screen.clear();
        known = false;
        break;
    }
    screen.submit();
    ctx->r2 = known;
}

// boot_draw_text_box(height, lines): draws a box 220 pixels wide, centred in the
// picture, with that many texts from number 30 on.
extern "C" void boot_draw_text_box(uint8_t* rdram, recomp_context* ctx) {
    constexpr int left = 50, right = 269, picture_height = 240;
    const int32_t height = ctx->r4, lines = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    const Screen screen{rdram, frame};
    const int32_t top = (picture_height - height) >> 1;
    for (int32_t y : {top, top + height}) frame.call(image_draw, globals::line_image, left, y, 0, 0);
    for (int x : {left, right}) frame.call(image_draw_upright_line, globals::line_image, x, top, 1, height);
    for (int32_t i = 0; i < lines; ++i) screen.centre(box_text + i, top + i * line_step + 3);
}

// boot_ask_damaged_pak(): asks what to do about a damaged Pak, and draws until A
// is pressed. Returns 0 to repair it, 1 to look at the Paks again and 2 to go on
// without; also 2 as soon as the accessory is pulled out. A press of A just when
// it opens repairs the Pak without showing the question.
extern "C" void boot_ask_damaged_pak(uint8_t* rdram, recomp_context* ctx) {
    static constexpr uint32_t strings[][2] = {
        {Blank, rom_text::space_2.address},
        {MayResult, rom_text::repair_may_result_in_a.address},    // "repair may result in a"
        {LossOfData, rom_text::loss_of_data.address},   // "loss of data."
        {RepairChoice, rom_text::attempt_to_repair.address}, // "attempt to repair"
        {RetryChoice, rom_text::retry_controller_pak.address},  // "retry controller pak"
        {IgnoreChoice, rom_text::ignore.address}, // "ignore"
        {MayNotSave, rom_text::you_may_not_be_able_to_save.address},   // "you may not be able to save"
        {YourGame, rom_text::your_game.address},     // "your game."
    };
    const Frame frame(rdram, ctx, 0x80);
    const Screen screen{rdram, frame};
    const gpr line = frame.local(0x4C), plugged = frame.local(0x3B); // u8, one bit for each port
    screen.set(Attention, rom_text::attention_a_damaged); // "attention !   a damaged"
    screen.set(OrCorrupt, rom_text::or_corrupt_controller_pak_has); // "or corrupt controller pak has"
    frame.call(sdk_sprintf, line, rom_text::been_detected_in_controller_number, screen.active_port() + 1);
    screen.set(DetectedIn, line);
    for (const auto& [index, string] : strings) screen.set(int(index), address(string));
    screen.color(Attention, DamagedTextEnd, gold);
    screen.color(RepairChoice, RepairChoice + damaged_choices, grey);

    frame.call(input_read_pads_now, globals::current_snapshot);
    bool chosen = screen.pressed(A), dark = true;
    int choice = 0;
    MEM_B(0, plugged) = 0;
    const auto move = [&](int step) {
        screen.color(RepairChoice + choice, grey);
        choice = (choice + step) % damaged_choices;
    };
    while (!chosen) {
        frame.call(input_read_pads_now, globals::current_snapshot);
        frame.call(stick_as_dpad, globals::current_snapshot);
        chosen = screen.pressed(A);
        const bool up = screen.pressed(Up), down = screen.pressed(Down);
        if (down) move(1);
        if (up) move(damaged_choices - 1);
        frame.call(wdc_pfs_is_plug, globals::controller_queue, plugged);
        if (!(MEM_BU(0, plugged) & (1 << (screen.active_port() & 31)))) {
            ctx->r2 = ignore;
            return;
        }
        screen.begin_list();
        screen.color(RepairChoice + choice, dark ? dark_grey : grey);
        dark = !dark;
        screen.set_up_picture();
        screen.backdrop();
        screen.box(135, 0);
        for (const Line& at : damaged_lines) screen.centre(at.index, at.y);
        screen.submit();
    }
    ctx->r2 = choice;
}

// boot_check_pak_room(): whether some good Pak has room for the saved game and a
// replay, counting the notes that are there already. If not, returns 0 and has
// set the texts of the question what to do.
extern "C" void boot_check_pak_room(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x50);
    const Screen screen{rdram, frame};
    const gpr free_bytes = frame.local(0x4C), used = frame.local(0x48), capacity = frame.local(0x44);
    const gpr file_number = frame.local(0x3C); // not used
    const auto fits = [&](int32_t index) {
        const gpr pak = ADD32(globals::pak_handles, index * handle_bytes);
        const auto has = [&](gpr name) {
            return frame.call(wdc_pfs_find_file, pak, company_code, game_code, name, globals::pak_no_extension, file_number) == 0;
        };
        frame.call(sdk_rmonPrintf_empty, rom_text::controller_number, index + 1);
        const bool counted = frame.call(wdc_pfs_free_blocks, pak, free_bytes) == 0;
        const int32_t pages = int32_t(MEM_W(0, free_bytes)) >> (counted ? page_shift : 0);
        int32_t notes = 0;
        if (frame.call(wdc_pfs_num_files, pak, capacity, used) == 0) notes = MEM_W(0, capacity) - MEM_W(0, used);
        frame.call(sdk_rmonPrintf_empty, rom_text::free_notes_number_free_pages_number, notes, pages);
        if (notes >= 2 && pages >= game_pages + replay_pages) return true;
        const bool game = has(globals::pak_game_name), replay = has(globals::pak_replay_name);
        frame.call(sdk_rmonPrintf_empty, rom_text::save_number_replay_number, game, replay);
        return (game && replay) || (game && notes > 0 && pages >= replay_pages) ||
            (replay && notes > 0 && pages >= game_pages);
    };
    for (gpr out : {free_bytes, used, capacity, file_number}) MEM_W(0, out) = 0;
    frame.call(pak_manager_scan_ports);
    for (int32_t index = 0; index < ports; ++index) {
        MEM_W(0, free_bytes) = 0;
        if (screen.accessory(index) == GoodPak && fits(index)) {
            ctx->r2 = 1;
            return;
        }
    }
    screen.set(box_text, no_room_lines);
    screen.color(box_text, no_room_choices - 1, gold);
    screen.color(no_room_choices, no_room_choices + 2, grey);
    ctx->r2 = 0;
}

// boot_ask_no_pak_room(): one frame of that question. Returns 0 while it is open,
// 1 to go on without saving and 2 for the note manager.
extern "C" void boot_ask_no_pak_room(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x40);
    const Screen screen{rdram, frame};
    const auto selected = [&] { return no_room_choices + int32_t(globals::no_pak_room_choice(rdram)); };
    frame.call(input_read_pads_now, globals::current_snapshot);
    frame.call(stick_as_dpad, globals::current_snapshot);
    const bool up = screen.pressed(Up), down = screen.pressed(Down), a = screen.pressed(A), start = screen.pressed(Start);
    if (up || down) {
        screen.color(selected(), grey);
        globals::no_pak_room_choice(rdram) = globals::no_pak_room_choice(rdram) == 0;
    }
    if (a || start) {
        ctx->r2 = ADD32(globals::no_pak_room_choice(rdram), 1);
        return;
    }
    screen.blink(globals::no_pak_room_dark, selected());
    screen.show_box(85, 8);
    ctx->r2 = 0;
}
