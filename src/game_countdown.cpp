#include "game_car.h"
#include "game_hud.h"
#include "guest_memory.h"
#include "race_timebase.h"

extern "C" {
void stick_as_dpad(uint8_t*, recomp_context*); // pad: the stick acts as the D-Pad
void input_take_press(uint8_t*, recomp_context*); // pad, buttons: takes a press, 0 when there is none
void chase_camera_turn(uint8_t*, recomp_context*); // chase camera, angle bits: turn around the car
void chase_camera_set_distance(uint8_t*, recomp_context*); // chase camera, distance bits
void chase_camera_set_height(uint8_t*, recomp_context*); // chase camera, height bits
void sound_queue_one_shot(uint8_t*, recomp_context*); // sound: play once
void sprite_sheet_load(uint8_t*, recomp_context*); // sprite: allocate and load its texels
void sprite_end_drawing(uint8_t*, recomp_context*); // sprite: end
void hud_draw_text(uint8_t*, recomp_context*); // sprite, glyphs, x, y: draw
void hud_draw_centered_text(uint8_t*, recomp_context*); // sprite, glyphs, x, y: draw centred
}

// The start of a race, which takes seven seconds. Each player's camera swings
// round the car to its usual place, and the last four seconds show and sound
// "3", "2", "1" and "RACE!", which releases the cars a second before the clock
// runs out. Until then a player may choose the gearbox. Game thread.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;
using wdc::guest::load_float;
using wdc::guest::store_float;

constexpr gpr seconds_left = address(0x80092CC0); // float32, 0 once the start is over
constexpr gpr announced = address(0x80092CC4);    // s32: words already sounded, 0 to 4
constexpr gpr cars_held = address(0x80092CC8);    // s32
constexpr gpr samples = address(0x80092D34);      // s32, for the blinking
constexpr float start_seconds = 7.0f, race_word_seconds = 1.0f;

// What each player's camera moves between, float32[2] each.
constexpr gpr first_distance = address(0x800DF420), first_height = address(0x800DF428), first_turn = address(0x800DF430);
constexpr gpr race_distance = address(0x800DF438), race_height = address(0x800DF440), race_turn = address(0x800DF448);
constexpr float nearer = 0.6f, lower = 0.25f, swing = 3.5342917f; // 202.5 degrees; the side of the grid says which way

// The gearbox a player still chooses, s32[2]. The race setup and the settings
// say the same in their own numbers.
constexpr gpr choices = address(0x800DF450);
enum Choice : int32_t { Chosen = 0, Automatic = 1, Manual = 2 };
constexpr gpr gearbox_setting = address(0x80099978); // s32
constexpr int always_manual = 1, ask = 2;

constexpr gpr setup = address(0x80092360);           // the race setup, src/game_career_object.h
constexpr int slots = 0x48, transmissions = 0x68, mode = 0x84, replay = 0x88;
constexpr int time_attack = 5, target_speed = 7;     // race modes
constexpr gpr human_count = address(0x80080D94), player_cars = address(0x800ABE30); // s32, s32[2]
constexpr int computer_drives = 0xAC8, gearbox_flags = 0x189C; // car fields: s32, u8
constexpr int manual_gearbox = 1;

// Every player has a view and a mirror, two scenes.
constexpr gpr view_count = address(0x8007E574), active_scene = address(0x8007E570), paused = address(wdc::timebase::race_held);
constexpr uint32_t scenes = 0x800ABE40, player_scenes = 0x2830;
constexpr int left = 0, top = 4, width = 8, height = 0xC, is_mirror = 0x7C; // s32 scene fields
constexpr int chase = 0x11C, chase_distance = 0x1AC, chase_height = 0x1B4, chase_turn = 0x218;

constexpr uint32_t pads = wdc::timebase::current_snapshot, pad_bytes = wdc::timebase::record_bytes;
constexpr int right_or_left = 0x5, start_or_a = 0x4010;
constexpr gpr sample_seconds = address(wdc::timebase::sample_seconds);

// The sprite with the words, and its glyph strings.
constexpr gpr words = address(0x80092D10), word_color = address(0x80092D2C);
constexpr gpr yellow = address(0x8007FF60), white = address(0x8007FF40);
constexpr gpr automatic_word = address(0x80092DCC), manual_word = address(0x80092DD4); // "AT", "MT"
constexpr gpr automatic_width = address(0x80092D94);
constexpr gpr display = address(0x8007D75C);         // descriptor; s32 full size at +8 and +C
constexpr gpr x_shift = address(0x8007FE80), y_shift = address(0x8007FE84);
constexpr gpr word_sounds = address(0x80092D38);     // s32[5]: 79 for a number and 7A for "RACE!"; the first is unused

