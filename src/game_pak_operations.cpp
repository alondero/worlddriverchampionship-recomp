#include "game_pak_steps.h"
#include "guest_texts.h"

extern "C" {
void pak_page_watch_controllers(uint8_t*, recomp_context*); // notes: look which controllers are connected
void pak_page_watch_accessories(uint8_t*, recomp_context*); // notes: look which ports have an accessory
void pak_identify_accessories(uint8_t*, recomp_context*); // notes: identify what is in each controller, 1 when done
void pak_check_free_notes(uint8_t*, recomp_context*); // notes: mark paks without a free note, 1 when done
void pak_check_free_pages(uint8_t*, recomp_context*); // notes: mark paks without enough free pages, 1 when done
void pak_find_game_note(uint8_t*, recomp_context*); // notes: find the game's note on each pak, 1 when done
void pak_read_note_name(uint8_t*, recomp_context*); // notes: read the note's name, 1 when done
void pak_allocate_note(uint8_t*, recomp_context*); // notes: make the note, 1 when done
void pak_transfer_note(uint8_t*, recomp_context*); // notes, read, whole: move the note, 1 when done
void pak_page_list_contents(uint8_t*, recomp_context*); // notes: set the page's texts
void pak_unpack_track_records(uint8_t*, recomp_context*); // notes: unpack the track records
void pak_unpack_quick_race_unlocks(uint8_t*, recomp_context*); // notes: unpack the cars and tracks on offer; loading has ended
void pak_unpack_options(uint8_t*, recomp_context*); // : unpack the options
void pak_unpack_selected_driver(uint8_t*, recomp_context*); // notes: continue the selected driver's career
void pak_unpack_replay(uint8_t*, recomp_context*); // notes: unpack a replay as the last race
void pak_page_set_message(uint8_t*, recomp_context*); // notes, message: set it
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
}

// The Controller Pak page's four operations. The menu calls the page's own one
// every frame; it does the current step and chooses the next. All look at the
// paks first, list the note and then rest at Idle, where they start over when
// a controller or a pak is changed. src/game_pak_buttons.cpp starts the
// transfer. A finished operation rests for good. Game thread; a0 is the notes.
namespace {
using namespace wdc::pak_notes;
using wdc::guest::Frame;

struct Operator : NotesView {
    // One request of a step. Does nothing more until it has finished.
    template <typename... Args>
    bool finished(recomp_func_t* request, Args... args) const { return frame.call(request, notes, args...) != 0; }
    void message(int32_t number) const { frame.call(pak_page_set_message, notes, number); }
    void list() const { frame.call(pak_page_list_contents, notes); }
    template <typename... Args>
    void print(uint32_t format, Args... args) const { frame.call(sdk_rmonPrintf_empty, address(format), args...); }

    void watch_ports() const {
        frame.call(pak_page_watch_accessories, notes);
        frame.call(pak_page_watch_controllers, notes);
    }
    // Selects the first port that `fits`. Returns false if none does.
    bool select_port(auto&& fits) const {
        int32_t port = 0;
        while (port < ports && !fits(port)) ++port;
        set(Notes::port, port);
        return port < ports;
    }
    bool select_pak() const {
        return select_port([&](int32_t port) { return holds_pak(port); });
    }
    void save(Found note, uint32_t no_paks, uint32_t active_port) const;
    void missing_note(uint32_t format) const;
};

// A save lists the note that it would replace. Allocating comes after that,
// once the player confirms.
void Operator::save(Found note, uint32_t no_paks, uint32_t active_port) const {
    switch (get(Notes::step)) {
    case Idle:
        if (!on(Notes::save_done)) watch_ports();
        break;
    case LookAtPaks:
        if (!finished(pak_identify_accessories)) break;
        if (!select_pak()) {
            print(no_paks);
            next(Idle);
            set(Notes::port, 0);
            message(NoPaks);
        } else {
            if (accessory(port()) == DamagedPak) {
                next(Idle);
                message(PakDamaged);
            }
            next(CheckNotes);
        }
        print(active_port, port() + 1);
        break;
    case CheckNotes:
        if (finished(pak_check_free_notes)) next(CheckPages);
        break;
    case CheckPages:
        if (finished(pak_check_free_pages)) next(FindNotes);
        break;
    case FindNotes:
        if (!finished(pak_find_game_note)) break;
        if (found(port()) != note) {
            next(Idle);
            list();
        }
        next(ReadName);
        break;
    case ReadName:
        if (finished(pak_read_note_name)) next(ReadNote);
        break;
    case ReadNote:
        if (!finished(pak_transfer_note, 1, 0)) break;
        list();
        next(Idle);
        break;
    case AllocateNote:
        if (finished(pak_allocate_note)) next(WriteNote);
        break;
    case WriteNote:
        if (!finished(pak_transfer_note, 0, 1)) break;
        next(Idle);
        flag(Page::saving, false);
        flag(Notes::message, false);
        message(Saved);
        flag(Notes::save_done, true);
        break;
    }
}

// No pak has the note to load: selects the first pak and says so.
void Operator::missing_note(uint32_t format) const {
    if (!select_pak()) set(Notes::port, 0);
    if (get(Notes::operation) == LoadGame && on(Page::starting)) flag(Notes::load_done, true);
    next(Idle);
    print(format);
    message(NoData);
}
}

