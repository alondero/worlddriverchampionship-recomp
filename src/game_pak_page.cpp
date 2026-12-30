#include "game_career_object.h"
#include "game_menu.h"
#include "game_pak_notes.h"
#include "guest_globals.h"
#include "guest_texts.h"

extern "C" {
void memory_copy(uint8_t*, recomp_context*); // to, from, bytes: copy
void text_set_baby(uint8_t*, recomp_context*); // text, slot, string: set, small letters
void text_set_small(uint8_t*, recomp_context*); // text, slot, string, style: set
void text_set_shadow(uint8_t*, recomp_context*); // text, on: drop shadow
void text_draw(uint8_t*, recomp_context*); // text, x, y: draw
void text_draw_centered(uint8_t*, recomp_context*); // text, y, centre x (0: the picture's): draw
void text_copy_name_12(uint8_t*, recomp_context*); // to, from: copies up to 12 characters and ends them
void career_car_name(uint8_t*, recomp_context*); // car: name
void pak_page_set_saved_driver_headings(uint8_t*, recomp_context*); // notes: sets the headings of the saved drivers
void pak_page_set_message(uint8_t*, recomp_context*); // notes, message: sets it
void career_car_by_model(uint8_t*, recomp_context*); // career, model id: car
void career_course_name(uint8_t*, recomp_context*); // career, venue: its name
void image_draw_upright_line(uint8_t*, recomp_context*); // sprite, x, y, width, height: fill
void image_draw(uint8_t*, recomp_context*); // sprite, x, y, flip x, flip y: draw
void image_draw_part_of_width(uint8_t*, recomp_context*); // sprite, x, y, source x, width: draws one strip
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
void sdk_sprintf(uint8_t*, recomp_context*); // out, format, value...: sprintf
}

// What the Controller Pak page shows: the four controllers with their paks,
// and below them a message, the three saved drivers, or the stored replay.
// src/game_pak_requests.cpp reads the notes. Logical picture coordinates.
namespace {
using namespace wdc::pak_notes;
using wdc::career::Driver, wdc::career::RaceSetup;
using wdc::guest::Frame;
using wdc::guest::copy_words;
using wdc::menu::Color;
using wdc::menu::color;
using wdc::menu::light;

constexpr Color gold{0xFF, 0x9C, 0x19};
constexpr int row_texts = 12; // every text above the headings

enum Mode : int32_t { Versus = 4, TimeAttackGhost = 5 };

void set(const Frame& frame, gpr notes, int index, gpr string) {
    frame.call(text_set_small, text(notes, index), index, string, 0);
}
void shadow(const Frame& frame, gpr object) { frame.call(text_set_shadow, object, 1); }

// One line for the whole note when no driver is chosen.
void show_records_line(const Frame& frame, gpr notes, gpr blank, gpr line) {
    for (int i = 0; i < Notes::text_count; ++i) set(frame, notes, i, blank);
    set(frame, notes, 1, line);
}
}

