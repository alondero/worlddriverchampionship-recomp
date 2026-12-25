#include "game_car.h"
#include "game_grid.h"
#include "guest_call.h"
#include "guest_memory.h"
#include "race_timebase.h"

extern "C" {
void func_8000110C(uint8_t*, recomp_context*); // display mode: set
void func_800011D0(uint8_t*, recomp_context*); // on: large picture
void func_80001D70(uint8_t*, recomp_context*); // callback: run each frame
void func_80002200(uint8_t*, recomp_context*); // out, ROM address, async: read
void func_80003ABC(uint8_t*, recomp_context*); // recorder, buffer, bytes, flags: set up
void func_80003BB0(uint8_t*, recomp_context*); // recorder: reset
void func_80003FFC(uint8_t*, recomp_context*); // recorder: record
void func_80004070(uint8_t*, recomp_context*); // recorder: play back
void func_80004FF8(uint8_t*, recomp_context*); // numbers the cars and loads the drivers' plans
void func_80005114(uint8_t*, recomp_context*); // car: starts its driving state
void func_80007E34(uint8_t*, recomp_context*); // race rules, laps
void func_80009560(uint8_t*, recomp_context*); // tire smoke, position: set up
void func_8000A200(uint8_t*, recomp_context*); // callback: scene when this one ends
void func_8000E1A0(uint8_t*, recomp_context*); // scene, red, green, blue: background
void func_8000E1D0(uint8_t*, recomp_context*); // restarts the scenes
void func_8000F90C(uint8_t*, recomp_context*); // mirrored: scene projection
void func_8000F9A4(uint8_t*, recomp_context*); // scene, view kind
void func_8000FAE8(uint8_t*, recomp_context*); // scene, car: follow
void func_8000FBE0(uint8_t*, recomp_context*); // demo picture, players: next layout
void func_8000FC00(uint8_t*, recomp_context*); // applies the next layout
void func_8000FC18(uint8_t*, recomp_context*); // lays out the views
void func_80011870(uint8_t*, recomp_context*); // resets the scenes' effects
void func_800120A0(uint8_t*, recomp_context*); // chase camera, angle bits
void func_80015108(uint8_t*, recomp_context*); // random seed
void func_80019EC4(uint8_t*, recomp_context*); // to, from, bytes: copy
void func_8001C3EC(uint8_t*, recomp_context*); // car: collects the walls around it
void func_8001F578(uint8_t*, recomp_context*); // resets the skid marks
void func_80021784(uint8_t*, recomp_context*); // starts the car sounds
void func_80025378(uint8_t*, recomp_context*); // blocks, bytes, spare bytes: frame arena
void func_8002ABE4(uint8_t*, recomp_context*); // loads the glow textures
void func_8002BB00(uint8_t*, recomp_context*); // weather number: sets it
void func_8002CB0C(uint8_t*, recomp_context*); // callback, divider: input worker
void func_8002FA98(uint8_t*, recomp_context*); // loads the race HUD
void func_80030124(uint8_t*, recomp_context*); // car: reset for the start
void func_800301E4(uint8_t*, recomp_context*); // car, grid slot: place
void func_800308CC(uint8_t*, recomp_context*); // car: starts following its position
void func_800309FC(uint8_t*, recomp_context*); // car: finds its place on the driving line
void func_80030A3C(uint8_t*, recomp_context*); // readies every car
void func_80030AB0(uint8_t*, recomp_context*); // car: readies its model
void func_80031640(uint8_t*, recomp_context*); // object, car, palette, preview: load
void func_80031A14(uint8_t*, recomp_context*); // track: scenery
void func_800350CC(uint8_t*, recomp_context*); // track, course: select
void func_8003604C(uint8_t*, recomp_context*); // track, number: load
void func_80036298(uint8_t*, recomp_context*); // track: reverse
void func_800362EC(uint8_t*, recomp_context*); // track, bytes: reserve
void func_8003C940(uint8_t*, recomp_context*); // free heap bytes
void func_8003C9A4(uint8_t*, recomp_context*); // resets the heap
void func_8003C9DC(uint8_t*, recomp_context*); // bytes: allocate
void func_80046374(uint8_t*, recomp_context*); // resets the race texts
void func_80049348(uint8_t*, recomp_context*); // loads the race texts
void func_8004CA40(uint8_t*, recomp_context*); // resets the pause menu
void func_8006F63C(uint8_t*, recomp_context*); // format, ...: debug print
// Fills the race setup below for a pending developer warp. src/game_warp.cpp.
void wdc_warp_load(uint8_t*, recomp_context*);
}

