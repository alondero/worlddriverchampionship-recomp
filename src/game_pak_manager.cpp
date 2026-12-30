#include "game_pak_screens.h"
#include "guest_globals.h"
#include "guest_texts.h"
#include <initializer_list>

extern "C" {
void input_hide_held_actions(uint8_t*, recomp_context*); // controller, actions: hide until released
void stick_as_dpad(uint8_t*, recomp_context*); // controller: the stick acts as the D-Pad
void memory_copy(uint8_t*, recomp_context*); // to, from, bytes: copy
void input_read_pads_now(uint8_t*, recomp_context*); // controllers: read now
void pak_manager_convert_character(uint8_t*, recomp_context*); // Pak character: ASCII
void pak_manager_select_next_pak(uint8_t*, recomp_context*); // to the left: goes to the next Pak that way; whether there is one
void pak_manager_read_selected_note_name(uint8_t*, recomp_context*); // out: the selected note's name
void pak_manager_set_delete_question(uint8_t*, recomp_context*); // sets the texts of the question whether to delete
void pak_manager_ask_and_delete_note(uint8_t*, recomp_context*); // one frame of that question: 1 when it is answered
void pak_manager_repair_pak(uint8_t*, recomp_context*); // repairs the Pak and shows the result
void pak_manager_set_repair_offer(uint8_t*, recomp_context*); // sets the texts that offer a repair
void pak_manager_draw_controllers(uint8_t*, recomp_context*); // draws the controllers and what is in them
void pak_manager_draw_notes(uint8_t*, recomp_context*); // draws the list of notes
void pak_manager_read_notes_in_view(uint8_t*, recomp_context*); // reads the notes in view and sets the list's texts
void pak_manager_select_first_pak(uint8_t*, recomp_context*); // selects the first Pak, unless a good one is selected
void pak_manager_scan_ports(uint8_t*, recomp_context*); // scans the ports for Paks: whether there is one
void text_draw(uint8_t*, recomp_context*); // text, x, y: draw
void text_draw_right_aligned(uint8_t*, recomp_context*); // text, right, y: draw so that it ends there
void image_set_color(uint8_t*, recomp_context*); // image, red, green, blue
void image_draw_upright_line(uint8_t*, recomp_context*); // image, x, y, width, height: fill, turned a quarter
void image_draw(uint8_t*, recomp_context*); // image, x, y, flip x, flip y: draw
void image_draw_part_of_width(uint8_t*, recomp_context*); // image, x, y, first column, width: draw those columns
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
void sdk_osPfsFileState(uint8_t*, recomp_context*); // Pak, note, out: osPfsFileState
void sdk_osPfsRepairId(uint8_t*, recomp_context*); // Pak: osPfsRepairId
void sdk_sprintf(uint8_t*, recomp_context*); // out, format, value...: sprintf
void sdk_osPfsDeleteFile(uint8_t*, recomp_context*); // Pak, company, game, name, extension: osPfsDeleteFile
void wdc_motor_init(uint8_t*, recomp_context*); // queue, Pak, port: whether a Rumble Pak is there, 0 if so
void wdc_pfs_free_blocks(uint8_t*, recomp_context*); // Pak, out free bytes: status
void wdc_pfs_init(uint8_t*, recomp_context*); // queue, Pak, port: status
void wdc_pfs_is_plug(uint8_t*, recomp_context*); // queue, out u8 port bits: which ports have an accessory
}