// pak_page_draw_contents(notes): draws the page. The controllers are left out once
// the transfer is done.
extern "C" void pak_page_draw_contents(uint8_t* rdram, recomp_context* ctx) {
    constexpr int first_x = 50, step_x = 60, top = 70, accessory_y = 99;
    const gpr notes = ctx->r4;
    wdc_require_guest_range(notes, Notes::bytes, 4);
    const Frame frame(rdram, ctx, 0x40);
    const auto on = [&](int field) { return MEM_BU(field, notes) != 0; };
    const auto sprite = [&](int offset) { return ADD32(notes, offset); };
    const auto accessory = [&](int32_t port) { return int32_t(AT_W(entry(notes, Notes::accessory, port))); };
    const auto holds_pak = [&](int32_t port) { return accessory(port) == GoodPak || accessory(port) == DamagedPak; };
    const auto connected = [&](int32_t port) { return MEM_BU(Notes::connected, ADD32(notes, port)) != 0; };
    const auto draw = [&](int offset, int x, int y) { frame.call(image_draw, sprite(offset), x, y, 0, 0); };
    const auto left = [&](int index, int x, int y) { frame.call(text_draw, text(notes, index), x, y); };
    const auto centre = [&](int index, int y, int x) { frame.call(text_draw_centered, text(notes, index), y, x); };

    if (!on(Notes::save_done) && !on(Notes::load_done)) {
        for (int port = 0; port < ports; ++port) {
            const int x = first_x + port * step_x;
            draw(Notes::controller_sprite, x, top);
            if (!connected(port)) {
                for (int y : {top, top + 10, top + 20})
                    frame.call(image_draw_part_of_width, sprite(Notes::absent_sprite), x, y, 0, 32);
                continue;
            }
            if (holds_pak(port)) draw(Notes::pak_sprite, x, accessory_y);
            if (accessory(port) == RumblePak) draw(Notes::rumble_sprite, x, accessory_y);
        }
        const auto port = [&] { return int32_t(MEM_W(Notes::port, notes)); };
        if (holds_pak(port()) && connected(port())) {
            // A frame two dots thick around the selected controller.
            const gpr bar = sprite(Notes::selection_sprite);
            const auto x = [&] { return port() * step_x + first_x - 1; };
            for (int y : {top - 1, top, top + 46, top + 47}) frame.call(image_draw_part_of_width, bar, x(), y, 0, 34);
            for (int offset : {0, 1, 32, 33}) frame.call(image_draw_upright_line, bar, x() + offset, top - 1, 1, 49);
        }
    }
    if (on(Notes::message)) {
        for (int line = 0; line < 4; ++line) color(frame, text(notes, Notes::message_text + line), gold);
        const int y = on(Notes::save_done) || on(Notes::load_done) ? 105 : 135;
        for (int line = 0; line < 4; ++line) centre(Notes::message_text + line, y + line * 10, 0);
        return;
    }
    if (!on(Notes::listed)) return;
    switch (MEM_W(Notes::operation, notes)) {
    case LoadGame:
    case SaveGame:
        left(Notes::heading_text, 20, 126);
        left(Notes::heading_text + 1, 173, 126);
        for (int row = 0; row < save_slots; ++row) {
            for (int column : {Notes::slot_text, Notes::time_text, Notes::rank_text, Notes::events_text})
                color(frame, ADD32(notes, (int32_t(MEM_W(Notes::slot, notes)) + column) * Notes::text_bytes), gold);
            const int y = 135 + row * 12;
            left(Notes::slot_text + row, 25, y);
            centre(Notes::time_text + row, y, 193);
            centre(Notes::rank_text + row, y, 243);
            centre(Notes::events_text + row, y, 284);
        }
        break;
    case LoadReplay:
    case SaveReplay:
        left(0, 25, 140);
        left(1, 45, 150);
        left(2, 45, 160);
        break;
    }
}

// pak_page_set_saved_driver_headings(notes): sets the two headings above the saved drivers.
extern "C" void pak_page_set_saved_driver_headings(uint8_t* rdram, recomp_context* ctx) {
    const gpr headings = text(ctx->r4, Notes::heading_text);
    const Frame frame(rdram, ctx, 0x28);
    frame.call(text_set_baby, headings, 0, rom_text::slot_driver_name);
    frame.call(text_set_baby, text(headings, 1), 1, rom_text::race_time_rank_events);
    for (int i = 0; i < 2; ++i) {
        color(frame, text(headings, i), light);
        shadow(frame, text(headings, i));
    }
}