// Each word shows for the first 0.8 seconds of its second, and "RACE!" for all of it.
struct Word { gpr glyphs; float after, before; };
constexpr Word race_word{address(0x80092DC4), 0.0f, race_word_seconds};
constexpr Word numbers[] = {
    {address(0x80092DBC), 1.2f, 2.0f}, {address(0x80092DB4), 2.2f, 3.0f}, {address(0x80092DAC), 3.2f, 4.0f},
};

gpr player_view(int32_t player) { return address(scenes + uint32_t(player) * player_scenes); }
gpr player_car(uint8_t* rdram, int32_t player) { return wdc::car::object(MEM_W(player * 4, player_cars)); }
// Setting the gearbox also tells the setup, for a replay or the next round.
void set_gearbox(uint8_t* rdram, int32_t player, int32_t gearbox) {
    const gpr car = player_car(rdram, player);
    MEM_W(transmissions + player * 4, setup) = gearbox;
    const int flags = MEM_BU(gearbox_flags, car) & ~manual_gearbox;
    MEM_B(gearbox_flags, car) = int8_t(gearbox == Manual ? flags | manual_gearbox : flags);
}
void finish_choice(uint8_t* rdram, int32_t player) {
    const int32_t choice = MEM_W(player * 4, choices);
    if (choice == Chosen) return;
    MEM_W(player * 4, choices) = Chosen;
    set_gearbox(rdram, player, choice);
}

// A replay and the ghost of a time attack keep the gearbox of the setup. A
// single player may have settled it in the options.
void begin_choice(uint8_t* rdram, int32_t player) {
    const gpr car = player_car(rdram, player), choice = ADD32(choices, player * 4);
    if (MEM_W(computer_drives, car) != 0 && MEM_W(mode, setup) != target_speed) {
        set_gearbox(rdram, player, Automatic);
        return;
    }
    if (MEM_W(replay, setup) != 0 || (MEM_W(mode, setup) == time_attack && player == 1)) {
        MEM_W(0, choice) = Chosen;
        set_gearbox(rdram, player, MEM_W(transmissions + player * 4, setup) == Manual ? Manual : Automatic);
    } else if (MEM_W(0, view_count) == 2 && MEM_W(0, gearbox_setting) != ask) {
        MEM_W(0, choice) = Chosen;
        set_gearbox(rdram, player, MEM_W(0, gearbox_setting) == always_manual ? Manual : Automatic);
    } else {
        MEM_W(0, choice) = MEM_BU(gearbox_flags, car) & manual_gearbox ? Manual : Automatic;
    }
}
}

// countdown_begin(): begins the start of a race: loads the words, notes each
// player's usual camera and where it comes from, and begins the choice of the
// gearbox with the one the car has. When a race loads.
extern "C" void countdown_begin(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x40);
    frame.call(sprite_sheet_load, words);
    for (int32_t player = 0; player < int32_t(MEM_W(0, human_count)); ++player) {
        const gpr view = player_view(player);
        const int at = player * 4;
        const float distance = load_float(rdram, view, chase_distance), above = load_float(rdram, view, chase_height);
        store_float(rdram, race_distance, at, distance);
        store_float(rdram, race_height, at, above);
        store_float(rdram, race_turn, at, load_float(rdram, view, chase_turn));
        store_float(rdram, first_distance, at, distance * nearer);
        store_float(rdram, first_height, at, above * lower);
        store_float(rdram, first_turn, at, MEM_W(slots + at, setup) & 1 ? -swing : swing);
        begin_choice(rdram, player);
    }
    store_float(rdram, seconds_left, 0, start_seconds);
    MEM_W(0, cars_held) = 1;
    MEM_W(0, announced) = 0;
}

