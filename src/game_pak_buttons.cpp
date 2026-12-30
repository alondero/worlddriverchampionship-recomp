#include "game_menu.h"
#include "game_pak_steps.h"

extern "C" {
void sound_effect_play(uint8_t*, recomp_context*); // channel, sample, volume, pitch: play
void pak_page_list_contents(uint8_t*, recomp_context*); // notes: set the page's texts
void pak_pack_track_records(uint8_t*, recomp_context*); // : pack the track records
void pak_pack_quick_race_unlocks(uint8_t*, recomp_context*); // : pack the cars and tracks on offer
void pak_pack_options(uint8_t*, recomp_context*); // : pack the options
void pak_pack_saved_game(uint8_t*, recomp_context*); // notes: pack the saved game
void pak_pack_replay(uint8_t*, recomp_context*); // notes: pack a replay
void pak_page_set_message(uint8_t*, recomp_context*); // notes, message: set it
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
void osRecvMesg_recomp(uint8_t*, recomp_context*); // queue, message*, block
void osSendMesg_recomp(uint8_t*, recomp_context*); // queue, message, block
}

// What the buttons do on the Controller Pak page: Z repairs, A confirms, B
// takes a question back, Left and Right choose the pak, Up and Down the save
// slot. src/game_pak_operations.cpp then does the work. Game thread; a0 is the
// notes.
namespace {
using namespace wdc::pak_notes;
using wdc::guest::Frame;

constexpr int repair_command = 9, repair_failed = 8; // a Command and a Message
constexpr gpr last_race_mode = address(0x800DFA64);  // s32, in the setup of the race the note holds
constexpr int time_attack_ghost = 5;
constexpr int channel = 6, refused_sample = 0x3F, volume = 0x4000, pitch = 0x20000;
constexpr int row_texts = 12;                        // every text above the headings

constexpr gpr records_saved = address(0x800A0488), saving_replay = address(0x800A0498);
constexpr gpr has_loaded = address(0x800A04A8), active_port = address(0x800A04BC);

struct Buttons : NotesView {
    void message(int32_t number) const { frame.call(pak_page_set_message, notes, number); }
    template <typename... Args>
    void print(gpr format, Args... args) const { frame.call(sdk_rmonPrintf_empty, format, args...); }

    // Each returns whether the page takes the press.
    bool confirm() const;
    bool confirm_save(bool game) const;
    bool confirm_game() const;
    bool confirm_replay() const;
    void start_loading() const {
        next(LoadNote);
        flag(Page::loading, true);
    }
    void move_port(int step) const;
    void move_slot(int step) const;
};

bool Buttons::confirm_save(bool game) const {
    if (on(Page::saving) || on(Notes::save_done)) return false;
    const int32_t kind = found(port());
    // An empty slot of a game note needs no question. A replay always replaces the last one.
    const auto replaces = [&] {
        if (!game) return kind == ReplayNote;
        return kind == GameNote && (!slot_empty(get(Notes::slot)) || on(Notes::records_only));
    };
    if (!on(Page::asking) && replaces()) {
        message(Overwrite);
        flag(Page::asking, true);
        return false;
    }
    if (accessory(port()) == DamagedPak) return false;
    if (!on(Notes::listed)) return true;
    if (!game) print(saving_replay);
    if (found(port()) == PakFull) return false;
    if (!game) {
        message(Saving);
        frame.call(pak_pack_replay, notes);
    } else if (on(Notes::records_only)) {
        frame.call(pak_pack_track_records);
        frame.call(pak_pack_options);
        frame.call(pak_pack_quick_race_unlocks);
        print(records_saved);
    } else {
        frame.call(pak_pack_saved_game, notes);
    }
    next(AllocateNote);
    flag(Page::asking, false);
    flag(Page::saving, true);
    return true;
}

bool Buttons::confirm_game() const {
    if (on(Page::loading) || on(Notes::load_done) || found(port()) != GameNote) return false;
    if (on(Notes::listed)) start_loading();
    return true;
}

// The ghost page takes only a ghost, and the replay page anything else.
bool Buttons::confirm_replay() const {
    const bool holds_ghost = int32_t(MEM_W(0, last_race_mode)) == time_attack_ghost;
    if (on(Notes::ghost) != holds_ghost) {
        frame.call(sound_effect_play, channel, refused_sample, volume, pitch);
        return false;
    }
    print(has_loaded, MEM_BU(Notes::load_done, notes));
    print(active_port, port());
    if (on(Page::loading) || on(Notes::load_done) || found(port()) != ReplayNote) return false;
    if (on(Notes::listed)) {
        message(Loading);
        start_loading();
    }
    return true;
}

bool Buttons::confirm() const {
    if (const int32_t kind = accessory(port()); kind == NoAccessory || kind == RumblePak) return false;
    switch (get(Notes::operation)) {
    case LoadGame: return confirm_game();
    case SaveGame: return confirm_save(true);
    case LoadReplay: return confirm_replay();
    case SaveReplay: return confirm_save(false);
    default: return true;
    }
}

// Goes round to the next port with a pak. A pak whose note was found is read
// again to list it.
void Buttons::move_port(int step) const {
    if (on(Notes::load_done)) return;
    const int32_t before = port();
    if (!holds_pak(before)) return;
    int32_t port = before;
    do port = (port + step) % ports;
    while (!holds_pak(port));
    set(Notes::port, port);
    if (port == before) return;
    flag(Notes::message, false);
    if (found(port) == GameNote || found(port) == ReplayNote) {
        next(ReadName);
        flag(Notes::listed, false);
    } else {
        frame.call(pak_page_list_contents, notes);
    }
}

// A load skips the empty slots. The page draws the selected row gold.
void Buttons::move_slot(int step) const {
    const int32_t before = get(Notes::slot);
    int32_t slot = before;
    do slot = int32_t(uint32_t(slot) + step) % save_slots;
    while (get(Notes::operation) == LoadGame && slot_empty(slot) && slot != before);
    set(Notes::slot, slot);
    for (int i = 0; i < row_texts; ++i) wdc::menu::color(frame, text(notes, i), wdc::menu::light);
}
}