// The Controller Pak manager, which START opens while the game boots, and the
// scan of the ports that all of the boot scene's Pak screens use. The manager
// shows the four controllers with their accessories, and the notes of one Pak,
// which can be deleted. A damaged Pak can be repaired.
namespace {
using namespace wdc::pak_screens;

constexpr int note_count = 16, rows = 9;

// libultra's results.
enum Status : int32_t { Ok = 0, NoSuchNote = 5, IdDamaged = 10 };

// OSPfsState, one buffer for each use.
constexpr int note_bytes = 0x0, game_code = 0x4;
constexpr int company_code = 0x8;                      // u16
constexpr int extension = 0xA, name = 0xE;             // Pak characters, 4 and 16
constexpr int name_bytes = 20;                         // name, dot, first letter of the extension, zeros

constexpr int character_count = 66;

// The list's texts: a name, a size and a number for each row, then the rest.
constexpr int name_text = 0, pages_text = rows, number_text = 2 * rows;
enum ListText {
    Title = 27, InController, NoteHeading, NameHeading, PagesHeading, HowToDelete, HowToExit, FreePages, PagesNeeded,
    ListTextEnd
};

constexpr int first_x = 50, step_x = 60, controller_y = 20, accessory_y = 49; // of the controllers

// Writes a note's name as ASCII, filled up with zeros. `status` is what
// reading `state` returned.
void write_name(const Screen& screen, gpr out, gpr state, int32_t status) {
    uint8_t* rdram = screen.rdram;
    int length = 0;
    const auto add = [&](gpr character) { MEM_B(length++, out) = character; };
    const auto convert = [&](int offset) { return screen.frame.call(pak_manager_convert_character, int32_t(MEM_BU(offset, state))); };
    if (status == Ok) {
        while (MEM_BU(name + length, state) != 0) add(convert(name + length));
        if (MEM_BU(extension, state) != 0) {
            add('.');
            add(convert(extension));
        }
    }
    while (length < name_bytes) add(0);
}

void note_connected(uint8_t* rdram) {
    for (int i = 0; i < ports; ++i)
        MEM_B(i, globals::pak_ready) = MEM_W(i * controller_bytes + layout::PadRecord::no_controller, globals::current_snapshot) == 0;
}
}

// pak_manager_convert_character(Pak character): its ASCII character. Letters are lower
// case, 1 to 15 are spaces, and those past the table are asterisks.
extern "C" void pak_manager_convert_character(uint8_t* rdram, recomp_context* ctx) {
    const int character = uint8_t(ctx->r4);
    ctx->r2 = character < character_count ? int(MEM_BU(character, globals::pak_characters)) : '*';
}

// pak_manager_select_next_pak(u8 to the left): selects the nearest port on that side that
// holds a Pak, good or damaged. Returns 1, or 0 and changes nothing without one.
extern "C" void pak_manager_select_next_pak(uint8_t* rdram, recomp_context* ctx) {
    const int step = uint8_t(ctx->r4) != 0 ? -1 : 1;
    int32_t index = int32_t(globals::pak_port(rdram)) + step;
    while ((step < 0 ? index >= 0 : index < ports) && !is_pak(AT_W(accessory_at(index)))) index += step;
    const bool found = step < 0 ? index >= 0 : index < ports;
    if (found) globals::pak_port(rdram) = index;
    ctx->r2 = found;
}

// pak_manager_read_selected_note_name(out, 20 bytes): writes the selected note's name, or an empty
// one when the note cannot be read.
extern "C" void pak_manager_read_selected_note_name(uint8_t* rdram, recomp_context* ctx) {
    const gpr out = ctx->r4;
    wdc_require_guest_range(out, name_bytes);
    const Frame frame(rdram, ctx, 0x20);
    const Screen screen{rdram, frame};
    const int32_t status = frame.call(sdk_osPfsFileState, screen.active_pak(), int32_t(globals::pak_selected_note(rdram)), globals::pak_named_state);
    write_name(screen, out, globals::pak_named_state, status);
}

// pak_manager_set_delete_question(): sets the texts of the question whether to delete the
// selected note.
extern "C" void pak_manager_set_delete_question(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x60);
    const Screen screen{rdram, frame};
    const gpr note_name = frame.local(0x18), line = frame.local(0x2C);
    frame.call(pak_manager_read_selected_note_name, note_name);
    screen.set(box_text, rom_text::delete_game_note); // "delete game note"
    frame.call(sdk_sprintf, line, rom_text::text_format, note_name);
    screen.set(box_text + 1, line);
    screen.set(box_text + 2, rom_text::press_z_to_confirm_or_b_to_cancel); // "press z to confirm or b to cancel."
    screen.color(box_text, box_text + 3, gold);
}