// pak_page_list_contents(notes): sets the page's texts from what the steps found on
// the selected pak: the note's drivers or race, or a message. To load, a note
// whose three slots are empty counts as no note. A driver stored without a
// rank is listed as 30th. Sets `listed`, except when there is no pak at all.
extern "C" void pak_page_list_contents(uint8_t* rdram, recomp_context* ctx) {
    constexpr int longest_name = 13;
    const gpr notes = ctx->r4;
    wdc_require_guest_range(notes, Notes::bytes, 4);
    const Frame frame(rdram, ctx, 0xC8);
    const gpr name = frame.local(0x98), line = frame.local(0xAC);
    const auto get = [&](int field) { return int32_t(MEM_W(field, notes)); };
    const auto on = [&](int field) { return MEM_BU(field, notes) != 0; };
    const auto selected = [&](int field) { return int32_t(AT_W(entry(notes, field, get(Notes::port)))); };
    const auto put = [&](int index, gpr string) { set(frame, notes, index, string); };
    const auto print = [&](gpr format, auto... args) { frame.call(sdk_rmonPrintf_empty, format, args...); };
    const auto format = [&](gpr pattern, auto... args) { frame.call(sdk_sprintf, line, pattern, args...); };
    const auto message = [&](int32_t number) { frame.call(pak_page_set_message, notes, number); };

    // Lists one slot of the note. An empty name is an empty slot.
    const auto list_driver = [&](int slot) {
        const int name_text = Notes::slot_text + slot, time_text = Notes::time_text + slot;
        const int rank_text = Notes::rank_text + slot, events_text = Notes::events_text + slot;
        const gpr saved = ADD32(globals::pak_request_buffer(rdram), slot * GameNote::driver_stride);
        const gpr empty = entry(notes, Notes::slot_empty, slot);
        frame.call(memory_copy, globals::driver_record, saved, SavedDriver::bytes);
        frame.call(text_copy_name_12, name, globals::driver_record);
        int length = 0;
        while (length < longest_name && MEM_BU(length, name) != 0) ++length;
        print(rom_text::offset_is_number_2, slot * GameNote::driver_stride); // "offset is %d"
        if (length == 0) {
            AT_W(empty) = 1;
            print(rom_text::number_slot_was_empty, slot); // "%d slot was empty"
            frame.call(text_copy_name_12, name, rom_text::empty_2);
            format(rom_text::number_text_2, slot + 1, name);
            put(name_text, line);
            put(time_text, rom_text::punctuation_3);
            put(rank_text, rom_text::dashes);
            put(events_text, rom_text::dash);
            return;
        }
        print(rom_text::number_name_is_text, slot, globals::driver_record); // "%d name is %s"
        AT_W(empty) = 0;
        const int32_t seconds = MEM_W(SavedDriver::race_seconds, globals::driver_record);
        const int32_t events = MEM_H(SavedDriver::events, globals::driver_record);
        int32_t rank = MEM_BU(SavedDriver::rank, globals::driver_record);
        if (rank == 0) rank = 30;
        format(rom_text::number_text, slot + 1, name);
        put(name_text, line);
        format(rom_text::number_number_number, seconds / 3600, seconds / 60 % 60, seconds % 60); // "%02d:%02d:%02d"
        put(time_text, line);
        format(rom_text::number_format_32, rank);
        put(rank_text, line);
        format(rom_text::number_format_33, events);
        put(events_text, line);
    };

    const auto list_game = [&] {
        print(rom_text::found_wdc_on_controller_number, get(Notes::port) + 1); // "found WDC on controller %d"
        if (on(Notes::records_only)) {
            show_records_line(frame, notes, rom_text::space_15, rom_text::world_driver_records_found);
            return;
        }
        frame.call(pak_page_set_saved_driver_headings, notes);
        for (int slot = 0; slot < save_slots; ++slot) list_driver(slot);
        if (get(Notes::operation) != LoadGame) return;
        for (int slot = 0; slot < save_slots; ++slot)
            if (AT_W(entry(notes, Notes::slot_empty, slot)) == 0) return;
        AT_W(entry(notes, Notes::found, get(Notes::port))) = NoNote;
        message(NoData);
    };

    const auto list_replay = [&] {
        const auto race = [&](int field) { return int32_t(MEM_W(field, globals::pak_stored_race)); };
        frame.call(memory_copy, globals::pak_stored_race, globals::pak_request_buffer(rdram), race_setup_bytes);
        const bool is_ghost = race(RaceSetup::mode) == TimeAttackGhost;
        if (on(Notes::ghost)) {
            put(0, is_ghost ? rom_text::world_driver_ghost_found : rom_text::world_driver_replay_found);
            if (!is_ghost) print(rom_text::replay_data_found_not_ghost_data); // "replay data found, not ghost data"
        } else {
            put(0, is_ghost ? rom_text::world_driver_ghost_found_2 : race(RaceSetup::mode) == Versus ? rom_text::world_driver_2_player_replay_found : rom_text::world_driver_replay_found_2);
        }
        put(1, frame.call(career_car_name, frame.call(career_car_by_model, globals::career, race(RaceSetup::models))));
        const gpr pattern = race(RaceSetup::reversed) != 0 ? rom_text::text_char_r_3 : rom_text::text_char_3; // "%s %cR", "%s %c"
        const gpr course = frame.call(career_course_name, globals::career, race(RaceSetup::course));
        format(pattern, course, race(RaceSetup::layout) + 'A');
        put(2, line);
    };

    const auto list_nothing = [&] {
        const int32_t controller = get(Notes::port) + 1;
        switch (get(Notes::operation)) {
        case SaveGame:
            if (on(Notes::records_only)) {
                show_records_line(frame, notes, rom_text::space_16, rom_text::no_records_on_controller_pak);
                break;
            }
            frame.call(pak_page_set_saved_driver_headings, notes);
            for (int slot = 0; slot < save_slots; ++slot) {
                format(rom_text::number_empty, slot + 1);
                put(Notes::slot_text + slot, line);
                put(Notes::time_text + slot, rom_text::punctuation_4);
                put(Notes::rank_text + slot, rom_text::dashes_2);
                put(Notes::events_text + slot, rom_text::dash_2);
            }
            break;
        case SaveReplay:
            put(0, on(Notes::ghost) ? rom_text::no_world_driver_ghost_data : rom_text::no_world_driver_replay_data);
            put(1, rom_text::space_17);
            put(2, rom_text::space_18);
            color(frame, text(notes, 0), light);
            shadow(frame, text(notes, 0));
            break;
        case LoadGame:
            print(rom_text::no_wdc_to_load_on_controller_number, controller); // "no WDC to load on controller %d"
            message(NoData);
            break;
        case LoadReplay: {
            const bool ghost = on(Notes::ghost);
            print(ghost ? rom_text::no_wdc_ghost_on_controller_number : rom_text::no_wdc_ghost_on_controller_number_2, controller); // "no WDC ghost on controller %d"
            message(ghost ? NoGhost : NoReplay);
            break;
        }
        }
    };

    copy_words(rdram, name, globals::pak_no_name, Driver::name_length);
    MEM_B(Driver::name_length, name) = MEM_BU(Driver::name_length, globals::pak_no_name);
    print(rom_text::active_cont_is_number_2, get(Notes::port)); // "active cont is %d"
    if (const int32_t kind = selected(Notes::accessory); kind == NoAccessory || kind == RumblePak) {
        message(NoPaks);
        return;
    }
    if (get(Notes::port) < ports) {
        switch (selected(Notes::found)) {
        case GameNote:
            list_game();
            break;
        case ReplayNote:
            list_replay();
            break;
        case NoNote:
            list_nothing();
            break;
        case PakFull:
            print(rom_text::pak_full); // "pak full!!!!!"
            if (get(Notes::operation) == SaveGame) message(NoRoomForGame);
            else if (get(Notes::operation) == SaveReplay) message(NoRoomForReplay);
            break;
        case NoPak:
            print(rom_text::pak_empty); // "pak empty!!!!!"
            if (selected(Notes::accessory) == DamagedPak) message(PakDamaged);
            break;
        default:
            print(rom_text::impossible_to_get_this_message); // "impossible to get this message!!!!!"
            break;
        }
        for (int i = 0; i < row_texts; ++i) {
            color(frame, text(notes, i), light);
            shadow(frame, text(notes, i));
        }
    }
    MEM_B(Notes::listed, notes) = 1;
}

