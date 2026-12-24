#pragma once
#include "game_pak_notes.h"

// The order of the Controller Pak page's requests, and the rest of its state.
// src/game_pak_open.cpp, src/game_pak_operations.cpp and
// src/game_pak_buttons.cpp share it. Runtime-owned, word-swapped RDRAM; game
// thread; no pointer is retained.
namespace wdc::pak_notes {

// The values of Notes::step.
enum NextStep : int32_t {
    LookAtPaks = 0, FindNotes = 1, CheckPages = 2, CheckNotes = 3, ReadName = 4, AllocateNote = 5,
    ReadNote = 6, WriteNote = 7, LoadNote = 10, Idle = 11
};

struct Page : Notes {
    static constexpr int palette = 0x3E8;  // u32, RAM address of the controller images' palette
    static constexpr int loading = 0x4D5;  // u8, the whole note is being read
    static constexpr int saving = 0x4D6;   // u8, the note is being written
    static constexpr int starting = 0x4D7; // u8, the menus open: load the records and settings, no driver
    static constexpr int asking = 0x4DA;   // u8, "Overwrite data?" is shown
};

struct NotesView {
    uint8_t* rdram;
    const guest::Frame& frame;
    gpr notes;

    int32_t get(int field) const { return MEM_W(field, notes); }
    void set(int field, int32_t value) const { MEM_W(field, notes) = value; }
    bool on(int field) const { return MEM_BU(field, notes) != 0; }
    void flag(int field, bool value) const { MEM_B(field, notes) = value; }
    void next(NextStep step) const { set(Notes::step, step); }

    // The operations keep the port from 0 to 3, except while they look for one.
    int32_t port() const { return get(Notes::port); }
    int32_t accessory(int32_t port) const { return item(Notes::accessory, port); }
    int32_t found(int32_t port) const { return item(Notes::found, port); }
    bool holds_pak(int32_t port) const { return accessory(port) == GoodPak || accessory(port) == DamagedPak; }
    bool slot_empty(int32_t slot) const { return item(Notes::slot_empty, slot) != 0; }

private:
    int32_t item(int field, int32_t index) const {
        const gpr at = entry(notes, field, index);
        wdc_require_guest_range(at, 4, 4);
        return MEM_W(0, at);
    }
};

inline gpr notes_object(gpr notes) {
    wdc_require_guest_range(notes, Notes::bytes, 4);
    return notes;
}
}
