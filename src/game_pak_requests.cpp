#include "game_pak_notes.h"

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

// s32: the menu runs two updates a frame and reads no pads while it is set.
constexpr gpr pak_busy = address(0x80092EB8);
constexpr gpr pak_handles = address(0x800AAC98); // OSPfs[4]
constexpr int handle_bytes = 0x68, handle_id = 0xC, id_bytes = 0x20;

// libultra's results.
enum Status : int32_t { Ok = 0, NoPakThere = 1, NoSuchNote = 5, IdDamaged = 10 };

// How the game marks its notes: "NWOE" for company "5D", with no extension.
constexpr int32_t game_code = 0x4E574F45, company_code = 0x3544;
constexpr gpr game_name = address(0x80099A74);   // Pak characters: "worlddriver save"
constexpr gpr replay_name = address(0x80099A64); // "worlddriver data"
constexpr gpr no_extension = address(0x80099A84);
constexpr gpr note_state = address(0x800DF9C0);  // OSPfsState
constexpr int state_extension = 0xA, state_name = 0xE;
constexpr int driver_list_bytes = 0xC0;          // the three drivers of a saved game

constexpr gpr pak_inserted = address(0x800A04D0), no_pak = address(0x800A04F0);
constexpr gpr rumble_pak = address(0x800A050C), damaged_pak = address(0x800A0524);
constexpr gpr free_notes = address(0x800A053C), free_pages = address(0x800A0560), pak_full = address(0x800A0584);
constexpr gpr first_word = address(0x800A05A0), second_word = address(0x800A05A8); // "%08x"
constexpr gpr note_found = address(0x800A05B0), other_notes = address(0x800A05D0);
constexpr gpr getting_name = address(0x800A05E8), file_name = address(0x800A0614);
constexpr gpr name_retry = address(0x800A0624), name_error = address(0x800A064C);
constexpr gpr allocating = address(0x800A0664), allocated = address(0x800A0678);
constexpr gpr file_number = address(0x800A069C), sending_read = address(0x800A06B0), sending_write = address(0x800A06D0);
constexpr gpr heading_for_save = address(0x800A06F0), full_write = address(0x800A070C);
constexpr gpr full_read = address(0x800A0718), heading_for_load = address(0x800A0724);
constexpr gpr whole_replay = address(0x800A0740), replay_heading = address(0x800A0764);
constexpr gpr read_done = address(0x800A078C), read_text = address(0x800A07A0);
constexpr gpr write_done = address(0x800A07A4), written_text = address(0x800A07B8);

struct Step {
    uint8_t* rdram;
    recomp_context* ctx;
    const Frame& frame;
    gpr notes;

    int32_t get(int field) const { return MEM_W(field, notes); }
    int32_t port() const { return get(Notes::port); }
    int32_t scanned() const { return get(Notes::scanned_port); }
    int32_t operation() const { return get(Notes::operation); }
    int32_t answer(int field) const { return MEM_W(field, request); }
    void ask(int field, int32_t value) const { MEM_W(field, request) = value; }
    void busy(int32_t value) const { MEM_W(0, pak_busy) = value; }
    template <typename... Args>
    void print(gpr format, Args... args) const { frame.call(sdk_rmonPrintf_empty, format, args...); }

    bool waiting() const { return MEM_BU(Notes::waiting, notes) != 0; }
    void waiting(bool value) const { MEM_B(Notes::waiting, notes) = value; }
    void send() const { frame.call(osSendMesg_recomp, request_queue, request, 1); }
    void send_first() const {
        send();
        waiting(true);
    }
    bool answered() const { return frame.call(osRecvMesg_recomp, answer_queue, answer_message, 0) == 0; }
    void returns(int32_t value) const { ctx->r2 = value; }

