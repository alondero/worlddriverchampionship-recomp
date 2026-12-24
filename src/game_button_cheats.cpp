#include "game_car.h"
#include "guest_memory.h"

extern "C" {
void func_80001D4C(uint8_t*, recomp_context*); // callback: whether the frame loop calls it
void func_80012178(uint8_t*, recomp_context*); // camera, vector: place relative to the car
void func_800122D4(uint8_t*, recomp_context*); // camera, float32 bits: distance
void func_80012324(uint8_t*, recomp_context*); // camera, float32 bits: height
void func_80031674(uint8_t*, recomp_context*); // car: rebuild its palettes
void func_800692B0(uint8_t*, recomp_context*); // career: unlock the GT1 cars
void func_80069344(uint8_t*, recomp_context*); // career: unlock the GT2 cars
void func_800693D8(uint8_t*, recomp_context*); // career: unlock the GT1 events
void func_80069434(uint8_t*, recomp_context*); // career: unlock the GT2 events
void func_80069490(uint8_t*, recomp_context*); // career: unlock the tracks
void func_800694F0(uint8_t*, recomp_context*); // career: unlock the Falcon Interceptor
void func_80069540(uint8_t*, recomp_context*); // career: unlock the Falcon Challenger
void func_80069590(uint8_t*, recomp_context*); // career: infinite restarts on or off
void func_800695DC(uint8_t*, recomp_context*); // career: mirrored championship on or off
void func_80069610(uint8_t*, recomp_context*); // career: championship race select on or off
void func_80069644(uint8_t*, recomp_context*); // career: open the ending
void func_80069674(uint8_t*, recomp_context*); // prints a line; the cheat it names is gone
}

// The original button codes. func_80002E7C watches a controller and calls the
// entry of the code it completes, with the record, its button history and the
// sequence; no entry uses them. Codes and effects are listed in
// docs/research/original-button-cheats.md. Game thread; fixed USA addresses.
// The port's own switches for the same effects are in src/game_cheats.h.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;

constexpr gpr career = address(0x80097D00);

// Controller record: button changes, newest first, in a ring.
constexpr int buttons = 0x02;      // u16, the low half of the actions
constexpr int history = 0x2C, history_length = 32; // u16[32]
constexpr int newest = 0x6C;       // s32, index in the history
constexpr int record_bytes = 0x7C;

// The codes: pairs of an entry and its sequence, ended by a null sequence. A
// sequence is u16, newest first with the releases in between, ended by FFFF.
constexpr uint32_t codes = 0x8007DC48;
constexpr int code_bytes = 8, code_entry = 0, code_sequence = 4;
constexpr int sequence_end = 0xFFFF;

constexpr gpr car_count = address(0x80080D90); // s32
// Views in pairs, a player's own and its mirror.
constexpr uint32_t views = 0x800ABE40, view_pair_bytes = 0x2830;
constexpr gpr view_count = address(0x8007E574); // s32, mirrors included
constexpr int chase_camera = 0x11C, camera_mode = 0x1400;
constexpr int trackside = 2; // camera_mode
constexpr uint32_t race_callback = 0x8000C560;

constexpr gpr unread_switch = address(0x8007D7FC); // u32 flags from here
constexpr gpr cars_visible = address(0x8007D808), clear_scene = address(0x8007D824);
constexpr gpr small_cars = address(0x8007E8D0), black_cars = address(0x8007DF7C), red_skids = address(0x8007DC20);
constexpr gpr material_threshold = address(0x8007E930); // s32, distance levels drawn with the usual materials
constexpr gpr blur_alpha = address(0x8007E0AC);         // u32

// The track's tire mark colors: eight rows of 16 strengths, RGBA.
constexpr uint32_t skid_colors = 0x800821C0;
constexpr int skid_rows = 8, skid_strengths = 16;
constexpr uint32_t dark_red = 0x8000001F;

bool toggle(uint8_t* rdram, gpr flag) {
    const bool on = MEM_W(0, flag) == 0;
    MEM_W(0, flag) = on;
    return on;
}
void change_career(uint8_t* rdram, recomp_context* ctx, recomp_func_t* change) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(change, career);
}
gpr view_pair(int32_t player) { return address(views + uint32_t(player) * view_pair_bytes); }
}

// USA func_80002950(): unlocks the GT1 cars.
extern "C" void func_80002950(uint8_t* rdram, recomp_context* ctx) {
    change_career(rdram, ctx, func_800692B0);
}

// USA func_80002978(): unlocks the GT2 cars.
extern "C" void func_80002978(uint8_t* rdram, recomp_context* ctx) {
    change_career(rdram, ctx, func_80069344);
}

// USA func_800029A0(): unlocks the GT1 events.
extern "C" void func_800029A0(uint8_t* rdram, recomp_context* ctx) {
    change_career(rdram, ctx, func_800693D8);
}

// USA func_800029C8(): unlocks the GT2 events.
extern "C" void func_800029C8(uint8_t* rdram, recomp_context* ctx) {
    change_career(rdram, ctx, func_80069434);
}

// USA func_800029F0(): unlocks the tracks.
extern "C" void func_800029F0(uint8_t* rdram, recomp_context* ctx) {
    change_career(rdram, ctx, func_80069490);
}

// USA func_80002A18(): infinite restarts, on or off.
extern "C" void func_80002A18(uint8_t* rdram, recomp_context* ctx) {
    change_career(rdram, ctx, func_80069590);
}

// USA func_80002A40(): choice of the championship race, on or off.
extern "C" void func_80002A40(uint8_t* rdram, recomp_context* ctx) {
    change_career(rdram, ctx, func_80069610);
}

// USA func_80002A68(): opens the ending.
extern "C" void func_80002A68(uint8_t* rdram, recomp_context* ctx) {
    change_career(rdram, ctx, func_80069644);
}