// USA func_800369E0(): builds a race from the 0xA0-byte setup at 80092360, on
// the game thread between scenes: heap, controllers or their recording, track,
// cars, the two views and their layout, then the race frame callback. Every
// scene that shows a track starts here, including the credits and the demos.
//
// Before the ROM reads the setup, the port may replace it for a developer warp
// or reorder a custom Quick Race grid.
namespace {
using wdc::guest::address;

constexpr gpr setup = address(0x80092360);
// Setup fields.
constexpr int humans = 0, cars = 4, car_ids = 8, paints = 0x28, slots = 0x48, transmissions = 0x68, track = 0x70,
    course = 0x74, mirrored = 0x78, reversed = 0x7C, laps = 0x80, mode = 0x84, replay = 0x88, qualifying = 0x8C,
    total = 0x90, event = 0x94, event_track = 0x98, catch_up = 0x9C, smoke_position = 0xA0;
// Race modes. 7 shows the player's speed against a target speed.
constexpr int two_player = 4, time_attack = 5, target_speed = 7, information = 0xA, credits = 0xB, ending = 0xF,
    ending_gt1 = 0x10, intro = 0x11, demo = 0x12, last_demo = 0x13;

constexpr gpr race_cars = address(0x80080D90), race_humans = address(0x80080D94);
constexpr gpr track_state = address(0x800821B0);          // track data pointer first
constexpr uint32_t track_records = 0x80090950;            // 0x44 bytes each
constexpr uint32_t recorders[] = {0x8007DFA8, 0x8007E028};
constexpr gpr recording_buffers = address(0x8007DD00);    // u32[2]
constexpr uint32_t scenes = 0x800ABE40, scene_bytes = 0x1418;
constexpr gpr wall_test = address(0x8007DF40), brightness = address(0x8007E0AC);
constexpr gpr fade = address(0x8007DF48), fade_step = address(0x8007DF4C), fade_color = address(0x8007DF50);
constexpr gpr detail_steps = address(0x8007F748);
constexpr uint32_t race_callback = 0x8000C560, input_callback = 0x8000C0D0, menu_callback = 0x8004E8BC;
constexpr uint32_t recording_rom = 0x99A2A0; // the intro's controller recording
constexpr int heap_smoke = 0x300;

struct Loader {
    uint8_t* rdram;
    const wdc::guest::Frame& frame;

    int32_t get(int field) const { return MEM_W(field, setup); }
    void set(uint32_t global, int32_t value) const { MEM_W(0, address(global)) = value; }
    static gpr scene(int32_t index) { return address(scenes + uint32_t(index) * scene_bytes); }
    int32_t car_count() const { return MEM_W(0, race_cars); }

    void print(uint32_t format) const { frame.call(func_8006F63C, address(format)); }
    void print_word(uint32_t format, int field) const { frame.call(func_8006F63C, address(format), get(field)); }
    // The o32 variadic call leaves a1 unused to align the double.
    void print_real(uint32_t format, int field) const {
        const uint64_t value = std::bit_cast<uint64_t>(double(wdc::guest::load_float(rdram, setup, field)));
        ctx()->r6 = address(uint32_t(value >> 32));
        ctx()->r7 = address(uint32_t(value));
        ctx()->r4 = address(format);
        func_8006F63C(rdram, ctx());
    }
    void print_list(uint32_t label, uint32_t entry, uint32_t end, int field, int count) const {
        print(label);
        for (int i = 0; i < count; ++i) print_word(entry, field + i * 4);
        print(end);
    }
    void print_setup() const {
        print(0x8009C710);
        print_word(0x8009C740, humans);
        print_word(0x8009C750, cars);
        print_list(0x8009C760, 0x8009C76C, 0x8009C770, car_ids, 8);
        print_list(0x8009C774, 0x8009C780, 0x8009C784, paints, 8);
        print_list(0x8009C788, 0x8009C794, 0x8009C798, slots, 8);
        print_list(0x8009C79C, 0x8009C7A8, 0x8009C7AC, transmissions, 2);
        print_word(0x8009C7B0, track);
        print_word(0x8009C7C0, course);
        print_word(0x8009C7D0, mirrored);
        print_word(0x8009C7E0, reversed);
        print_word(0x8009C7F0, laps);
        print_word(0x8009C800, mode);
        print_word(0x8009C810, replay);
        print_real(0x8009C820, qualifying);
        print_real(0x8009C830, total);
        print_word(0x8009C840, event);
        print_word(0x8009C850, event_track);
        print_word(0x8009C860, catch_up);
        print(0x8009C870);
    }

