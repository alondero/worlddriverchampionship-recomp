#include "game_car.h"
#include "guest_memory.h"
#include "guest_entries.h"
#include "guest_globals.h"
#include "guest_layouts.h"

extern "C" {
void frame_callback_is_set(uint8_t*, recomp_context*); // callback: whether the frame loop calls it
void chase_camera_set_offset_vector(uint8_t*, recomp_context*); // camera, vector: place relative to the car
void chase_camera_set_distance(uint8_t*, recomp_context*); // camera, float32 bits: distance
void chase_camera_set_height(uint8_t*, recomp_context*); // camera, float32 bits: height
void car_build_palettes(uint8_t*, recomp_context*); // car: rebuild its palettes
void career_code_gt1_cars(uint8_t*, recomp_context*); // career: unlock the GT1 cars
void career_code_gt2_cars(uint8_t*, recomp_context*); // career: unlock the GT2 cars
void career_code_gt1_events(uint8_t*, recomp_context*); // career: unlock the GT1 events
void career_code_gt2_events(uint8_t*, recomp_context*); // career: unlock the GT2 events
void career_code_all_tracks(uint8_t*, recomp_context*); // career: unlock the tracks
void career_code_falcon_interceptor(uint8_t*, recomp_context*); // career: unlock the Falcon Interceptor
void career_code_falcon_challenger(uint8_t*, recomp_context*); // career: unlock the Falcon Challenger
void career_code_infinite_restarts(uint8_t*, recomp_context*); // career: infinite restarts on or off
void career_code_mirrored_championship(uint8_t*, recomp_context*); // career: mirrored championship on or off
void career_code_race_select(uint8_t*, recomp_context*); // career: championship race select on or off
void career_code_win_sequences(uint8_t*, recomp_context*); // career: open the ending
void career_code_prints_only(uint8_t*, recomp_context*); // prints a line; the cheat it names is gone
}

// The original button codes. button_codes_match watches a controller and calls the
// entry of the code it completes, with the record, its button history and the
// sequence; no entry uses them. Codes and effects are listed in
// docs/research/original-button-cheats.md. Game thread; fixed USA addresses.
// The port's own switches for the same effects are in src/game_cheats.h.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;
using layout::Scene, layout::Vec3;

// Controller record: button changes, newest first, in a ring.
constexpr int buttons = 0x02;      // u16, the low half of the actions
constexpr int history = 0x2C, history_length = 32; // u16[32]
constexpr int newest = 0x6C;       // s32, index in the history
constexpr int record_bytes = 0x7C;

// The codes: pairs of an entry and its sequence, ended by a null sequence. A
// sequence is u16, newest first with the releases in between, ended by FFFF.
constexpr int code_bytes = 8, code_entry = 0, code_sequence = 4;
constexpr int sequence_end = 0xFFFF;

// Views in pairs, a player's own and its mirror.
constexpr uint32_t view_pair_bytes = 2 * Scene::bytes;
constexpr uint32_t race_callback = entry::race_run_frame;

// The track's tire mark colors: eight rows of 16 strengths, RGBA.
constexpr int skid_rows = 8, skid_strengths = 16;
constexpr uint32_t dark_red = 0x8000001F; // RGBA, not an address

bool toggle(uint8_t* rdram, gpr flag) {
    const bool on = AT_W(flag) == 0;
    AT_W(flag) = on;
    return on;
}
void change_career(uint8_t* rdram, recomp_context* ctx, recomp_func_t* change) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(change, globals::career);
}
gpr view_pair(int32_t player) { return address(globals::scenes.address + uint32_t(player) * view_pair_bytes); }
}

// button_code_gt1_cars(): unlocks the GT1 cars.
extern "C" void button_code_gt1_cars(uint8_t* rdram, recomp_context* ctx) {
    change_career(rdram, ctx, career_code_gt1_cars);
}

// button_code_gt2_cars(): unlocks the GT2 cars.
extern "C" void button_code_gt2_cars(uint8_t* rdram, recomp_context* ctx) {
    change_career(rdram, ctx, career_code_gt2_cars);
}

// button_code_gt1_events(): unlocks the GT1 events.
extern "C" void button_code_gt1_events(uint8_t* rdram, recomp_context* ctx) {
    change_career(rdram, ctx, career_code_gt1_events);
}

// button_code_gt2_events(): unlocks the GT2 events.
extern "C" void button_code_gt2_events(uint8_t* rdram, recomp_context* ctx) {
    change_career(rdram, ctx, career_code_gt2_events);
}

// button_code_tracks(): unlocks the tracks.
extern "C" void button_code_tracks(uint8_t* rdram, recomp_context* ctx) {
    change_career(rdram, ctx, career_code_all_tracks);
}

// button_code_infinite_restarts(): infinite restarts, on or off.
extern "C" void button_code_infinite_restarts(uint8_t* rdram, recomp_context* ctx) {
    change_career(rdram, ctx, career_code_infinite_restarts);
}

// button_code_championship_race_select(): choice of the championship race, on or off.
extern "C" void button_code_championship_race_select(uint8_t* rdram, recomp_context* ctx) {
    change_career(rdram, ctx, career_code_race_select);
}

// button_code_ending(): opens the ending.
extern "C" void button_code_ending(uint8_t* rdram, recomp_context* ctx) {
    change_career(rdram, ctx, career_code_win_sequences);
}