// pak_manager_ask_and_delete_note(): one frame of that question, below the list's title.
// Returns 1 once it is answered. Z deletes the note and then shows the result
// until A is pressed; B keeps it.
extern "C" void pak_manager_ask_and_delete_note(uint8_t* rdram, recomp_context* ctx) {
    constexpr int box_height = 35, box_lines = 3;
    const Frame frame(rdram, ctx, 0x70);
    const Screen screen{rdram, frame};
    const gpr line = frame.local(0x24), note_name = frame.local(0x58);
    frame.call(input_read_pads_now, globals::current_snapshot);
    if (screen.pressed(Z)) {
        frame.call(pak_manager_read_selected_note_name, note_name);
        frame.call(sdk_sprintf, line, rom_text::text_format_2, note_name);
        screen.set(box_text, line);
        screen.set(box_text + 1, rom_text::has_been_deleted); // "has been deleted."
        screen.set(box_text + 2, rom_text::press_a_to_continue); // "press a to continue."
        const gpr state = globals::pak_deleted_state;
        if (frame.call(sdk_osPfsFileState, screen.active_pak(), int32_t(globals::pak_selected_note(rdram)), state) != 0)
            frame.call(sdk_rmonPrintf_empty, rom_text::error_pakmenudeletenote); // "error - PakMenuDeleteNote!!!!!!!\n"
        if (frame.call(sdk_osPfsDeleteFile, screen.active_pak(), int32_t(MEM_HU(company_code, state)),
                int32_t(MEM_W(game_code, state)), ADD32(state, name), ADD32(state, extension)) != 0) {
            screen.set(box_text, rom_text::unable_to_delete_note); // "Unable to delete note !"
            screen.set(box_text + 1, rom_text::space);
        }
        do {
            frame.call(input_read_pads_now, globals::current_snapshot);
            screen.show_box(box_height, box_lines);
        } while (!screen.pressed(A));
        ctx->r2 = 1;
        return;
    }
    if (screen.pressed(B)) {
        ctx->r2 = 1;
        return;
    }
    screen.begin_list();
    screen.set_up_picture();
    screen.backdrop();
    screen.centre(Title, 50);
    screen.centre(InController, 60);
    screen.box(box_height, box_lines);
    screen.submit();
    ctx->r2 = 0;
}

// pak_manager_repair_pak(): repairs the selected Pak and shows whether that worked
// until A is pressed.
extern "C" void pak_manager_repair_pak(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    const Screen screen{rdram, frame};
    screen.set(box_text, frame.call(sdk_osPfsRepairId, screen.active_pak()) == 0 ? rom_text::repair_successful : rom_text::repair_failed);
    screen.set(box_text + 1, rom_text::press_a_to_continue_2); // "press a to continue"
    screen.color(box_text, box_text + 2, gold);
    const auto confirmed = [&] {
        frame.call(input_read_pads_now, globals::current_snapshot);
        return screen.pressed(A);
    };
    while (!confirmed()) screen.show_box(25, 2);
}

// pak_manager_set_repair_offer(): sets the texts that offer to repair a damaged Pak. It
// also puts the three texts of the result, which pak_manager_repair_pak sets again, over
// rows of the list, and colours the first three rows gold instead of its own
// texts. The list is hidden meanwhile and sets its texts again.
extern "C" void pak_manager_set_repair_offer(uint8_t* rdram, recomp_context* ctx) {
    static constexpr uint32_t offer[] = {
        rom_text::damaged_controller_pak_detected.address, // "damaged controller pak detected"
        rom_text::press_z_to_attempt_a_repair.address, // "press z to attempt a repair"
        rom_text::this_may_result_in_a_loss_of_data.address, // "this may result in a loss of data"
    };
    struct Result { int index, slot; uint32_t string; };
    static constexpr Result results[] = {
        {10, 10, rom_text::repair_successful_2.address}, // "repair successful"
        {11, 20, rom_text::repair_failed_2.address}, // "repair failed"
        {12, 11, rom_text::press_a_to_continue_3.address}, // "press a to continue"
    };
    const Frame frame(rdram, ctx, 0x20);
    const Screen screen{rdram, frame};
    screen.set(box_text, offer);
    for (const Result& line : results) frame.call(text_set_game, text(line.index), line.slot, address(line.string));
    screen.color(0, 3, gold);
}