    void assign_pads(int index, int32_t mask) const {
        MEM_W(0x74, address(recorders[index])) = mask;
        MEM_W(0x78, address(recorders[index])) = mask;
    }
    void open_recorder(int index, int32_t bytes) const {
        const gpr recorder = address(recorders[index]);
        frame.call(func_80003ABC, recorder, int32_t(MEM_W(index * 4, recording_buffers)), bytes, 0);
    }
    void rewind(int index) const { frame.call(func_80003BB0, address(recorders[index])); }
    void run(int index, bool playing) const {
        frame.call(playing ? func_80004070 : func_80003FFC, address(recorders[index]));
    }
    // Controller input runs through a recorder, which a replay plays back.
    void open_controllers() const {
        if (get(mode) == time_attack) {
            open_two_controllers();
            return;
        }
        if (get(mode) == intro) {
            frame.call(func_80002200, int32_t(MEM_W(0, recording_buffers)), recording_rom, 0);
            MEM_W(replay, setup) = 1;
        }
        assign_pads(0, int32_t((uint32_t(1) << (uint32_t(MEM_W(0, race_humans)) & 31)) - 1));
        open_recorder(0, 0x6F60);
        rewind(0);
        if (get(mode) != information) run(0, get(replay) != 0);
    }
    // Time attack: the player's lap, and a second one that only plays back.
    void open_two_controllers() const {
        assign_pads(0, 1);
        assign_pads(1, 2);
        open_recorder(0, 0x37B0);
        open_recorder(1, 0x37B0);
        rewind(0);
        rewind(1);
        if (MEM_W(0, address(0x8007D6E4)) != 0) return;
        if (MEM_W(0, race_humans) == 2) run(1, true);
        run(0, get(replay) != 0);
    }

    void load_cars() const {
        for (int32_t i = 0; i < car_count(); ++i) {
            const gpr car = wdc::car::object(i);
            MEM_W(0, car) = int32_t(frame.call(func_8003C9DC, 0xD800));
            frame.call(func_80031640, car, get(car_ids + i * 4), get(paints + i * 4), 0);
            frame.call(func_80030AB0, car);
        }
    }
    void load_track() const {
        if (get(track) < 0 || get(track) >= 13) MEM_W(track, setup) = 0;
        frame.call(func_8003604C, track_state, get(track));
        if (get(course) >= int32_t(MEM_W(0x2C, MEM_W(0, track_state)))) MEM_W(course, setup) = 0;
        frame.call(func_800350CC, track_state, get(course));
        if (get(reversed) != 0) frame.call(func_80036298, track_state);
        if (get(mode) == target_speed)
            for (int split = 0x68; split < 0xB0; split += 0x18) {
                const gpr data = MEM_W(0, track_state);
                frame.call(func_80019EC4, ADD32(data, split), ADD32(data, 0xB0), 0x18);
            }
        set(0x8007DF5C, get(track));
        set(0x8007DF64, get(reversed));
        set(0x8007DF60, get(mirrored));
        set(0x8007DF68, get(course));
        frame.call(func_8002BB00, int32_t(MEM_W(0x1C, record())));
        frame.call(func_80031A14, track_state);
    }
    gpr record() const { return address(track_records + uint32_t(get(track)) * 0x44); }