// pak_page_repair_selected(notes): Z: repairs the selected pak if it is damaged, and
// starts the operation over. Waits for the timing thread's answer.
extern "C" void pak_page_repair_selected(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = notes_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x20);
    const Buttons page{{rdram, frame, notes}};
    if (page.accessory(page.port()) != DamagedPak) return;
    MEM_W(Request::command, request) = repair_command;
    MEM_W(Request::port, request) = page.port();
    frame.call(osSendMesg_recomp, request_queue, request, 1);
    frame.call(osRecvMesg_recomp, answer_queue, answer_message, 1);
    page.set(Page::status, MEM_W(Request::status, request));
    if (MEM_W(Request::status, request) != 0) {
        page.message(repair_failed);
        return;
    }
    page.message(Repaired);
    page.flag(Page::listed, false);
    page.next(LookAtPaks);
}

// pak_page_take_back_overwrite_question(notes): B: takes "Overwrite data?" back. Returns whether it
// was shown, so that B does not also leave the page.
extern "C" void pak_page_take_back_overwrite_question(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = notes_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    const Buttons page{{rdram, frame, notes}};
    const bool asking = page.on(Page::asking);
    if (asking) {
        page.flag(Page::asking, false);
        page.flag(Page::message, false);
        frame.call(pak_page_list_contents, notes);
    }
    ctx->r2 = asking;
}

// pak_page_confirm_transfer(notes): A: starts the transfer once the note is listed. A
// save that replaces data asks first. Returns 0 when it refuses or asks, and 1
// otherwise, also when the note is not listed yet.
extern "C" void pak_page_confirm_transfer(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = notes_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x20);
    ctx->r2 = Buttons{{rdram, frame, notes}}.confirm();
}

// pak_page_previous_slot(notes): Up: the previous save slot.
extern "C" void pak_page_previous_slot(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = notes_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x28);
    Buttons{{rdram, frame, notes}}.move_slot(save_slots - 1);
}

// pak_page_next_slot(notes): Down: the next save slot.
extern "C" void pak_page_next_slot(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = notes_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x28);
    Buttons{{rdram, frame, notes}}.move_slot(1);
}

// pak_page_previous_port(notes): Left: the previous port with a pak.
extern "C" void pak_page_previous_port(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = notes_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    Buttons{{rdram, frame, notes}}.move_port(ports - 1);
}

// pak_page_next_port(notes): Right: the next port with a pak.
extern "C" void pak_page_next_port(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = notes_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    Buttons{{rdram, frame, notes}}.move_port(1);
}