// button_code_falcon_interceptor(): unlocks the Falcon Interceptor.
extern "C" void button_code_falcon_interceptor(uint8_t* rdram, recomp_context* ctx) {
    change_career(rdram, ctx, career_code_falcon_interceptor);
}

// button_code_falcon_challenger(): unlocks the Falcon Challenger.
extern "C" void button_code_falcon_challenger(uint8_t* rdram, recomp_context* ctx) {
    change_career(rdram, ctx, career_code_falcon_challenger);
}

// button_code_mirrored_championship(): mirrored championship tracks, on or off.
extern "C" void button_code_mirrored_championship(uint8_t* rdram, recomp_context* ctx) {
    change_career(rdram, ctx, career_code_mirrored_championship);
}

// button_code_team_specials(): "cheat disable team specials", which only prints that.
extern "C" void button_code_team_specials(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(career_code_prints_only);
}

// button_code_switch_without_known_effect(): flips a switch that starts out on. frame_begin_list turns it
// into the word at frame_filter, which nothing is known to read.
extern "C" void button_code_switch_without_known_effect(uint8_t* rdram, recomp_context*) {
    toggle(rdram, globals::frame_filter_switch);
}

// button_code_camera_above_car(): moves each player's camera above the car, until the
// camera is changed again.
extern "C" void button_code_camera_above_car(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x58);
    const gpr offset = frame.local(0x48);
    for (int32_t player = 0; player * 2 < globals::scene_count(rdram); ++player) {
        const gpr camera = ADD32(view_pair(player), Scene::chase_camera);
        frame.call(chase_camera_set_distance, camera, 13.0f);
        frame.call(chase_camera_set_height, camera, 11.0f);
        wdc::guest::copy_words(rdram, offset, globals::cheat_view_above, Vec3::bytes);
        frame.call(chase_camera_set_offset_vector, camera, offset);
    }
}

// button_code_trackside_cameras(): during a race, shows each player from the cameras beside
// the track.
extern "C" void button_code_trackside_cameras(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    if (int32_t(frame.call(frame_callback_is_set, address(race_callback))) == 0) return;
    if (globals::scene_count(rdram) <= 0) return;
    uint32_t view = globals::scenes.address;
    do {
        MEM_W(Scene::camera_mode, address(view)) = layout::trackside;
        view += view_pair_bytes;
    } while (view < globals::scenes.address + uint32_t(globals::scene_count(rdram)) * (view_pair_bytes / 2));
}

// button_code_clear_scene(): clears the scene before the HUD is drawn, on or off.
extern "C" void button_code_clear_scene(uint8_t* rdram, recomp_context*) {
    toggle(rdram, globals::clear_scene);
}

// button_code_black_cars(): black cars on or off, for the cars already loaded too.
extern "C" void button_code_black_cars(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    toggle(rdram, globals::black_cars);
    for (int32_t i = 0; i < globals::race_car_count(rdram); ++i) frame.call(car_build_palettes, wdc::car::object(i));
}

// button_code_invisible_cars(): invisible cars, on or off.
extern "C" void button_code_invisible_cars(uint8_t* rdram, recomp_context*) {
    toggle(rdram, globals::draw_cars);
}

// button_code_retro_track(): the "retro" track: distance levels 0 to 7 use their own
// materials or the set of the levels beyond them.
extern "C" void button_code_retro_track(uint8_t* rdram, recomp_context*) {
    globals::track_material_threshold(rdram) = globals::track_material_threshold(rdram) != 0 ? 0 : 8;
}

// button_code_small_cars(): small cars, on or off.
extern "C" void button_code_small_cars(uint8_t* rdram, recomp_context*) {
    toggle(rdram, globals::small_cars);
}

// button_code_super_blur(): how much of the last picture stays in the next one. Fades
// use the same word, so a code entered during one does not simply alternate.
extern "C" void button_code_super_blur(uint8_t* rdram, recomp_context*) {
    globals::picture_blur(rdram) = globals::picture_blur(rdram) ^ 0xA0;
}

// button_code_red_tire_marks(): red tire marks and smoke, on or off. Turning them on
// overwrites the loaded track's mark colors, which turning them off leaves.
extern "C" void button_code_red_tire_marks(uint8_t* rdram, recomp_context*) {
    if (!toggle(rdram, globals::red_skid_marks)) return;
    for (int i = 0; i < skid_rows * skid_strengths; ++i)
        AT_W(address(globals::skid_marks.address + i * 4)) = dark_red | uint32_t(i % skid_strengths) << 4; // more opaque with strength
}

// button_codes_match(record): notes a change of the buttons and calls the entry of
// every code that the latest changes complete, first to last.
extern "C" void button_codes_match(uint8_t* rdram, recomp_context* ctx) {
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
        for (; AT_HU(sequence) != sequence_end; sequence = ADD32(sequence, 2)) {
            if (AT_HU(sequence) != change(at)) return false;
            at = (at + 1) & (history_length - 1);
        }
        return true;
    };
    for (gpr code = globals::button_codes; MEM_W(code_sequence, code) != 0; code = ADD32(code, code_bytes)) {
        const gpr sequence = MEM_W(code_sequence, code);
        if (entered(sequence)) frame.call(LOOKUP_FUNC(MEM_W(code_entry, code)), record, changes, sequence);
    }
}