// pak_save_game_step(notes, records only): a step of saving the game, or only
// the track records and settings.
extern "C" void pak_save_game_step(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = notes_object(ctx->r4);
    const int32_t records_only = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    const Operator page{{rdram, frame, notes}};
    MEM_B(Page::records_only, notes) = records_only;
    page.set(Page::operation, SaveGame);
    page.save(GameNote, rom_text::no_freaking_paks.address, rom_text::active_cont_number.address); // "no freaking paks!!!!\n", "active cont %d\n"
}

// pak_save_replay_step(notes, ghost): a step of saving a replay note: the ghost on
// the ghost page, or else the last race.
extern "C" void pak_save_replay_step(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = notes_object(ctx->r4);
    const int32_t ghost = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    const Operator page{{rdram, frame, notes}};
    MEM_B(Page::ghost, notes) = ghost;
    page.set(Page::operation, SaveReplay);
    page.save(ReplayNote, rom_text::no_freaking_paks_2.address, rom_text::active_cont_number_2.address); // "no freaking paks!!!!\n", "active cont %d\n"
}

// pak_load_game_step(notes, starting): a step of loading the game. When the
// menus open (`starting`), it loads what the note's drivers share without
// asking. Otherwise it lists the drivers and selects the first one.
extern "C" void pak_load_game_step(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = notes_object(ctx->r4);
    const int32_t starting = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    const Operator page{{rdram, frame, notes}};
    const auto unpack_shared = [&] {
        frame.call(pak_unpack_track_records, notes);
        frame.call(pak_unpack_options);
        frame.call(pak_unpack_quick_race_unlocks, notes);
    };
    page.set(Page::operation, LoadGame);
    MEM_B(Page::starting, notes) = starting;
    switch (page.get(Page::step)) {
    case Idle:
        if (!page.on(Page::load_done)) page.watch_ports();
        break;
    case LookAtPaks:
        if (page.finished(pak_identify_accessories)) page.next(FindNotes);
        break;
    case FindNotes:
        if (!page.finished(pak_find_game_note)) break;
        if (!page.select_port([&](int32_t port) { return page.found(port) == GameNote; }))
            page.missing_note(rom_text::no_wdc_paks_inserted.address); // "no WDC paks inserted\n"
        page.next(ReadName);
        break;
    case ReadName:
        if (!page.finished(pak_read_note_name)) break;
        page.set(Page::slot, 0);
        page.next(ReadNote);
        break;
    case ReadNote:
        if (page.on(Page::starting)) {
            if (!page.finished(pak_transfer_note, 1, 1)) break;
            unpack_shared();
            page.flag(Page::listed, true);
            page.next(Idle);
            page.flag(Page::starting, false);
        } else {
            if (!page.finished(pak_transfer_note, 1, 0)) break;
            page.list();
            int32_t slot = 0;
            while (slot < save_slots && page.slot_empty(slot)) ++slot;
            page.set(Page::slot, slot < save_slots ? slot : 0);
            page.next(Idle);
        }
        break;
    case LoadNote:
        if (!page.finished(pak_transfer_note, 1, 1)) break;
        unpack_shared();
        frame.call(pak_unpack_selected_driver, notes);
        page.next(Idle);
        page.message(Loaded);
        page.flag(Page::loading, false);
        page.flag(Page::load_done, true);
        break;
    }
}

// pak_load_replay_step(notes, ghost): a step of loading a replay note, for the
// ghost page or the replay page.
extern "C" void pak_load_replay_step(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = notes_object(ctx->r4);
    const int32_t ghost = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    const Operator page{{rdram, frame, notes}};
    MEM_B(Page::ghost, notes) = ghost;
    page.set(Page::operation, LoadReplay);
    switch (page.get(Page::step)) {
    case Idle:
        if (!page.on(Page::load_done)) page.watch_ports();
        break;
    case LookAtPaks:
        if (!page.finished(pak_identify_accessories)) break;
        page.next(FindNotes);
        page.print(rom_text::active_controller_is_number.address, page.port()); // "active controller is %d\n"
        break;
    case FindNotes:
        if (!page.finished(pak_find_game_note)) break;
        if (!page.select_port([&](int32_t port) { return page.found(port) == ReplayNote; }))
            page.missing_note(rom_text::no_wdc_paks_inserted_2.address); // "no WDC paks inserted\n"
        page.next(ReadName);
        break;
    case ReadName:
        if (!page.finished(pak_read_note_name)) break;
        page.set(Page::slot, 0);
        page.next(ReadNote);
        break;
    case ReadNote:
        if (!page.finished(pak_transfer_note, 1, 0)) break;
        page.list();
        page.set(Page::slot, 0);
        page.next(Idle);
        break;
    case LoadNote:
        if (!page.finished(pak_transfer_note, 1, 1)) break;
        frame.call(pak_unpack_replay, notes);
        page.next(Idle);
        page.message(Loaded);
        page.next(Idle);
        page.flag(Page::loading, false);
        page.flag(Page::load_done, true);
        break;
    }
}
