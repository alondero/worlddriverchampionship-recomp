#include "game_pak_notes.h"
#include "guest_globals.h"
#include "guest_texts.h"

extern "C" {
void memory_copy(uint8_t*, recomp_context*); // to, from, bytes: copy
void pak_convert_character(uint8_t*, recomp_context*); // notes, Pak character: its ASCII character
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
void osRecvMesg_recomp(uint8_t*, recomp_context*);
void osSendMesg_recomp(uint8_t*, recomp_context*);
}

// The steps the Controller Pak page takes to find, read and write its notes.
// Each sends one request to the timing thread and is called again every frame
// until it returns 1. Zero means that it still waits, or has another port to
// look at. The page's operations choose the order of the steps.
namespace {
using namespace wdc::pak_notes;
using wdc::guest::Frame;
using wdc::guest::copy_words;

constexpr int handle_bytes = 0x68, handle_id = 0xC, id_bytes = 0x20;

// libultra's results.
enum Status : int32_t { Ok = 0, NoPakThere = 1, NoSuchNote = 5, IdDamaged = 10 };

// How the game marks its notes: "NWOE" for company "5D", with no extension.
constexpr int32_t game_code = 0x4E574F45, company_code = 0x3544;
constexpr int state_extension = 0xA, state_name = 0xE;
constexpr int driver_list_bytes = 0xC0;          // the three drivers of a saved game

struct Step {
    uint8_t* rdram;
    recomp_context* ctx;
    const Frame& frame;
    gpr notes;

    int32_t get(int field) const { return MEM_W(field, notes); }
    int32_t port() const { return get(Notes::port); }
    int32_t scanned() const { return get(Notes::scanned_port); }
    int32_t operation() const { return get(Notes::operation); }
    int32_t answer(int field) const { return MEM_W(field, globals::pak_request); }
    void ask(int field, int32_t value) const { MEM_W(field, globals::pak_request) = value; }
    void busy(int32_t value) const { globals::menu_fixed_updates(rdram) = value; }
    template <typename... Args>
    void print(gpr format, Args... args) const { frame.call(sdk_rmonPrintf_empty, format, args...); }

    bool waiting() const { return MEM_BU(Notes::waiting, notes) != 0; }
    void waiting(bool value) const { MEM_B(Notes::waiting, notes) = value; }
    void send() const { frame.call(osSendMesg_recomp, globals::pak_requests, globals::pak_request, 1); }
    void send_first() const {
        send();
        waiting(true);
    }
    bool answered() const { return frame.call(osRecvMesg_recomp, globals::pak_answers, globals::pak_answer_message, 0) == 0; }
    void returns(int32_t value) const { ctx->r2 = value; }

    // The scans look at one port at a time.
    int32_t accessory(int32_t index) const { return AT_W(entry(notes, Notes::accessory, index)); }
    int32_t found(int32_t index) const { return AT_W(entry(notes, Notes::found, index)); }
    void found(int32_t index, int32_t value) const { AT_W(entry(notes, Notes::found, index)) = value; }
    void next_port() const {
        MEM_W(Notes::scanned_port, notes) = scanned() + 1;
        waiting(false);
        returns(0);
    }
    void scan_done() const {
        waiting(false);
        MEM_W(Notes::scanned_port, notes) = 0;
        busy(0);
        returns(1);
    }
    // The steps after the scans use the selected port alone.
    void done() const {
        waiting(false);
        busy(0);
        returns(1);
    }
    bool has_note() const {
        const int32_t kind = found(port());
        return kind == GameNote || kind == ReplayNote;
    }
    void failed() const { MEM_B(Notes::load_done, notes) = 1; }
    void ask_for_note() const {
        MEM_H(Request::company, globals::pak_request) = company_code;
        ask(Request::game_code, game_code);
    }
};
}

