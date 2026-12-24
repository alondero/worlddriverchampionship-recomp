#include "game_pak_steps.h"

extern "C" {
void func_80061E90(uint8_t*, recomp_context*); // notes: look which controllers are connected
void func_80061F5C(uint8_t*, recomp_context*); // notes: look which ports have an accessory
void func_80062060(uint8_t*, recomp_context*); // notes: identify what is in each controller, 1 when done
void func_800622CC(uint8_t*, recomp_context*); // notes: mark paks without a free note, 1 when done
void func_80062420(uint8_t*, recomp_context*); // notes: mark paks without enough free pages, 1 when done
void func_800625C8(uint8_t*, recomp_context*); // notes: find the game's note on each pak, 1 when done
void func_8006286C(uint8_t*, recomp_context*); // notes: read the note's name, 1 when done
void func_80062AD8(uint8_t*, recomp_context*); // notes: make the note, 1 when done
void func_80062CD0(uint8_t*, recomp_context*); // notes, read, whole: move the note, 1 when done
void func_80063654(uint8_t*, recomp_context*); // notes: set the page's texts
void func_80064044(uint8_t*, recomp_context*); // notes: unpack the track records
void func_80064274(uint8_t*, recomp_context*); // notes: unpack the cars and tracks on offer; loading has ended
void func_800643DC(uint8_t*, recomp_context*); // : unpack the options
void func_80064424(uint8_t*, recomp_context*); // notes: continue the selected driver's career
void func_80064D38(uint8_t*, recomp_context*); // notes: unpack a replay as the last race
void func_80064DE8(uint8_t*, recomp_context*); // notes, message: set it
void func_8006F63C(uint8_t*, recomp_context*); // format, ...: debug print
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
    void message(int32_t number) const { frame.call(func_80064DE8, notes, number); }
    void list() const { frame.call(func_80063654, notes); }
    template <typename... Args>
    void print(uint32_t format, Args... args) const { frame.call(func_8006F63C, address(format), args...); }

    void watch_ports() const {
        frame.call(func_80061F5C, notes);
        frame.call(func_80061E90, notes);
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
        if (!finished(func_80062060)) break;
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
        if (finished(func_800622CC)) next(CheckPages);
        break;
    case CheckPages:
        if (finished(func_80062420)) next(FindNotes);
        break;
    case FindNotes:
        if (!finished(func_800625C8)) break;
        if (found(port()) != note) {
            next(Idle);
            list();
        }
        next(ReadName);
        break;
    case ReadName:
        if (finished(func_8006286C)) next(ReadNote);
        break;
    case ReadNote:
        if (!finished(func_80062CD0, 1, 0)) break;
        list();
        next(Idle);
        break;
    case AllocateNote:
        if (finished(func_80062AD8)) next(WriteNote);
        break;
    case WriteNote:
        if (!finished(func_80062CD0, 0, 1)) break;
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

// USA func_80060B84(notes, records only): a step of saving the game, or only
// the track records and settings.
extern "C" void func_80060B84(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = notes_object(ctx->r4);
    const int32_t records_only = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    const Operator page{{rdram, frame, notes}};
    MEM_B(Page::records_only, notes) = records_only;
    page.set(Page::operation, SaveGame);
    page.save(GameNote, 0x800A03EC, 0x800A0404); // "no freaking paks!!!!\n", "active cont %d\n"
}

// USA func_800610CC(notes, ghost): a step of saving a replay note: the ghost on
// the ghost page, or else the last race.
extern "C" void func_800610CC(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = notes_object(ctx->r4);
    const int32_t ghost = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    const Operator page{{rdram, frame, notes}};
    MEM_B(Page::ghost, notes) = ghost;
    page.set(Page::operation, SaveReplay);
    page.save(ReplayNote, 0x800A042C, 0x800A0444); // "no freaking paks!!!!\n", "active cont %d\n"
}

// USA func_80060E0C(notes, starting): a step of loading the game. When the
// menus open (`starting`), it loads what the note's drivers share without
// asking. Otherwise it lists the drivers and selects the first one.
extern "C" void func_80060E0C(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = notes_object(ctx->r4);
    const int32_t starting = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    const Operator page{{rdram, frame, notes}};
    const auto unpack_shared = [&] {
        frame.call(func_80064044, notes);
        frame.call(func_800643DC);
        frame.call(func_80064274, notes);
    };
    page.set(Page::operation, LoadGame);
    MEM_B(Page::starting, notes) = starting;
    switch (page.get(Page::step)) {
    case Idle:
        if (!page.on(Page::load_done)) page.watch_ports();
        break;
    case LookAtPaks:
        if (page.finished(func_80062060)) page.next(FindNotes);
        break;
    case FindNotes:
        if (!page.finished(func_800625C8)) break;
        if (!page.select_port([&](int32_t port) { return page.found(port) == GameNote; }))
            page.missing_note(0x800A0414); // "no WDC paks inserted\n"
        page.next(ReadName);
        break;
    case ReadName:
        if (!page.finished(func_8006286C)) break;
        page.set(Page::slot, 0);
        page.next(ReadNote);
        break;
    case ReadNote:
        if (page.on(Page::starting)) {
            if (!page.finished(func_80062CD0, 1, 1)) break;
            unpack_shared();
            page.flag(Page::listed, true);
            page.next(Idle);
            page.flag(Page::starting, false);
        } else {
            if (!page.finished(func_80062CD0, 1, 0)) break;
            page.list();
            int32_t slot = 0;
            while (slot < save_slots && page.slot_empty(slot)) ++slot;
            page.set(Page::slot, slot < save_slots ? slot : 0);
            page.next(Idle);
        }
        break;
    case LoadNote:
        if (!page.finished(func_80062CD0, 1, 1)) break;
        unpack_shared();
        frame.call(func_80064424, notes);
        page.next(Idle);
        page.message(Loaded);
        page.flag(Page::loading, false);
        page.flag(Page::load_done, true);
        break;
    }
}

// USA func_8006135C(notes, ghost): a step of loading a replay note, for the
// ghost page or the replay page.
extern "C" void func_8006135C(uint8_t* rdram, recomp_context* ctx) {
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
        if (!page.finished(func_80062060)) break;
        page.next(FindNotes);
        page.print(0x800A0454, page.port()); // "active controller is %d\n"
        break;
    case FindNotes:
        if (!page.finished(func_800625C8)) break;
        if (!page.select_port([&](int32_t port) { return page.found(port) == ReplayNote; }))
            page.missing_note(0x800A0470); // "no WDC paks inserted\n"
        page.next(ReadName);
        break;
    case ReadName:
        if (!page.finished(func_8006286C)) break;
        page.set(Page::slot, 0);
        page.next(ReadNote);
        break;
    case ReadNote:
        if (!page.finished(func_80062CD0, 1, 0)) break;
        page.list();
        page.set(Page::slot, 0);
        page.next(Idle);
        break;
    case LoadNote:
        if (!page.finished(func_80062CD0, 1, 1)) break;
        frame.call(func_80064D38, notes);
        page.next(Idle);
        page.message(Loaded);
        page.next(Idle);
        page.flag(Page::loading, false);
        page.flag(Page::load_done, true);
        break;
    }
}