// USA func_80002A90(): unlocks the Falcon Interceptor.
extern "C" void func_80002A90(uint8_t* rdram, recomp_context* ctx) {
    change_career(rdram, ctx, func_800694F0);
}

// USA func_80002AB8(): unlocks the Falcon Challenger.
extern "C" void func_80002AB8(uint8_t* rdram, recomp_context* ctx) {
    change_career(rdram, ctx, func_80069540);
}

// USA func_80002AE0(): mirrored championship tracks, on or off.
extern "C" void func_80002AE0(uint8_t* rdram, recomp_context* ctx) {
    change_career(rdram, ctx, func_800695DC);
}

// USA func_80002B08(): "cheat disable team specials", which only prints that.
extern "C" void func_80002B08(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80069674);
}

// USA func_80002B30(): flips a switch that starts out on. func_80024D38 turns it
// into the word at 8007D77C, which nothing is known to read.
extern "C" void func_80002B30(uint8_t* rdram, recomp_context*) {
    toggle(rdram, unread_switch);
}

// USA func_80002B50(): moves each player's camera above the car, until the
// camera is changed again.
extern "C" void func_80002B50(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr above = address(0x8007DAD4); // float32 x, y, z: 0, 0, 4
    const Frame frame(rdram, ctx, 0x58);
    const gpr offset = frame.local(0x48);
    for (int32_t player = 0; player * 2 < MEM_W(0, view_count); ++player) {
        const gpr camera = ADD32(view_pair(player), chase_camera);
        frame.call(func_800122D4, camera, 13.0f);
        frame.call(func_80012324, camera, 11.0f);
        wdc::guest::copy_words(rdram, offset, above, 12);
        frame.call(func_80012178, camera, offset);
    }
}

// USA func_80002C2C(): during a race, shows each player from the cameras beside
// the track.
extern "C" void func_80002C2C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    if (int32_t(frame.call(func_80001D4C, address(race_callback))) == 0) return;
    if (MEM_W(0, view_count) <= 0) return;
    uint32_t view = views;
    do {
        MEM_W(camera_mode, address(view)) = trackside;
        view += view_pair_bytes;
    } while (view < views + uint32_t(MEM_W(0, view_count)) * (view_pair_bytes / 2));
}

// USA func_80002CA0(): clears the scene before the HUD is drawn, on or off.
extern "C" void func_80002CA0(uint8_t* rdram, recomp_context*) {
    toggle(rdram, clear_scene);
}

// USA func_80002CC0(): black cars on or off, for the cars already loaded too.
extern "C" void func_80002CC0(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    toggle(rdram, black_cars);
    for (int32_t i = 0; i < MEM_W(0, car_count); ++i) frame.call(func_80031674, wdc::car::object(i));
}

// USA func_80002D44(): invisible cars, on or off.
extern "C" void func_80002D44(uint8_t* rdram, recomp_context*) {
    toggle(rdram, cars_visible);
}

// USA func_80002D64(): the "retro" track: distance levels 0 to 7 use their own
// materials or the set of the levels beyond them.
extern "C" void func_80002D64(uint8_t* rdram, recomp_context*) {
    MEM_W(0, material_threshold) = MEM_W(0, material_threshold) != 0 ? 0 : 8;
}

// USA func_80002D94(): small cars, on or off.
extern "C" void func_80002D94(uint8_t* rdram, recomp_context*) {
    toggle(rdram, small_cars);
}

// USA func_80002DB4(): how much of the last picture stays in the next one. Fades
// use the same word, so a code entered during one does not simply alternate.
extern "C" void func_80002DB4(uint8_t* rdram, recomp_context*) {
    MEM_W(0, blur_alpha) = MEM_W(0, blur_alpha) ^ 0xA0;
}

// USA func_80002DD4(): red tire marks and smoke, on or off. Turning them on
// overwrites the loaded track's mark colors, which turning them off leaves.
extern "C" void func_80002DD4(uint8_t* rdram, recomp_context*) {
    if (!toggle(rdram, red_skids)) return;
    for (int i = 0; i < skid_rows * skid_strengths; ++i)
        MEM_W(0, address(skid_colors + i * 4)) = dark_red | uint32_t(i % skid_strengths) << 4; // more opaque with strength
}

// USA func_80002E7C(record): notes a change of the buttons and calls the entry of
// every code that the latest changes complete, first to last.
extern "C" void func_80002E7C(uint8_t* rdram, recomp_context* ctx) {
    const gpr record = ctx->r4;
    wdc_require_guest_range(record, record_bytes, 4);
    const gpr changes = ADD32(record, history);
    const auto change = [&](int32_t index) { return MEM_HU(index * 2, changes); };
    const Frame frame(rdram, ctx, 0x28);
    const uint16_t held = MEM_HU(buttons, record);
    const int32_t last = MEM_W(newest, record);
    wdc_require_guest_index(last, history_length);
    if (held == change(last)) return;
    const int32_t next = (last - 1) & (history_length - 1);
    MEM_W(newest, record) = next;
    MEM_H(next * 2, changes) = held;

    const auto entered = [&](gpr sequence) {
        int32_t at = MEM_W(newest, record);
        for (; MEM_HU(0, sequence) != sequence_end; sequence = ADD32(sequence, 2)) {
            if (MEM_HU(0, sequence) != change(at)) return false;
            at = (at + 1) & (history_length - 1);
        }
        return true;
    };
    for (gpr code = address(codes); MEM_W(code_sequence, code) != 0; code = ADD32(code, code_bytes)) {
        const gpr sequence = MEM_W(code_sequence, code);
        if (entered(sequence)) frame.call(LOOKUP_FUNC(MEM_W(code_entry, code)), record, changes, sequence);
    }
}