// countdown_sample(): one input sample of the start. Left and right change
// the gearbox and A or Start settles it; the race settles it otherwise. The
// cameras slow down as they come near, with the square of the time left.
extern "C" void countdown_sample(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x50);
    const auto clock = [&] { return load_float(rdram, seconds_left); };
    if (MEM_W(0, paused) != 0 || clock() == 0.0f) return;
    MEM_W(0, samples) = MEM_W(0, samples) + 1;
    store_float(rdram, seconds_left, 0, clock() - load_float(rdram, sample_seconds));
    if (clock() < 0.0f) store_float(rdram, seconds_left, 0, 0.0f);
    const float part = clock() * (1.0f / start_seconds), apart = part * part;

    for (int32_t view = 0; view < int32_t(MEM_W(0, view_count)); view += 2) {
        const int32_t player = view >> 1;
        const int at = player * 4;
        const gpr camera = ADD32(player_view(player), chase);
        const auto between = [&](gpr first, gpr usual) {
            const float end = load_float(rdram, usual, at);
            return end + (load_float(rdram, first, at) - end) * apart;
        };
        frame.call(chase_camera_set_distance, camera, between(first_distance, race_distance));
        frame.call(chase_camera_set_height, camera, between(first_height, race_height));
        frame.call(chase_camera_turn, camera, between(first_turn, race_turn));

        const auto choice = [&]() -> int32_t { return MEM_W(at, choices); };
        if (choice() != Chosen) {
            const gpr pad = address(pads + uint32_t(player) * pad_bytes);
            if (frame.call(input_take_press, pad, start_or_a) != 0) {
                finish_choice(rdram, player);
            } else {
                frame.call(stick_as_dpad, pad);
                if (frame.call(input_take_press, pad, right_or_left) != 0) MEM_W(at, choices) = Automatic + Manual - choice();
            }
        }
        if (clock() < race_word_seconds) {
            MEM_W(0, cars_held) = 0;
            finish_choice(rdram, player);
        }
    }
}

// countdown_play_sounds(): sounds each word once, while the first scene is drawn.
extern "C" void countdown_play_sounds(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const float clock = load_float(rdram, seconds_left);
    if (clock == 0.0f || MEM_W(0, active_scene) != player_view(0)) return;
    for (int seconds = 1; seconds <= 4; ++seconds) {
        if (!(clock < float(seconds))) continue;
        const int32_t word = 5 - seconds;
        if (word == MEM_W(0, announced)) return;
        frame.call(sound_queue_one_shot, int(MEM_BU(word * 4 + 3, word_sounds)));
        MEM_W(0, announced) = word;
        return;
    }
}

// countdown_draw(): draws the word in the middle of the active scene, and
// a quarter of its height lower "AT MT" with the chosen one blinking yellow.
// Where the port fills the window with an H-RES picture, it keeps the normal
// layout, which has no Y shift.
extern "C" void countdown_draw(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    const auto get = [&](gpr global) -> int32_t { return MEM_W(0, global); };
    const float clock = load_float(rdram, seconds_left);
    if (clock == 0.0f || MEM_W(is_mirror, get(active_scene)) != 0) return;
    if (int32_t(MEM_W(8, get(display))) > 512) MEM_W(0, x_shift) = 1;
    if (int32_t(MEM_W(0xC, get(display))) > 256) MEM_W(0, y_shift) = !wdc::hud::native_layout(rdram);
    const auto middle = [&](int start, int size, gpr shift) {
        const gpr scene = get(active_scene);
        const int32_t half = int32_t(MEM_W(size, scene)) >> 1;
        return int32_t(uint32_t(MEM_W(start, scene)) + uint32_t(half)) >> (get(shift) & 31);
    };
    const int32_t x = middle(left, width, x_shift);
    int32_t y = middle(top, height, y_shift) - 9;

    const auto draw_word = [&](const Word& word) { frame.call(hud_draw_centered_text, words, word.glyphs, x, y); };
    if (clock < race_word.before) draw_word(race_word);
    for (const Word& word : numbers)
        if (word.after <= clock && clock < word.before) draw_word(word);

    const gpr scene = get(active_scene);
    const int32_t player = (int32_t(scene) - int32_t(scenes)) / int32_t(player_scenes);
    const gpr choice = ADD32(choices, player * 4);
    if (get(choice) != Chosen) {
        y += int32_t(MEM_W(height, scene)) >> ((get(y_shift) + 2) & 31);
        const bool lit = (get(samples) & 3) != 0;
        const auto color = [&](int32_t gearbox) {
            MEM_W(0, word_color) = get(choice) == gearbox && lit ? yellow : white;
        };
        color(Automatic);
        frame.call(hud_draw_text, words, automatic_word, x - get(automatic_width), y);
        color(Manual);
        frame.call(hud_draw_text, words, manual_word, x, y);
    }
    MEM_W(0, word_color) = white;
    frame.call(sprite_end_drawing);
}
