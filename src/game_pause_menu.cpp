#include "game_menu.h"
#include "race_timebase.h"

extern "C" {
void input_hide_held_actions(uint8_t*, recomp_context*); // pad, buttons: consume
void stick_as_dpad(uint8_t*, recomp_context*); // pad: read the stick as buttons
void input_take_press(uint8_t*, recomp_context*); // pad, buttons: pressed now
void race_exit_scene(uint8_t*, recomp_context*); // scene function: set the next one
void race_leave(uint8_t*, recomp_context*); // leaves the scene
void sound_effect_play(uint8_t*, recomp_context*); // channel, sample, volume, pitch: play
void pause_or_resume_race(uint8_t*, recomp_context*); // player: pauses or resumes
void pause_menu_set_texts(uint8_t*, recomp_context*); // sets the texts
void pause_ask_before_leaving(uint8_t*, recomp_context*); // asks to confirm leaving
void pause_menu_change_setting(uint8_t*, recomp_context*); // down: changes the selected setting
void text_set_game(uint8_t*, recomp_context*); // text, slot, string: set
void career_leave_time_attack(uint8_t*, recomp_context*); // career: leaves a time attack
void career_leave_arcade_race(uint8_t*, recomp_context*); // career: leaves an arcade race
void career_leave_versus_race(uint8_t*, recomp_context*); // career: leaves a versus race
void career_retire_from_event(uint8_t*, recomp_context*); // career: retires
void career_set_restarts(uint8_t*, recomp_context*); // career, credits: set
void sdk_sprintf(uint8_t*, recomp_context*); // out, format, value: sprintf
}

// The race's pause menu, on the game thread: pause_menu_set_texts() sets its texts
// and pause_menu_handle_input() handles the players' pads. Lines 0 to 5 are resume,
// restart, the volumes, the resolution and leaving; 6 to 9 are the values
// beside lines 1 to 4; 10 and 11 answer the question before leaving.
namespace {
using namespace wdc::menu;

constexpr gpr texts = address(0x800DE630), selected = address(0x800DE940);
constexpr gpr confirming = address(0x800DE994);   // u8
constexpr gpr z_pressed = address(0x800DE995);    // u8
constexpr gpr line_count = address(0x800DE998);
constexpr gpr volumes = address(0x80099970);      // s32 music, s32 sound
constexpr gpr double_height = address(0x80099C60);
constexpr gpr kind = address(0x800923E4), replay = address(0x800923E8), players = address(0x80080D94);
constexpr gpr only_player = address(0x80092C58), results_page = address(0x80092CB0);
constexpr gpr paused = address(wdc::timebase::race_held);
constexpr gpr finish_place = address(0x8007E130); // results[0] + 0x80
constexpr gpr race_loader = address(0x800369E0), menu_loader = address(0x8004E8BC);
constexpr uint32_t pads = wdc::timebase::current_snapshot;
constexpr int pad_bytes = wdc::timebase::record_bytes, text_count = 14, first_value = 6, first_answer = 10;
constexpr int restart = 1, leave = 5;
constexpr int accept = 0x10, start = 0x4000;
constexpr int next_sound = 0x3E, leave_sound = 0x3D, refused_sound = 0x3F;
constexpr Color gold{0xFF, 0x9C, 0x19}, silver{0xC8, 0xC8, 0xC8};

struct Pause {
    uint8_t* rdram;
    const Frame& frame;

    int32_t get(gpr global) const { return MEM_W(0, global); }
    bool flag(gpr global) const { return MEM_BU(0, global) != 0; }
    static gpr text(int32_t index) { return ADD32(texts, uint32_t(index) * Menu::label_bytes); }
    void grey() const { for (int i = 0; i < text_count; ++i) color(frame, text(i), silver); }
    void sound(int id) const { frame.call(sound_effect_play, 6, id, 0x4000, 0x20000); }
    int32_t credits() const { return int32_t(frame.call(career_restarts_left, career)); }