// pak_identify_accessories(notes): finds what is in each controller. A pak without
// valid data is either damaged or a Rumble Pak, which a second request tells
// apart. Returns 1 after the last port.
extern "C" void pak_identify_accessories(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = ctx->r4;
    wdc_require_guest_range(notes, Notes::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const Step step{rdram, ctx, frame, notes};
    const auto scanned = [&] { return step.scanned(); };
    const auto accessory = [&](int32_t kind) { AT_W(entry(notes, Notes::accessory, scanned())) = kind; };
    step.busy(1);
    if (scanned() >= ports) {
        MEM_B(Notes::message, notes) = 0;
        step.scan_done();
        return;
    }
    if (MEM_BU(Notes::plugged, notes) & (1 << (scanned() & 31))) {
        if (!step.waiting()) {
            step.ask(Request::command, Identify);
            step.ask(Request::port, scanned());
            step.send_first();
        }
        if (!step.answered()) {
            step.returns(0);
            return;
        }
        MEM_W(Notes::status, notes) = step.answer(Request::status);
        step.found(scanned(), NoPak);
        switch (step.get(Notes::status)) {
        case Ok: {
            step.print(rom_text::pak_inserted_in_controller_number_2, scanned() + 1);
            const int32_t port = scanned();
            frame.call(memory_copy, ADD32(notes, Notes::pak_ids + port * id_bytes),
                ADD32(globals::pak_handles, port * handle_bytes + handle_id), id_bytes);
            MEM_B(Notes::pak_ready, ADD32(notes, scanned())) = 1;
            accessory(GoodPak);
            break;
        }
        case NoPakThere:
            step.print(rom_text::no_pak_in_controller_number, scanned() + 1);
            break;
        case IdDamaged:
            step.ask(Request::command, Rumble);
            step.ask(Request::port, scanned());
            step.send();
            frame.call(osRecvMesg_recomp, globals::pak_answers, globals::pak_answer_message, 1);
            if (step.answer(Request::status) == Ok) {
                accessory(RumblePak);
                step.print(rom_text::rumble_pak_in_cont_number, scanned());
            } else {
                accessory(DamagedPak);
                step.print(rom_text::damaged_pak_in_cont_number, scanned());
            }
            break;
        }
    }
    step.next_port();
}

// pak_check_free_notes(notes): marks each good pak full that has no free note, or
// that does not say. Returns 1 after the last port.
extern "C" void pak_check_free_notes(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = ctx->r4;
    wdc_require_guest_range(notes, Notes::bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    const Step step{rdram, ctx, frame, notes};
    step.busy(1);
    if (step.scanned() >= ports) {
        step.scan_done();
        return;
    }
    if (step.accessory(step.scanned()) == GoodPak) {
        if (!step.waiting()) {
            step.ask(Request::command, CountNotes);
            step.ask(Request::value, 0);
            step.ask(Request::second, 0);
            step.ask(Request::answer, int32_t(globals::pak_answers));
            step.ask(Request::port, step.scanned());
            step.send_first();
        }
        if (!step.answered()) {
            step.returns(0);
            return;
        }
        int32_t total = 0, used = 0;
        if (step.answer(Request::status) == Ok) {
            total = step.answer(Request::value);
            used = step.answer(Request::second);
            step.print(rom_text::free_notes_on_controller_number_number, step.scanned() + 1, total - used);
        }
        if (total == used) step.found(step.scanned(), PakFull);
    }
    step.next_port();
}

// pak_check_free_pages(notes): marks each good pak full that has too few free
// pages for the note being saved. A replay needs 112 pages, but the ROM lets
// 110 pass. Returns 1 after the last port.
extern "C" void pak_check_free_pages(uint8_t* rdram, recomp_context* ctx) {
    constexpr int32_t game_pages = 11, replay_pages = 110;
    const gpr notes = ctx->r4;
    wdc_require_guest_range(notes, Notes::bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    const Step step{rdram, ctx, frame, notes};
    step.busy(1);
    if (step.scanned() >= ports) {
        step.scan_done();
        return;
    }
    if (step.accessory(step.scanned()) == GoodPak) {
        if (!step.waiting()) {
            step.ask(Request::command, FreePages);
            step.ask(Request::value, 0);
            step.ask(Request::answer, int32_t(globals::pak_answers));
            step.ask(Request::port, step.scanned());
            step.send_first();
        }
        if (!step.answered()) {
            step.returns(0);
            return;
        }
        const int32_t pages = step.answer(Request::status) == Ok ? step.answer(Request::value) >> 8 : 0;
        step.print(rom_text::free_pages_on_controller_number_number, step.scanned() + 1, pages);
        const int32_t needed = step.operation() == SaveGame ? game_pages : replay_pages;
        if ((step.operation() == SaveGame || step.operation() == SaveReplay) && pages < needed)
            step.found(step.scanned(), PakFull);
        if (step.found(step.scanned()) == PakFull) step.print(rom_text::pak_full_on_controller_number, step.scanned() + 1);
    }
    step.next_port();
}

// pak_find_game_note(notes): looks for the game's note, or its replay note, on
// each good pak. A note it finds replaces the mark of a full pak. Returns 1
// after the last port.
extern "C" void pak_find_game_note(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = ctx->r4;
    wdc_require_guest_range(notes, Notes::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const Step step{rdram, ctx, frame, notes};
    const auto for_game = [&] { return step.operation() == LoadGame || step.operation() == SaveGame; };
    const auto for_replay = [&] { return step.operation() == LoadReplay || step.operation() == SaveReplay; };
    step.busy(1);
    if (step.scanned() >= ports) {
        step.scan_done();
        return;
    }
    if (step.accessory(step.scanned()) == GoodPak) {
        if (!step.waiting()) {
            step.ask(Request::command, FindNote);
            step.ask_for_note();
            step.ask(Request::port, step.scanned());
            step.print(rom_text::number_format_30, step.answer(Request::value));
            step.print(rom_text::number_format_31, step.answer(Request::second));
            if (for_game()) step.ask(Request::name, int32_t(globals::pak_game_name));
            if (for_replay()) step.ask(Request::name, int32_t(globals::pak_replay_name));
            step.ask(Request::extension, int32_t(globals::pak_no_extension));
            step.ask(Request::file, 0);
            step.ask(Request::answer, int32_t(globals::pak_answers));
            step.send_first();
        }
        if (!step.answered()) {
            step.returns(0);
            return;
        }
        const int32_t status = step.answer(Request::status);
        if (status == Ok) {
            step.print(rom_text::wdc_found_on_pak_number_in_slot_number, step.scanned() + 1, step.answer(Request::file));
            if (for_game()) step.found(step.scanned(), GameNote);
            if (for_replay()) step.found(step.scanned(), ReplayNote);
            AT_W(entry(notes, Notes::file, step.scanned())) = step.answer(Request::file);
        } else if (status == NoSuchNote && step.found(step.scanned()) != PakFull) {
            step.found(step.scanned(), NoNote);
            step.print(rom_text::other_stuff_in_pak_number, step.scanned() + 1);
        }
    }
    step.next_port();
}

// pak_read_note_name(notes): reads the name of the selected pak's note, only to
// print it. An error starts the operation over twice and then ends the load.
// Returns 0 while it waits and when it starts over.
extern "C" void pak_read_note_name(uint8_t* rdram, recomp_context* ctx) {
    constexpr int name_text = 0x44, name_text_bytes = 0x14;
    const gpr notes = ctx->r4;
    wdc_require_guest_range(notes, Notes::bytes, 4);
    const Frame frame(rdram, ctx, 0x58);
    const Step step{rdram, ctx, frame, notes};
    if (step.port() >= ports || !step.has_note()) {
        step.done();
        return;
    }
    if (!step.waiting()) {
        step.ask(Request::note_state, int32_t(globals::pak_note_state));
        step.ask(Request::port, step.port());
        step.ask(Request::command, NoteState);
        step.ask(Request::file, AT_W(entry(notes, Notes::file, step.port())));
        step.send_first();
        step.print(rom_text::getting_file_name_from_note_number_on_cont_number, step.answer(Request::file), step.port() + 1);
    }
    if (!step.answered()) {
        step.busy(1);
        step.returns(0);
        return;
    }
    const uint32_t status = step.answer(Request::status);
    if (status == Ok) {
        const auto ascii = [&](int32_t character) { return int8_t(frame.call(pak_convert_character, notes, character)); };
        const gpr text = frame.local(name_text);
        int length = 0;
        for (int32_t character; (character = MEM_BU(state_name + length, globals::pak_note_state)) != 0; ++length)
            MEM_B(length, text) = ascii(character);
        MEM_B(length++, text) = ' ';
        if (const int32_t extension = MEM_BU(state_extension, globals::pak_note_state)) MEM_B(length++, text) = ascii(extension);
        while (length < name_text_bytes) MEM_B(length++, text) = 0;
        step.print(rom_text::file_name_text, text);
    } else if (status <= NoSuchNote) {
        step.print(rom_text::error_during_m_getfilenames_retrying);
        if (step.get(Notes::retries) < 2) {
            MEM_W(Notes::step, notes) = 0;
            step.done();
            MEM_W(Notes::retries, notes) = step.get(Notes::retries) + 1;
            step.returns(0);
            return;
        }
        step.failed();
    } else {
        step.failed();
        step.print(rom_text::error_m_getfilenames);
    }
    step.done();
}

// pak_allocate_note(notes): makes the note on the selected pak if it has none.
// Returns 1 when that is settled, also after an error, which it does not report.
extern "C" void pak_allocate_note(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = ctx->r4;
    wdc_require_guest_range(notes, Notes::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const Step step{rdram, ctx, frame, notes};
    step.busy(1);
    if (step.port() >= ports || step.has_note()) {
        step.done();
        return;
    }
    if (!step.waiting()) {
        step.ask(Request::command, Allocate);
        step.ask_for_note();
        step.ask(Request::port, step.port());
        if (const int32_t operation = step.operation(); operation == SaveGame || operation == SaveReplay) {
            step.ask(Request::name, operation == SaveGame ? globals::pak_game_name : globals::pak_replay_name);
            step.ask(Request::extension, int32_t(globals::pak_no_extension));
            step.ask(Request::length, operation == SaveGame ? game_note_bytes : replay_note_bytes);
        }
        step.ask(Request::file, 0);
        step.send_first();
        step.print(rom_text::allocate_underway);
    }
    if (!step.answered()) {
        step.returns(0);
        return;
    }
    if (step.answer(Request::status) == Ok) {
        AT_W(entry(notes, Notes::file, step.port())) = step.answer(Request::file);
        if (step.operation() == SaveGame) step.found(step.port(), GameNote);
        if (step.operation() == SaveReplay) step.found(step.port(), ReplayNote);
        step.print(rom_text::file_allocation_successful_yea);
    }
    step.done();
}

// pak_transfer_note(notes, read, whole): moves the selected pak's note between
// the pak and the request's buffer. Unless `whole` is set, a load reads only
// what the page lists: the three drivers, or the replay's race. Saving a game
// reads the drivers or writes everything, whatever `whole` says. Returns 1 when
// done; an error ends a load as if it had finished.
extern "C" void pak_transfer_note(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = ctx->r4;
    const bool read = uint8_t(ctx->r5) != 0, whole = uint8_t(ctx->r6) != 0;
    wdc_require_guest_range(notes, Notes::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const Step step{rdram, ctx, frame, notes};
    if (step.port() >= ports || !step.has_note()) {
        step.done();
        return;
    }
    const auto transfer = [&](gpr text, int32_t length) {
        step.print(text);
        step.ask(Request::second, 0);
        step.ask(Request::length, length);
    };
    if (!step.waiting()) {
        step.ask(Request::command, Transfer);
        step.ask(Request::port, step.port());
        step.ask(Request::file, AT_W(entry(notes, Notes::file, step.port())));
        step.print(rom_text::file_number_is_number, step.answer(Request::file));
        step.ask(Request::value, read ? 0 : 1);
        step.print(read ? rom_text::sending_read_message_cont_number : rom_text::sending_write_message_cont_number, step.port());
        switch (step.operation()) {
        case SaveGame:
            if (read) transfer(rom_text::read_data_for_save_screen, driver_list_bytes);
            else transfer(rom_text::full_write, game_note_bytes);
            break;
        case LoadGame:
            if (whole) transfer(rom_text::full_read, game_note_bytes);
            else transfer(rom_text::read_data_for_load_screen, driver_list_bytes);
            break;
        case LoadReplay:
        case SaveReplay:
            if (whole) transfer(rom_text::worlddriver_replay_full_read_write, replay_note_bytes);
            else transfer(rom_text::worlddriver_replay_header_read_write, race_setup_bytes);
            break;
        }
        step.ask(Request::answer, int32_t(globals::pak_answers));
        step.send_first();
    }
    if (!step.answered()) {
        step.busy(1);
        step.returns(0);
        return;
    }
    const uint32_t status = step.answer(Request::status);
    if (status == Ok) {
        step.print(read ? rom_text::read_successful : rom_text::write_successful);
        step.print(read ? rom_text::text_format_8 : rom_text::text_format_9, step.answer(Request::buffer));
    } else if (status <= 6) {
        // "error N during read write". The texts for 3 and 4 are the wrong way round.
        static constexpr uint32_t errors[] = {rom_text::error_1_during_read_write.address, rom_text::error_2_during_read_write.address, rom_text::error_4_during_read_write.address, rom_text::error_3_during_read_write.address, rom_text::error_5_during_read_write.address, rom_text::error_6_during_read_write.address};
        step.failed();
        step.print(address(errors[status - 1]));
    }
    step.done();
}

// pak_convert_character(notes, character): the ASCII character for one of the Pak's
// own, or an asterisk past the table. The letters are lower case.
extern "C" void pak_convert_character(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x48);
    constexpr int characters = 66, last_two = 64; // u8, copied by words and then by a half
    const gpr table = frame.local(4);
    const int32_t character = uint8_t(ctx->r5);
    copy_words(rdram, table, globals::pak_font_characters, last_two);
    MEM_H(last_two, table) = MEM_HU(last_two, globals::pak_font_characters);
    ctx->r2 = character < characters ? MEM_BU(character, table) : '*';
}
