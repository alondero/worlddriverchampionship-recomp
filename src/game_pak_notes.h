#pragma once
#include "guest_call.h"
#include "guest_memory.h"

// The Controller Pak page: its state in the menu, the request it shares with
// the timing thread, and the two notes the game stores. Runtime-owned,
// word-swapped RDRAM; game thread; no pointer is retained.
namespace wdc::pak_notes {
using guest::address;

inline constexpr int ports = 4;
inline constexpr int save_slots = 3; // championship drivers in one note

// menu + 0x2E4. One text object is 0x38 bytes, one sprite 0x20.
struct Notes {
    static constexpr int texts = 0x0, text_bytes = 0x38, text_count = 15;
    static constexpr int slot_text = 0, time_text = 3, rank_text = 6, events_text = 9; // one for each save slot
    static constexpr int message_text = 10;                                            // four lines, over the last rows
    static constexpr int heading_text = 12;                                            // two lines
    static constexpr int selection_sprite = 0x348, controller_sprite = 0x368, pak_sprite = 0x388;
    static constexpr int rumble_sprite = 0x3A8, absent_sprite = 0x3C8;
    static constexpr int accessory = 0x3EC;    // s32[4], Accessory
    static constexpr int found = 0x3FC;        // s32[4], Found
    static constexpr int step = 0x40C;         // s32, the operation's next request; 0 starts over
    static constexpr int operation = 0x410;    // s32, Operation
    static constexpr int scanned_port = 0x414; // s32, 0..4
    static constexpr int port = 0x418;         // s32, the port the page shows
    static constexpr int slot_empty = 0x420;   // s32[3]
    static constexpr int slot = 0x42C;         // s32, the selected save slot
    static constexpr int retries = 0x430;      // s32
    static constexpr int file = 0x434;         // s32[4], the note's number on each pak
    static constexpr int status = 0x444;       // s32, the last scan's libultra result
    static constexpr int pak_ready = 0x448;    // u8[4]
    static constexpr int connected = 0x44C;    // u8[4], a controller answers
    static constexpr int pak_ids = 0x450;      // u8[4][32]
    static constexpr int plugged = 0x4D0;      // u8, one bit for each port with an accessory
    static constexpr int waiting = 0x4D1;      // u8, a request is with the other thread
    static constexpr int listed = 0x4D2;       // u8, the texts describe the selected pak
    static constexpr int load_done = 0x4D3;    // u8, also set by a failure
    static constexpr int save_done = 0x4D4;    // u8
    static constexpr int records_only = 0x4D8; // u8, saves no driver
    static constexpr int message = 0x4D9;      // u8, a message is shown
    static constexpr int ghost = 0x4DB;        // u8, the replay page serves Time Attack ghosts
    static constexpr int bytes = 0x4DC;
};
enum Operation : int32_t { LoadGame = 0, SaveGame = 1, LoadReplay = 2, SaveReplay = 3 };
enum Accessory : int32_t { GoodPak = 0, DamagedPak = 1, RumblePak = 2, NoAccessory = 3 };
enum Found : int32_t { GameNote = 0, ReplayNote = 1, NoNote = 3, PakFull = 4, NoPak = 5 };

// The page's messages: the first line's number in the table at 800999F4.
enum Message : int32_t {
    NoData = 1, NoPaks = 2, PakDamaged = 4, NoRoomForGame = 9, NoRoomForReplay = 12, Loaded = 15, Saved = 18,
    Overwrite = 21, Saving = 23, Loading = 24, NoGhost = 25, NoReplay = 26, Repaired = 27
};

// One request at a time goes to the timing thread, which calls the Pak library
// and answers in the same record.
struct Request {
    static constexpr int command = 0x0, status = 0x4, file = 0x8, game_code = 0xC;
    static constexpr int company = 0x10; // u16
    static constexpr int port = 0x14;
    static constexpr int value = 0x18;   // free bytes, notes a pak can hold, or 1 to write
    static constexpr int second = 0x1C;  // notes in use, or the first byte to move
    static constexpr int length = 0x20, name = 0x28, extension = 0x2C;
    static constexpr int buffer = 0x34, note_state = 0x38, answer = 0x3C;
};
enum Command : int32_t {
    Identify = 0, FindNote = 1, FreePages = 2, CountNotes = 3, NoteState = 4, Allocate = 5, Transfer = 6, Rumble = 8
};
inline constexpr gpr request = address(0x800DF980);
inline constexpr gpr request_queue = address(0x800DF940), answer_queue = address(0x800DF958); // one message each
inline constexpr gpr answer_message = address(0x800DF978);
inline constexpr gpr buffer = address(0x800DF9B4); // u32, the request's own buffer field: 0x7000 bytes

inline constexpr int page_bytes = 256;
inline constexpr int game_note_bytes = 11 * page_bytes, replay_note_bytes = 112 * page_bytes;
inline constexpr int race_setup_bytes = 0xA0; // a race configuration, first in a replay note

// The saved game's note.
struct GameNote {
    static constexpr int drivers = 0x0, driver_stride = 0x40;
    static constexpr int records = 0xC0; // SavedTrack[58]
    static constexpr int options = 0xAB8, option_bytes = 0x18;
    static constexpr int unlocks = 0xAD0;
};
struct SavedDriver {
    static constexpr int name = 0x0;            // up to 12 characters and a zero
    static constexpr int points = 0xC;          // s32, career points
    static constexpr int gt1_cups = 0x10, gt2_cups = 0x14; // two bits for each of ten events, the first lowest
    static constexpr int race_seconds = 0x18;   // s32
    static constexpr int gt2_cars = 0x1C, gt1_cars = 0x20; // one bit for each car, the first highest
    static constexpr int restarts = 0x24;       // s32
    static constexpr int events = 0x28;         // s16
    static constexpr int car = 0x2A, paint = 0x2B, rank = 0x2C, team_events = 0x2D, series = 0x2E; // u8
    static constexpr int team_stages = 0x2F;    // u8: team 10's flag, then team 3's stage in the low half
    static constexpr int bytes = 0x30;
};
struct SavedTrack {
    static constexpr int lap_driver = 0x0, race_driver = 0xC, speed_driver = 0x18;
    static constexpr int lap_seconds = 0x24, race_seconds = 0x26;       // s16
    static constexpr int lap_hundredths = 0x28, race_hundredths = 0x29; // u8
    static constexpr int speed = 0x2A;                                  // u8, whole m/s
    static constexpr int bytes = 0x2C;
};
struct Unlocks { // u32 masks, the first item highest
    static constexpr int gt1_cars = 0x0, gt2_cars = 0x4, first_tracks = 0x8, last_tracks = 0xC;
    static constexpr int bytes = 0x10;
};
inline constexpr gpr driver_record = address(0x80099988), track_record = address(0x800999B8);
inline constexpr gpr options = address(0x80099970), unlocks = address(0x800999E4);

inline gpr text(gpr notes, int index) { return ADD32(notes, index * Notes::text_bytes); }
// An s32 the page keeps for each port or slot.
inline gpr entry(gpr notes, int field, int32_t index) { return ADD32(notes, field + uint32_t(index) * 4); }
}