// pak_manager_draw_controllers(): draws the four controllers with the accessories in them,
// two bars across the missing ones, and a frame around the selected one.
extern "C" void pak_manager_draw_controllers(uint8_t* rdram, recomp_context* ctx) {
    constexpr Color line_color{152, 189, 217}; // the line image's usual one
    constexpr int width = 32, top = controller_y - 1;
    const Frame frame(rdram, ctx, 0x30);
    const Screen screen{rdram, frame};
    const auto line_color_is = [&](Color to) { frame.call(image_set_color, globals::line_image, to.red, to.green, to.blue); };
    line_color_is(gold);
    for (int i = 0; i < ports; ++i) {
        const int x = first_x + i * step_x;
        const auto draw = [&](gpr image, int y) { frame.call(image_draw, image, x, y, 0, 0); };
        draw(globals::controller_image, controller_y);
        if (MEM_BU(i, globals::pak_ready) == 0)
            for (int y : {controller_y, controller_y + 15}) frame.call(image_draw_part_of_width, globals::frame_image, x, y, 0, width);
        if (is_pak(screen.accessory(i))) draw(globals::pak_image, accessory_y);
        if (screen.accessory(i) == RumblePak) draw(globals::rumble_image, accessory_y);
    }
    // The frame is two dots thick and reaches below the accessory.
    const auto outline = [&](int height) {
        const auto x = [&] { return screen.active_port() * step_x + first_x; };
        for (int y : {top, top + 1, top + height - 2, top + height - 1})
            frame.call(image_draw_part_of_width, globals::line_image, x(), y, 0, width);
        for (int offset : {-1, 0, width - 1, width}) frame.call(image_draw_upright_line, globals::line_image, x() + offset, top, 1, height);
    };
    switch (screen.active_accessory()) {
    case GoodPak:
    case DamagedPak:
        outline(49);
        break;
    case NoAccessory:
        outline(32);
        break;
    case RumblePak:
        outline(52);
        break;
    }
    line_color_is(line_color);
}

// pak_manager_draw_notes(): draws the list of notes below the controllers. The
// selected row blinks.
extern "C" void pak_manager_draw_notes(uint8_t* rdram, recomp_context* ctx) {
    constexpr int headings_y = 102, first_row_y = 112;
    const Frame frame(rdram, ctx, 0x30);
    const Screen screen{rdram, frame};
    const auto left = [&](int index, int x, int y) { frame.call(text_draw, text(index), x, y); };
    const auto right = [&](int index, int x, int y) { frame.call(text_draw_right_aligned, text(index), x, y); };
    screen.centre(Title, 72);
    left(InController, 35, 82);
    left(FreePages, 187, 82);
    screen.centre(PagesNeeded, 92);
    left(NoteHeading, 43, headings_y);
    screen.centre(NameHeading, headings_y);
    right(PagesHeading, 277, headings_y);
    screen.centre(HowToDelete, 205);
    screen.centre(HowToExit, 215);
    screen.blink(globals::pak_row_dark, int32_t(globals::pak_selected_note(rdram)) - int32_t(globals::pak_first_note(rdram)));
    for (int row = 0; row < rows; ++row) {
        const int y = first_row_y + row * line_step;
        left(name_text + row, 75, y);
        right(pages_text + row, 272, y);
        right(number_text + row, 66, y);
    }
}

// pak_manager_read_notes_in_view(): reads the notes of the selected Pak that are in view and
// sets all texts of the list. A row whose note cannot be read, other than a
// free one, keeps its old text and cannot be deleted.
extern "C" void pak_manager_read_notes_in_view(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x68);
    const Screen screen{rdram, frame};
    const gpr line = frame.local(0x48), free_bytes = frame.local(0x44), note_name = frame.local(0x2C);
    const gpr pages = frame.local(0x24), number = frame.local(0x20), free_number = frame.local(0x1C); // char[4] each
    const auto format = [&](gpr out, gpr pattern, auto... args) { frame.call(sdk_sprintf, out, pattern, args...); };

    screen.set(Title, rom_text::game_notes_from_controller_pak); // "game notes from controller pak"
    format(line, rom_text::inserted_in_controller_number, screen.active_port() + 1); // "inserted in controller %d"
    screen.set(InController, line);
    static constexpr uint32_t fixed[] = {
        rom_text::note.address, // "note"
        rom_text::note_name.address, // "note name"
        rom_text::pages.address, // "pages"
        rom_text::press_a_to_delete_selected_note.address, // "press a to delete selected note"
        rom_text::or_press_start_to_exit.address, // "or press start to exit"
    };
    screen.set(NoteHeading, fixed);
    AT_W(free_bytes) = 0;
    if (frame.call(wdc_pfs_free_blocks, screen.active_pak(), free_bytes) == Ok)
        format(line, rom_text::free_pages_number, int32_t(AT_W(free_bytes)) >> 8); // "- free pages %d"
    else format(line, rom_text::error_while_checking_free_pages); // "error while checking free pages"
    screen.set(FreePages, line);
    screen.set(PagesNeeded, rom_text::text_123_pages_needed_to_save); // "123 pages needed to save"

    for (int row = 0; row < rows; ++row) {
        const auto note = [&] { return int32_t(globals::pak_first_note(rdram)) + row; };
        const auto absent = [&](int value) {
            wdc_require_guest_index(note(), note_count);
            MEM_B(note(), globals::pak_note_absent) = value;
        };
        absent(1);
        const int32_t status = frame.call(sdk_osPfsFileState, screen.active_pak(), note(), globals::pak_listed_state);
        if (status == Ok) {
            write_name(screen, note_name, globals::pak_listed_state, status);
            format(pages, rom_text::number_format_5, int32_t(uint32_t(MEM_W(note_bytes, globals::pak_listed_state)) >> 8)); // "%d"
            screen.set(pages_text + row, pages);
            format(number, rom_text::number_format_6, note() + 1); // "%d"
            screen.set(name_text + row, note_name);
            screen.set(number_text + row, number);
            absent(0);
        } else if (status == NoSuchNote) {
            screen.set(name_text + row, rom_text::empty);  // "empty"
            screen.set(pages_text + row, rom_text::text_0); // "0"
            format(free_number, rom_text::number_format_7, note() + 1); // "%d"
            screen.set(number_text + row, free_number);
        }
    }
    screen.color(0, Title, grey);
    screen.color(Title, ListTextEnd, gold);
}