    gpr allocate(int32_t bytes) const { return frame.call(func_8003C9DC, bytes); }
    void place_cars() const {
        for (int32_t i = 0; i < car_count(); ++i) {
            const gpr car = wdc::car::object(i);
            frame.call(func_800301E4, car, get(slots + i * 4));
            frame.call(func_80030124, car);
            if (i >= int32_t(MEM_W(0, race_humans))) continue;
            // Each car's tire smoke.
            const auto smoke = [&] { return gpr(MEM_W(0xB78, car)); };
            const auto lap = [&] { return gpr(MEM_W(0, smoke())); };
            MEM_W(0xB78, car) = int32_t(allocate(0x1C));
            const gpr header = allocate(0x14);
            MEM_W(0, smoke()) = int32_t(header);
            MEM_W(4, lap()) = 0x80;
            const gpr poses = allocate(heap_smoke);
            MEM_W(0, lap()) = int32_t(poses);
            const gpr turns = allocate(0x400);
            MEM_W(0x10, lap()) = int32_t(turns);
            const gpr best = allocate(heap_smoke);
            MEM_W(0x10, smoke()) = int32_t(best);
            frame.call(func_80009560, smoke(), ADD32(setup, smoke_position));
        }
        for (int32_t i = 0; i < car_count(); ++i)
            MEM_W(0xBA0, wdc::car::object(i)) = MEM_W(0, address(0x8007E700));
        if (get(mode) == time_attack) MEM_W(0xB70, wdc::car::object(1)) = 0x88;
        frame.call(func_80030A3C);
    }

    void reset_race() const {
        set(0x8007EDBC, 2);
        set(0x8007E92C, get(mode) == target_speed);
        for (uint32_t enabled : {0x8007DF70, 0x8007DF74, 0x8007DF6C, 0x8007D808, 0x8007D7F4, 0x8007DF78}) set(enabled, 1);
        set(0x8007DF84, MEM_W(0, address(0x8007D704)));
        MEM_W(0, detail_steps) = 1;
        MEM_W(0, brightness) = 0;
        set(0x8007E8D0, 0);
        set(0x8007D824, 0);
        set(0x8007E930, 8);
        frame.call(func_80011870);
        set(0x8007E5B8, 0);
        const gpr display = MEM_W(0, address(0x8007D764));
        if (int32_t(MEM_W(4, display)) >= 241 || int32_t(MEM_W(0, display)) >= 321) frame.call(func_800011D0, 1);
    }

    bool shows_track_only() const {
        const int32_t kind = get(mode);
        return kind == information || (kind >= ending && kind <= last_demo) || kind == credits;
    }
    // Picks the picture: whether it is a demonstration, and for how many players.
    void choose_layout() const {
        const int32_t kind = get(mode);
        bool demonstration = true;
        if (kind == information) {
            MEM_W(0x1400, scene(0)) = 1; // flies along the track
        } else if (kind == ending || kind == ending_gt1) {
            MEM_W(0x1400, scene(0)) = 3; // follows the track's camera script
            MEM_W(0, detail_steps) = 0;
        } else if (kind == credits) {
            MEM_W(0, brightness) = 0xC0;
            MEM_W(0, detail_steps) = 0;
        } else if (kind >= intro && kind <= last_demo) {
            if (kind == intro) {
                MEM_W(0, detail_steps) = 0;
                set(0x8007E598, 0);
            }
        } else {
            demonstration = get(replay) != 0 || MEM_BU(0, address(0x80099981)) == 'L';
        }
        const bool single = shows_track_only() || kind == time_attack || get(replay) != 0;
        frame.call(func_8000FBE0, int32_t(demonstration), single ? 1 : get(humans));
    }

    // Each player has a main view and a mirror.
    void open_views() const {
        int32_t kind = 3;
        if (get(mode) != information) {
            const int32_t chosen = MEM_W(0, address(0x8009997C));
            if (chosen == 0) kind = 1;
            else if (chosen == 1) kind = 0;
        }
        const auto background = [&](gpr view) {
            const gpr colors = record();
            frame.call(func_8000E1A0, view, int(MEM_BU(0x20, colors)), int(MEM_BU(0x21, colors)), int(MEM_BU(0x22, colors)));
        };
        const auto show = [&](gpr view, int32_t hud) {
            MEM_W(0x2E8, view) = hud;
            MEM_W(0x2EC, view) = 0;
        };
        for (int32_t player = 0; player < 2; ++player) {
            set(0x800ABE30 + uint32_t(player) * 4, player);
            const gpr view = scene(player * 2), mirror = scene(player * 2 + 1), car = wdc::car::object(player);
            frame.call(func_8000FAE8, view, car);
            frame.call(func_8000F9A4, view, kind);
            frame.call(func_800120A0, ADD32(view, 0x11C), 0.0f);
            show(view, 1);
            frame.call(func_8000F9A4, mirror, 2);
            frame.call(func_8000FAE8, mirror, car);
            show(mirror, 0);
            background(view);
            background(mirror);
        }
        if (get(mode) == information) show(scene(0), 0);
    }