    // The scans look at one port at a time.
    int32_t accessory(int32_t index) const { return MEM_W(0, entry(notes, Notes::accessory, index)); }
    int32_t found(int32_t index) const { return MEM_W(0, entry(notes, Notes::found, index)); }
    void found(int32_t index, int32_t value) const { MEM_W(0, entry(notes, Notes::found, index)) = value; }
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
        MEM_H(Request::company, request) = company_code;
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
    const auto accessory = [&](int32_t kind) { MEM_W(0, entry(notes, Notes::accessory, scanned())) = kind; };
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
            step.print(pak_inserted, scanned() + 1);
            const int32_t port = scanned();
            frame.call(memory_copy, ADD32(notes, Notes::pak_ids + port * id_bytes),
                ADD32(pak_handles, port * handle_bytes + handle_id), id_bytes);
            MEM_B(Notes::pak_ready, ADD32(notes, scanned())) = 1;
            accessory(GoodPak);
            break;
        }
        case NoPakThere:
            step.print(no_pak, scanned() + 1);
            break;
        case IdDamaged:
            step.ask(Request::command, Rumble);
            step.ask(Request::port, scanned());
            step.send();
            frame.call(osRecvMesg_recomp, answer_queue, answer_message, 1);
            if (step.answer(Request::status) == Ok) {
                accessory(RumblePak);
                step.print(rumble_pak, scanned());
            } else {
                accessory(DamagedPak);
                step.print(damaged_pak, scanned());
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
            step.ask(Request::answer, answer_queue);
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
            step.print(free_notes, step.scanned() + 1, total - used);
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
            step.ask(Request::answer, answer_queue);
            step.ask(Request::port, step.scanned());
            step.send_first();
        }
        if (!step.answered()) {
            step.returns(0);
            return;
        }
        const int32_t pages = step.answer(Request::status) == Ok ? step.answer(Request::value) >> 8 : 0;
        step.print(free_pages, step.scanned() + 1, pages);
        const int32_t needed = step.operation() == SaveGame ? game_pages : replay_pages;
        if ((step.operation() == SaveGame || step.operation() == SaveReplay) && pages < needed)
            step.found(step.scanned(), PakFull);
        if (step.found(step.scanned()) == PakFull) step.print(pak_full, step.scanned() + 1);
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
            step.print(first_word, step.answer(Request::value));
            step.print(second_word, step.answer(Request::second));
            if (for_game()) step.ask(Request::name, game_name);
            if (for_replay()) step.ask(Request::name, replay_name);
            step.ask(Request::extension, no_extension);
            step.ask(Request::file, 0);
            step.ask(Request::answer, answer_queue);
            step.send_first();
        }
        if (!step.answered()) {
            step.returns(0);
            return;
        }
        const int32_t status = step.answer(Request::status);
        if (status == Ok) {
            step.print(note_found, step.scanned() + 1, step.answer(Request::file));
            if (for_game()) step.found(step.scanned(), GameNote);
            if (for_replay()) step.found(step.scanned(), ReplayNote);
            MEM_W(0, entry(notes, Notes::file, step.scanned())) = step.answer(Request::file);
        } else if (status == NoSuchNote && step.found(step.scanned()) != PakFull) {
            step.found(step.scanned(), NoNote);
            step.print(other_notes, step.scanned() + 1);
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
        step.ask(Request::note_state, note_state);
        step.ask(Request::port, step.port());
        step.ask(Request::command, NoteState);
        step.ask(Request::file, MEM_W(0, entry(notes, Notes::file, step.port())));
        step.send_first();
        step.print(getting_name, step.answer(Request::file), step.port() + 1);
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
        for (int32_t character; (character = MEM_BU(state_name + length, note_state)) != 0; ++length)
            MEM_B(length, text) = ascii(character);
        MEM_B(length++, text) = ' ';
        if (const int32_t extension = MEM_BU(state_extension, note_state)) MEM_B(length++, text) = ascii(extension);
        while (length < name_text_bytes) MEM_B(length++, text) = 0;
        step.print(file_name, text);
    } else if (status <= NoSuchNote) {
        step.print(name_retry);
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
        step.print(name_error);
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
            step.ask(Request::name, operation == SaveGame ? game_name : replay_name);
            step.ask(Request::extension, no_extension);
            step.ask(Request::length, operation == SaveGame ? game_note_bytes : replay_note_bytes);
        }
        step.ask(Request::file, 0);
        step.send_first();
        step.print(allocating);
    }
    if (!step.answered()) {
        step.returns(0);
        return;
    }
    if (step.answer(Request::status) == Ok) {
        MEM_W(0, entry(notes, Notes::file, step.port())) = step.answer(Request::file);
        if (step.operation() == SaveGame) step.found(step.port(), GameNote);
        if (step.operation() == SaveReplay) step.found(step.port(), ReplayNote);
        step.print(allocated);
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
        step.ask(Request::file, MEM_W(0, entry(notes, Notes::file, step.port())));
        step.print(file_number, step.answer(Request::file));
        step.ask(Request::value, read ? 0 : 1);
        step.print(read ? sending_read : sending_write, step.port());
        switch (step.operation()) {
        case SaveGame:
            if (read) transfer(heading_for_save, driver_list_bytes);
            else transfer(full_write, game_note_bytes);
            break;
        case LoadGame:
            if (whole) transfer(full_read, game_note_bytes);
            else transfer(heading_for_load, driver_list_bytes);
            break;
        case LoadReplay:
        case SaveReplay:
            if (whole) transfer(whole_replay, replay_note_bytes);
            else transfer(replay_heading, race_setup_bytes);
            break;
        }
        step.ask(Request::answer, answer_queue);
        step.send_first();
    }
    if (!step.answered()) {
        step.busy(1);
        step.returns(0);
        return;
    }
    const uint32_t status = step.answer(Request::status);
    if (status == Ok) {
        step.print(read ? read_done : write_done);
        step.print(read ? read_text : written_text, step.answer(Request::buffer));
    } else if (status <= 6) {
        // "error N during read write". The texts for 3 and 4 are the wrong way round.
        static constexpr uint32_t errors[] = {0x800A07BC, 0x800A07D8, 0x800A0810, 0x800A07F4, 0x800A082C, 0x800A0848};
        step.failed();
        step.print(address(errors[status - 1]));
    }
    step.done();
}

// pak_convert_character(notes, character): the ASCII character for one of the Pak's
// own, or an asterisk past the table. The letters are lower case.
extern "C" void pak_convert_character(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr characters = address(0x80099AA8); // u8[66]
    const Frame frame(rdram, ctx, 0x48);
    const gpr table = frame.local(4);
    const int32_t character = uint8_t(ctx->r5);
    copy_words(rdram, table, characters, 0x40);
    MEM_H(0x40, table) = MEM_HU(0x40, characters);
    ctx->r2 = character < 0x42 ? MEM_BU(character, table) : '*';
}