// pak_manager_run(): one frame of the manager. Returns 1 when START closes it.
// An accessory put in or taken out has all ports scanned again; a new Pak is
// selected. The D-Pad chooses a Pak and a note, A deletes the note and Z repairs
// a damaged Pak. Without a Pak it speaks of controller 1, whatever the port.
extern "C" void pak_manager_run(uint8_t* rdram, recomp_context* ctx) {
    constexpr int third_controller = 2 * controller_bytes;
    const Frame frame(rdram, ctx, 0x48);
    const Screen screen{rdram, frame};
    const gpr plugged = frame.local(0x46); // u8, one bit for each port
    const auto list = [&] { frame.call(pak_manager_read_notes_in_view); };
    const auto selected = [&] { return int32_t(globals::pak_selected_note(rdram)); };
    const auto first = [&] { return int32_t(globals::pak_first_note(rdram)); };
    const auto unmark_row = [&] { screen.color(selected() - first(), grey); };

    constexpr int32_t none = -1;
    bool changed = false;
    int32_t added = none;
    frame.call(wdc_pfs_is_plug, globals::controller_queue, plugged);
    for (int i = 0; i < ports; ++i) {
        const bool present = AT_BU(plugged) & (1 << i);
        if (present != (screen.accessory(i) == NoAccessory)) continue;
        changed = true;
        if (present) added = i;
    }
    if (changed) {
        frame.call(pak_manager_scan_ports);
        if (added != none && screen.accessory(added) != RumblePak) globals::pak_port(rdram) = added;
        else frame.call(pak_manager_select_first_pak);
        list();
    }

    frame.call(input_read_pads_now, globals::current_snapshot);
    frame.call(stick_as_dpad, globals::current_snapshot);
    const bool up = screen.pressed(Up), down = screen.pressed(Down), a = screen.pressed(A), z = screen.pressed(Z);
    if (screen.pressed(Left) && frame.call(pak_manager_select_next_pak, 1) != 0) list();
    if (screen.pressed(Right) && frame.call(pak_manager_select_next_pak, 0) != 0) list();
    note_connected(rdram);
    globals::menu_button_seen(rdram) = 0;
    if (MEM_W(third_controller + layout::PadRecord::actions, globals::current_snapshot) & CDown) {
        frame.call(input_hide_held_actions, ADD32(globals::current_snapshot, third_controller), int32_t(CDown));
        globals::menu_button_seen(rdram) = 1;
    }

    if (screen.active_accessory() == GoodPak) {
        if (down && selected() < note_count - 1) {
            unmark_row();
            globals::pak_selected_note(rdram) = selected() + 1;
            if (first() + rows - 1 < selected()) {
                globals::pak_first_note(rdram) = first() + 1;
                list();
            }
        }
        if (up && selected() > 0) {
            unmark_row();
            globals::pak_selected_note(rdram) = selected() - 1;
            if (selected() < first()) {
                globals::pak_first_note(rdram) = first() - 1;
                list();
            }
        }
    }
    if (screen.pressed(Start)) {
        ctx->r2 = 1;
        return;
    }
    if (screen.active_accessory() == DamagedPak) {
        frame.call(pak_manager_set_repair_offer);
        if (z) {
            frame.call(pak_manager_repair_pak);
            frame.call(pak_manager_scan_ports);
            list();
        }
    }
    if (a && MEM_BU(selected(), globals::pak_note_absent) == 0) {
        frame.call(pak_manager_set_delete_question);
        while (frame.call(pak_manager_ask_and_delete_note) == 0) {}
        list();
    }
    if (const int32_t kind = screen.active_accessory(); kind == NoAccessory || kind == RumblePak) {
        frame.call(text_set_game, text(box_text), 0, rom_text::no_controller_pak_in_controller_1); // "no controller pak in controller 1"
        screen.color(box_text, gold);
    }

    screen.begin_list();
    screen.set_up_picture();
    screen.backdrop();
    frame.call(pak_manager_draw_controllers);
    if (screen.active_accessory() == GoodPak) {
        constexpr int arrows_x = 35;
        if (first() > 0) frame.call(image_draw, globals::arrow_image, arrows_x, 115, 0, 1);
        if (first() < note_count - rows) frame.call(image_draw, globals::arrow_image, arrows_x, 187, 0, 0);
    }
    switch (screen.active_accessory()) {
    case DamagedPak:
        screen.box(36, 3);
        break;
    case RumblePak:
    case NoAccessory:
        screen.box(15, 1);
        break;
    case GoodPak:
        frame.call(pak_manager_draw_notes);
        break;
    }
    screen.submit();
    ctx->r2 = 0;
}