    void start_cars() const {
        for (int32_t i = 0; i < car_count(); ++i) {
            const gpr car = wdc::car::object(i);
            frame.call(func_800308CC, car);
            frame.call(func_800309FC, car);
            const bool automatic = i >= int32_t(MEM_W(0, race_humans)) || get(mode) == target_speed;
            MEM_W(0xAC8, car) = automatic;
            if (automatic) MEM_B(0x189C, car) = MEM_BU(0x189C, car) & 0xFE;
            frame.call(func_80005114, car);
        }
    }

    void load() const {
        print_setup();
        set(wdc::timebase::race_steps, -1);
        frame.call(func_80015108, 0x1794DF);
        frame.call(func_8003C9A4);
        frame.call(func_8000110C, 1);
        frame.call(func_80025378, get(mode) == two_player ? 0x60000 : 0x40000, 0x3C000, 0x8000);

        MEM_W(0, race_cars) = get(cars);
        MEM_W(0, race_humans) = get(humans);
        MEM_W(0, wall_test) = get(mode) != ending && get(mode) != ending_gt1;
        if (get(mode) == information) MEM_W(0, race_humans) = MEM_W(0, race_cars) = 1;
        open_controllers();

        frame.call(func_800362EC, track_state, 0x145000);
        load_cars();
        load_track();
        place_cars();
        reset_race();
        choose_layout();
        open_views();

        frame.call(func_8000F90C, get(mirrored));
        frame.call(func_8000FC00);
        frame.call(func_8002ABE4);
        frame.call(func_8002CB0C, address(input_callback), 1);
        frame.call(func_8001F578);
        set(wdc::timebase::race_held, 0);
        frame.call(func_8002FA98);
        frame.call(func_80004FF8);
        start_cars();
        frame.call(func_80007E34, address(0x8007DDB0), get(laps));
        set(0x8007DF88, 0);
        if (MEM_W(0, wall_test) != 0)
            for (int32_t i = 0; i < car_count(); ++i) frame.call(func_8001C3EC, wdc::car::object(i));

        frame.call(func_80001D70, address(race_callback));
        frame.call(func_8000FC18);
        set(0x8007DF44, 0);
        frame.call(func_8004CA40);
        MEM_W(0, fade) = 0xFF;
        MEM_W(0, fade_step) = -0x18;
        for (int channel = 0; channel < 3; ++channel) MEM_W(channel * 4, fade_color) = 0;
        if (shows_track_only() && get(mode) != demo && get(mode) != last_demo) {
            set(0x80092CC8, 0);
            set(0x80092CC0, 0);
            MEM_W(0, fade) = 0;
        }
        frame.call(func_8000E1D0);
        frame.call(func_80046374);
        frame.call(func_80049348);
        if (get(mode) == information) MEM_W(0, race_humans) = MEM_W(0, race_cars) = 0;

        // Volumes, from the 0..n menu settings.
        set(0x8009297C, int32_t(uint32_t(MEM_W(0, address(0x80099974))) * 7));
        set(0x800927A4, int32_t(uint32_t(MEM_W(0, address(0x80099970))) * 7));
        frame.call(func_80021784);
        frame.call(func_8000A200, address(menu_callback));
        const gpr hex = frame.call(func_8003C940), decimal = frame.call(func_8003C940);
        frame.call(func_8006F63C, address(0x8009C8A0), hex, decimal);
    }
    recomp_context* ctx() const { return context; }
    recomp_context* context;
};
}

extern "C" void func_800369E0(uint8_t* rdram, recomp_context* ctx) {
    wdc_warp_load(rdram, ctx);
    wdc_apply_custom_grid(rdram);
    const wdc::guest::Frame frame(rdram, ctx, 0x70);
    Loader{rdram, frame, ctx}.load();
}