    // Without a restart: practice, qualifying and test drives, and any menu that
    // has fewer lines.
    bool skips_restart() const {
        const int32_t race = get(kind);
        return get(line_count) < 6 || race == 0 || race == 1 || race == 8 || race == 9;
    }
    void light() const {
        const int32_t line = get(selected);
        color(frame, text(line), gold);
        if (get(selected) != 0 && get(selected) != leave) color(frame, text(get(selected) + first_value - 1), gold);
    }
    void next() const {
        sound(next_sound);
        if (flag(confirming)) return;
        grey();
        MEM_W(0, selected) = get(selected) + 1;
        if (skips_restart() && get(selected) == restart) MEM_W(0, selected) = get(selected) + 1;
        MEM_W(0, selected) = get(selected) % get(line_count);
        light();
    }
    void previous() const {
        sound(next_sound);
        if (flag(confirming)) return;
        grey();
        MEM_W(0, selected) = (get(selected) + get(line_count) - 1) % get(line_count);
        if (skips_restart() && get(selected) == restart) MEM_W(0, selected) = get(selected) - 1;
        light();
    }
    void sideways(gpr pad, int button) const {
        const int32_t held = MEM_W(0, pad);
        if ((held & button) == 0 || (held & 0xA) != 0) return;
        frame.call(input_hide_held_actions, pad, button);
        if (!flag(confirming)) {
            frame.call(pause_menu_change_setting, button == 4);
            return;
        }
        grey();
        MEM_W(0, selected) = (get(selected) + 1) % 2;
        color(frame, text(get(selected) + first_answer), gold);
    }
    void go_to(gpr loader) const {
        frame.call(race_exit_scene, loader);
        frame.call(race_leave);
    }
    void restart_race() const {
        if (get(kind) == 2) {
            // A championship race costs a restart credit, unless they are
            // infinite. The setting is read once: the options screen can change
            // it from another thread, and an empty balance must not be charged.
            const bool infinite = wdc::cheats::enabled(wdc::cheats::Cheat::InfiniteRestarts);
            const int32_t available = credits();
            if (!infinite && available <= 0) return sound(refused_sound);
            const int32_t balance = credits();
            frame.call(career_set_restarts, career, infinite ? balance : balance - 1);
        }
        go_to(race_loader);
    }
    void leave_race(int32_t player) const {
        switch (get(kind)) {
        case 2: frame.call(career_retire_from_event, career); break;
        case 3: frame.call(career_leave_arcade_race, career); break;
        case 4: frame.call(career_leave_versus_race, career); break;
        case 5: frame.call(career_leave_time_attack, career); break;
        }
        frame.call(pause_or_resume_race, player);
        MEM_W(0, finish_place) = 1;
        sound(leave_sound);
        go_to(menu_loader);
    }
    // Returns false when the race resumes.
    bool choose(gpr pad, int32_t player) const {
        switch (get(selected)) {
        case 0:
            if (!flag(confirming)) {
                frame.call(pause_or_resume_race, player);
                if (get(replay) != 0) frame.call(input_hide_held_actions, pad, accept);
                return false;
            }
            frame.call(pause_menu_set_texts);
            break;
        case 1:
            if (flag(confirming)) leave_race(player);
            else restart_race();
            break;
        case leave:
            if (!flag(confirming)) frame.call(pause_ask_before_leaving);
            break;
        }
        frame.call(input_hide_held_actions, pad, accept);
        return true;
    }
};
}

extern "C" void pause_menu_set_texts(uint8_t* rdram, recomp_context* ctx) {
    // "resume", "restart race", "music volume", "sfx volume", "resolution"
    static constexpr uint32_t lines[] = {0x8009D650, 0x8009D658, 0x8009D668, 0x8009D678, 0x8009D684};
    // By race kind: "exit practice", "exit qualify", "retire", "exit arcade race",
    // "exit versus", "exit time attack", "exit ghost", "exit training",
    // "exit practice" and "exit test drive"
    static constexpr uint32_t leaving[] = {0x8009D690, 0x8009D6D0, 0x8009D6C8, 0x8009D6B4, 0x8009D6E0,
        0x8009D6A0, 0x8009D6EC, 0x8009D6F8, 0x8009D690, 0x8009D708};
    constexpr gpr number = address(0x8009D718), blank = address(0x8009D71C); // "%d", " "
    constexpr gpr music = address(0x8009D720), effects = address(0x8009D724); // "%d"
    constexpr gpr high = address(0x8009D728), normal = address(0x8009D730); // "hi-res", "norm"
    const Frame frame(rdram, ctx, 0x30);
    const Pause pause{rdram, frame};
    const gpr line = frame.local(0x28);
    const auto set = [&](int index, gpr string) { frame.call(text_set_game, Pause::text(index), index, string); };
    const auto set_number = [&](int index, gpr format, int32_t value) {
        frame.call(sdk_sprintf, line, format, value);
        set(index, line);
    };
    MEM_B(0, confirming) = 0;
    MEM_W(0, selected) = 0;
    for (int i = 0; i < 5; ++i) set(i, address(lines[i]));
    if (const uint32_t race = pause.get(kind); race < std::size(leaving)) set(leave, address(leaving[race]));
    if (pause.get(kind) == 2) set_number(6, number, int32_t(wdc::cheats::restart_count(pause.credits())));
    else set(6, blank);
    set_number(7, music, MEM_W(0, volumes));
    set_number(8, effects, MEM_W(4, volumes));
    set(9, pause.get(double_height) != 0 ? high : normal);
    pause.grey();
    color(frame, Pause::text(0), gold);
}

extern "C" void pause_menu_handle_input(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x40);
    const Pause pause{rdram, frame};
    if (const int32_t race = pause.get(kind); race >= 0x11 && race <= 0x13) return; // a demo
    for (int32_t player = 0; player < pause.get(players); ++player) {
        if (pause.get(only_player) != -1 && pause.get(only_player) != player) continue;
        const gpr pad = address(pads + uint32_t(player) * pad_bytes);
        const auto pressed = [&](int buttons) { return frame.call(input_take_press, pad, buttons) != 0; };
        if (pressed(start) && pause.get(results_page) == 0) {
            if (pause.get(kind) != 4 && player > 0) return;
            frame.call(pause_or_resume_race, player);
        }
        if (pause.get(paused) == 0) continue;
        frame.call(stick_as_dpad, pad);
        if ((MEM_W(0, pad) & accept) != 0 && !pause.choose(pad, player)) return;
        pause.sideways(pad, 4);
        pause.sideways(pad, 1);
        if (pressed(0x800)) frame.call(pause_menu_change_setting, 1);
        if (pressed(0x200)) MEM_B(0, z_pressed) = 1;
        if (pressed(2)) pause.next();
        if (pressed(8)) pause.previous();
    }
}