// pak_page_set_message(notes, message): sets a message of one to four lines. A
// message is named by the first of its lines in the ROM's table.
extern "C" void pak_page_set_message(uint8_t* rdram, recomp_context* ctx) {
    static constexpr uint32_t blanks[] = {rom_text::space_19.address, rom_text::space_20.address, rom_text::space_21.address};
    constexpr int first_slot = 0xF, blank_slot = 0xB;
    const gpr notes = ctx->r4;
    const int32_t message = ctx->r5;
    const Frame frame(rdram, ctx, 0x38);
    const auto object = [&](int line) { return text(notes, Notes::message_text + line); };
    for (int i = 0; i < 3; ++i) frame.call(text_set_small, object(i + 1), blank_slot + i, address(blanks[i]), 0);
    int more = 0;
    switch (message) {
    case PakDamaged:
        more = 3;
        break;
    case NoRoomForGame: case NoRoomForReplay: case Loaded: case Saved:
        more = 2;
        break;
    case NoPaks: case Overwrite:
        more = 1;
        break;
    }
    const gpr first = address(globals::pak_page_lines.address + uint32_t(message) * 4);
    for (int i = 1; i <= more; ++i)
        frame.call(text_set_small, object(i), first_slot + i, MEM_W(i * 4, first), 0);
    frame.call(text_set_small, object(0), first_slot, AT_W(first), 0);
    for (int i = 0; i < 4; ++i) shadow(frame, object(i));
    MEM_B(Notes::message, notes) = 1;
}