// pak_manager_select_first_pak(): selects the first port with a Pak, good or damaged, or
// port 0 without any. A selected good Pak stays selected.
extern "C" void pak_manager_select_first_pak(uint8_t* rdram, recomp_context*) {
    if (AT_W(accessory_at(globals::pak_port(rdram))) == GoodPak) return;
    globals::pak_port(rdram) = 0;
    for (int i = 0; i < ports; ++i) {
        if (!is_pak(AT_W(accessory_at(i)))) continue;
        globals::pak_port(rdram) = i;
        return;
    }
}

// pak_manager_scan_ports(): finds out what each port holds, and reads the controllers.
// Something without a valid Pak id is a Rumble Pak if one answers and otherwise a
// damaged Pak. On any other error the port counts as empty. Returns whether there
// is a Pak, good or damaged.
extern "C" void pak_manager_scan_ports(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const gpr plugged = frame.local(0x23); // u8, one bit for each port
    bool found = false;
    frame.call(wdc_pfs_is_plug, globals::controller_queue, plugged);
    for (int i = 0; i < ports; ++i) {
        const auto holds = [&](Accessory kind) { AT_W(accessory_at(i)) = int32_t(kind); };
        const gpr pak = ADD32(globals::pak_handles, i * handle_bytes);
        MEM_B(i, globals::pak_good) = 0;
        holds(NoAccessory);
        if (!(AT_BU(plugged) & (1 << i))) continue;
        const int32_t status = frame.call(wdc_pfs_init, globals::controller_queue, pak, i);
        if (status == Ok) {
            frame.call(sdk_rmonPrintf_empty, rom_text::pak_inserted_in_controller_number, i);
            frame.call(memory_copy, ADD32(globals::pak_ids, i * id_bytes), ADD32(pak, handle_id), id_bytes);
            MEM_B(i, globals::pak_good) = 1;
            found = true;
            holds(GoodPak);
        } else if (status == IdDamaged) {
            if (frame.call(wdc_motor_init, globals::controller_queue, ADD32(globals::rumble_handles, i * handle_bytes), i) == 0) {
                holds(RumblePak);
                frame.call(sdk_rmonPrintf_empty, rom_text::rumble_pak_inserted_in_number, i);
            } else {
                frame.call(sdk_rmonPrintf_empty, rom_text::damaged_pak_inserted_in_number, i);
                holds(DamagedPak);
                found = true;
            }
        }
    }
    frame.call(input_read_pads_now, globals::current_snapshot);
    note_connected(rdram);
    ctx->r2 = found;
}
