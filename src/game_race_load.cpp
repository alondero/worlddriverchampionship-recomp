#include "game_car.h"
#include "game_grid.h"
#include "guest_call.h"
#include "guest_entries.h"
#include "guest_globals.h"
#include "guest_texts.h"
#include "guest_memory.h"
#include "race_timebase.h"

extern "C" {
void display_select_mode(uint8_t*, recomp_context*); // display mode: set
void display_change_mode_and_wait(uint8_t*, recomp_context*); // on: large picture
void frame_callback_set(uint8_t*, recomp_context*); // callback: run each frame
void cartridge_unpack_file(uint8_t*, recomp_context*); // out, ROM address, async: read
void recording_setup_recorder(uint8_t*, recomp_context*); // recorder, buffer, bytes, flags: set up
void recording_rewind_recorder(uint8_t*, recomp_context*); // recorder: reset
void recording_start(uint8_t*, recomp_context*); // recorder: record
void replay_start_playback(uint8_t*, recomp_context*); // recorder: play back
void drivers_load_race_plans(uint8_t*, recomp_context*); // numbers the cars and loads the drivers' plans
void driver_start(uint8_t*, recomp_context*); // car: starts its driving state
void race_setup_standings(uint8_t*, recomp_context*); // race rules, laps
void smoke_setup_car(uint8_t*, recomp_context*); // tire smoke, position: set up
void race_exit_scene(uint8_t*, recomp_context*); // callback: scene when this one ends
void scene_set_background_color(uint8_t*, recomp_context*); // scene, red, green, blue: background
void scene_restart_track_flights(uint8_t*, recomp_context*); // restarts the scenes
void scene_set_course_mirrored(uint8_t*, recomp_context*); // mirrored: scene projection
void scene_choose_view(uint8_t*, recomp_context*); // scene, view kind
void scene_turn_to_car(uint8_t*, recomp_context*); // scene, car: follow
void scene_request_layout(uint8_t*, recomp_context*); // demo picture, players: next layout
void scene_reapply_layout(uint8_t*, recomp_context*); // applies the next layout
void scene_apply_layout(uint8_t*, recomp_context*); // lays out the views
void scenes_reset(uint8_t*, recomp_context*); // resets the scenes' effects
void chase_camera_turn(uint8_t*, recomp_context*); // chase camera, angle bits
void random_set_seed(uint8_t*, recomp_context*); // random seed
void memory_copy(uint8_t*, recomp_context*); // to, from, bytes: copy
void wall_window_start(uint8_t*, recomp_context*); // car: collects the walls around it
void race_sounds_reset(uint8_t*, recomp_context*); // resets the skid marks
void sound_enable_positional(uint8_t*, recomp_context*); // starts the car sounds
void frame_arena_allocate(uint8_t*, recomp_context*); // blocks, bytes, spare bytes: frame arena
void glow_load_textures(uint8_t*, recomp_context*); // loads the glow textures
void weather_set(uint8_t*, recomp_context*); // weather number: sets it
void input_worker_start(uint8_t*, recomp_context*); // callback, divider: input worker
void hud_load_race(uint8_t*, recomp_context*); // loads the race HUD
void car_reset(uint8_t*, recomp_context*); // car: reset for the start
void car_set_grid_slot(uint8_t*, recomp_context*); // car, grid slot: place
void car_find_unsimulated_ground(uint8_t*, recomp_context*); // car: starts following its position
void car_find_driving_line_place(uint8_t*, recomp_context*); // car: finds its place on the driving line
void cars_build_palettes(uint8_t*, recomp_context*); // readies every car
void car_shadow_make_models(uint8_t*, recomp_context*); // car: readies its model
void car_load_by_model_number(uint8_t*, recomp_context*); // object, car, palette, preview: load
void track_restart_moving_parts(uint8_t*, recomp_context*); // track: scenery
void track_choose_course(uint8_t*, recomp_context*); // track, course: select
void track_load_by_number(uint8_t*, recomp_context*); // track, number: load
void track_turn_course_around(uint8_t*, recomp_context*); // track: reverse
void track_reserve_memory(uint8_t*, recomp_context*); // track, bytes: reserve
void heap_free_bytes(uint8_t*, recomp_context*); // free heap bytes
void heap_free_all(uint8_t*, recomp_context*); // resets the heap
void heap_allocate(uint8_t*, recomp_context*); // bytes: allocate
void pause_panel_setup(uint8_t*, recomp_context*); // resets the race texts
void race_setup_texts(uint8_t*, recomp_context*); // loads the race texts
void countdown_begin(uint8_t*, recomp_context*); // resets the pause menu
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
// Fills the race setup below for a pending developer warp. src/game_warp.cpp.
void wdc_warp_load(uint8_t*, recomp_context*);
}

// race_load(): builds a race from the 0xA0-byte setup at next_race, on
// the game thread between scenes: heap, controllers or their recording, track,
// cars, the two views and their layout, then the race frame callback. Every
// scene that shows a track starts here, including the credits and the demos.
//
// Before the ROM reads the setup, the port may replace it for a developer warp
// or reorder a custom Quick Race grid.
namespace {
using wdc::guest::address;

// Setup fields.
constexpr int humans = 0, cars = 4, car_ids = 8, paints = 0x28, slots = 0x48, transmissions = 0x68, track = 0x70,
    course = 0x74, mirrored = 0x78, reversed = 0x7C, laps = 0x80, mode = 0x84, replay = 0x88, qualifying = 0x8C,
    total = 0x90, event = 0x94, event_track = 0x98, catch_up = 0x9C, smoke_position = 0xA0;
// Race modes. 7 shows the player's speed against a target speed.
constexpr int two_player = 4, time_attack = 5, target_speed = 7, information = 0xA, credits = 0xB, ending = 0xF,
    ending_gt1 = 0x10, intro = 0x11, demo = 0x12, last_demo = 0x13;

constexpr uint32_t recorders[] = {globals::race_recorder.address, globals::ghost_recorder.address};
constexpr uint32_t scene_bytes = 0x1418;
constexpr uint32_t race_callback = entry::race_run_frame, input_callback = entry::input_brake_light_callback, menu_callback = entry::menu_open;
constexpr uint32_t recording_rom = 0x99A2A0; // the intro's controller recording
constexpr int heap_smoke = 0x300;

struct Loader {
    uint8_t* rdram;
    const wdc::guest::Frame& frame;

    int32_t get(int field) const { return MEM_W(field, globals::next_race); }
    void set(uint32_t global, int32_t value) const { MEM_W(0, address(global)) = value; }
    static gpr scene(int32_t index) { return address(globals::scenes.address + uint32_t(index) * scene_bytes); }
    int32_t car_count() const { return globals::race_car_count(rdram); }

    void print(uint32_t format) const { frame.call(sdk_rmonPrintf_empty, address(format)); }
    void print_word(uint32_t format, int field) const { frame.call(sdk_rmonPrintf_empty, address(format), get(field)); }
    // The o32 variadic call leaves a1 unused to align the double.
    void print_real(uint32_t format, int field) const {
        const uint64_t value = std::bit_cast<uint64_t>(double(wdc::guest::load_float(rdram, globals::next_race, field)));
        ctx()->r6 = address(uint32_t(value >> 32));
        ctx()->r7 = address(uint32_t(value));
        ctx()->r4 = address(format);
        sdk_rmonPrintf_empty(rdram, ctx());
    }
    void print_list(uint32_t label, uint32_t entry, uint32_t end, int field, int count) const {
        print(label);
        for (int i = 0; i < count; ++i) print_word(entry, field + i * 4);
        print(end);
    }
    void print_setup() const {
        print(rom_text::raceinit.address);
        print_word(rom_text::humans_number.address, humans);
        print_word(rom_text::cars_number.address, cars);
        print_list(rom_text::car.address, rom_text::number_format.address, rom_text::line_end.address, car_ids, 8);
        print_list(rom_text::carpal.address, rom_text::number_format_2.address, rom_text::line_end_2.address, paints, 8);
        print_list(rom_text::pos.address, rom_text::number_format_3.address, rom_text::line_end_3.address, slots, 8);
        print_list(rom_text::trans.address, rom_text::number_format_4.address, rom_text::line_end_4.address, transmissions, 2);
        print_word(rom_text::trackid_number.address, track);
        print_word(rom_text::trackcrc_number.address, course);
        print_word(rom_text::trackmir_number.address, mirrored);
        print_word(rom_text::trackrev_number.address, reversed);
        print_word(rom_text::laps_number.address, laps);
        print_word(rom_text::racetype_number.address, mode);
        print_word(rom_text::replay_number.address, replay);
        print_real(rom_text::qualtime_real.address, qualifying);
        print_real(rom_text::total_real.address, total);
        print_word(rom_text::event_number.address, event);
        print_word(rom_text::track_number.address, event_track);
        print_word(rom_text::catchup_number.address, catch_up);
        print(rom_text::punctuation.address);
    }

    void assign_pads(int index, int32_t mask) const {
        MEM_W(0x74, address(recorders[index])) = mask;
        MEM_W(0x78, address(recorders[index])) = mask;
    }
    void open_recorder(int index, int32_t bytes) const {
        const gpr recorder = address(recorders[index]);
        frame.call(recording_setup_recorder, recorder, int32_t(MEM_W(index * 4, globals::race_recording)), bytes, 0);
    }
    void rewind(int index) const { frame.call(recording_rewind_recorder, address(recorders[index])); }
    void run(int index, bool playing) const {
        frame.call(playing ? replay_start_playback : recording_start, address(recorders[index]));
    }
    // Controller input runs through a recorder, which a replay plays back.
    void open_controllers() const {
        if (get(mode) == time_attack) {
            open_two_controllers();
            return;
        }
        if (get(mode) == intro) {
            frame.call(cartridge_unpack_file, int32_t(globals::race_recording(rdram)), recording_rom, 0);
            MEM_W(replay, globals::next_race) = 1;
        }
        assign_pads(0, int32_t((uint32_t(1) << (uint32_t(globals::race_human_count(rdram)) & 31)) - 1));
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
        if (globals::unknown_7D6E4(rdram) != 0) return;
        if (globals::race_human_count(rdram) == 2) run(1, true);
        run(0, get(replay) != 0);
    }

    void load_cars() const {
        for (int32_t i = 0; i < car_count(); ++i) {
            const gpr car = wdc::car::object(i);
            MEM_W(0, car) = int32_t(frame.call(heap_allocate, 0xD800));
            frame.call(car_load_by_model_number, car, get(car_ids + i * 4), get(paints + i * 4), 0);
            frame.call(car_shadow_make_models, car);
        }
    }
    void load_track() const {
        if (get(track) < 0 || get(track) >= 13) MEM_W(track, globals::next_race) = 0;
        frame.call(track_load_by_number, globals::track, get(track));
        if (get(course) >= int32_t(MEM_W(0x2C, globals::track(rdram)))) MEM_W(course, globals::next_race) = 0;
        frame.call(track_choose_course, globals::track, get(course));
        if (get(reversed) != 0) frame.call(track_turn_course_around, globals::track);
        if (get(mode) == target_speed)
            for (int split = 0x68; split < 0xB0; split += 0x18) {
                const gpr data = globals::track(rdram);
                frame.call(memory_copy, ADD32(data, split), ADD32(data, 0xB0), 0x18);
            }
        set(globals::race_track_number.address, get(track));
        set(globals::race_track_reversed.address, get(reversed));
        set(globals::race_track_mirrored.address, get(mirrored));
        set(globals::race_course.address, get(course));
        frame.call(weather_set, int32_t(MEM_W(0x1C, record())));
        frame.call(track_restart_moving_parts, globals::track);
    }
    gpr record() const { return address(globals::track_records.address + uint32_t(get(track)) * 0x44); }

    gpr allocate(int32_t bytes) const { return frame.call(heap_allocate, bytes); }
    void place_cars() const {
        for (int32_t i = 0; i < car_count(); ++i) {
            const gpr car = wdc::car::object(i);
            frame.call(car_set_grid_slot, car, get(slots + i * 4));
            frame.call(car_reset, car);
            if (i >= int32_t(globals::race_human_count(rdram))) continue;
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
            frame.call(smoke_setup_car, smoke(), ADD32(globals::next_race, smoke_position));
        }
        for (int32_t i = 0; i < car_count(); ++i)
            MEM_W(0xBA0, wdc::car::object(i)) = globals::random_seed(rdram);
        if (get(mode) == time_attack) MEM_W(0xB70, wdc::car::object(1)) = 0x88;
        frame.call(cars_build_palettes);
    }

    void reset_race() const {
        set(globals::clear_frames.address, 2);
        set(globals::target_speeds_shown.address, get(mode) == target_speed);
        for (uint32_t enabled : {globals::draw_track.address, globals::draw_props.address, globals::draw_sky.address, globals::draw_cars.address, globals::draw_car_shadows.address, globals::draw_reflections.address}) set(enabled, 1);
        set(globals::draw_tire_marks.address, globals::unknown_7D704(rdram));
        globals::car_detail_steps(rdram) = 1;
        globals::picture_blur(rdram) = 0;
        set(globals::small_cars.address, 0);
        set(globals::clear_scene.address, 0);
        set(globals::track_material_threshold.address, 8);
        frame.call(scenes_reset);
        set(globals::next_high_resolution_scenes.address, 0);
        const gpr display = globals::shown_display(rdram);
        if (int32_t(MEM_W(4, display)) >= 241 || int32_t(MEM_W(0, display)) >= 321) frame.call(display_change_mode_and_wait, 1);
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
            globals::car_detail_steps(rdram) = 0;
        } else if (kind == credits) {
            globals::picture_blur(rdram) = 0xC0;
            globals::car_detail_steps(rdram) = 0;
        } else if (kind >= intro && kind <= last_demo) {
            if (kind == intro) {
                globals::car_detail_steps(rdram) = 0;
                set(globals::intro_cameras.address, 0);
            }
        } else {
            demonstration = get(replay) != 0 || globals::option_resolution(rdram) == 'L';
        }
        const bool single = shows_track_only() || kind == time_attack || get(replay) != 0;
        frame.call(scene_request_layout, int32_t(demonstration), single ? 1 : get(humans));
    }

    // Each player has a main view and a mirror.
    void open_views() const {
        int32_t kind = 3;
        if (get(mode) != information) {
            const int32_t chosen = globals::option_weather(rdram);
            if (chosen == 0) kind = 1;
            else if (chosen == 1) kind = 0;
        }
        const auto background = [&](gpr view) {
            const gpr colors = record();
            frame.call(scene_set_background_color, view, int(MEM_BU(0x20, colors)), int(MEM_BU(0x21, colors)), int(MEM_BU(0x22, colors)));
        };
        const auto show = [&](gpr view, int32_t hud) {
            MEM_W(0x2E8, view) = hud;
            MEM_W(0x2EC, view) = 0;
        };
        for (int32_t player = 0; player < 2; ++player) {
            set(globals::player_cars.address + uint32_t(player) * 4, player);
            const gpr view = scene(player * 2), mirror = scene(player * 2 + 1), car = wdc::car::object(player);
            frame.call(scene_turn_to_car, view, car);
            frame.call(scene_choose_view, view, kind);
            frame.call(chase_camera_turn, ADD32(view, 0x11C), 0.0f);
            show(view, 1);
            frame.call(scene_choose_view, mirror, 2);
            frame.call(scene_turn_to_car, mirror, car);
            show(mirror, 0);
            background(view);
            background(mirror);
        }
        if (get(mode) == information) show(scene(0), 0);
    }

    void start_cars() const {
        for (int32_t i = 0; i < car_count(); ++i) {
            const gpr car = wdc::car::object(i);
            frame.call(car_find_unsimulated_ground, car);
            frame.call(car_find_driving_line_place, car);
            const bool automatic = i >= int32_t(globals::race_human_count(rdram)) || get(mode) == target_speed;
            MEM_W(0xAC8, car) = automatic;
            if (automatic) MEM_B(0x189C, car) = MEM_BU(0x189C, car) & 0xFE;
            frame.call(driver_start, car);
        }
    }

    void load() const {
        print_setup();
        set(globals::race_steps.address, -1);
        frame.call(random_set_seed, 0x1794DF);
        frame.call(heap_free_all);
        frame.call(display_select_mode, 1);
        frame.call(frame_arena_allocate, get(mode) == two_player ? 0x60000 : 0x40000, 0x3C000, 0x8000);

        globals::race_car_count(rdram) = get(cars);
        globals::race_human_count(rdram) = get(humans);
        globals::cars_simulated(rdram) = get(mode) != ending && get(mode) != ending_gt1;
        if (get(mode) == information) globals::race_human_count(rdram) = globals::race_car_count(rdram) = 1;
        open_controllers();

        frame.call(track_reserve_memory, globals::track, 0x145000);
        load_cars();
        load_track();
        place_cars();
        reset_race();
        choose_layout();
        open_views();

        frame.call(scene_set_course_mirrored, get(mirrored));
        frame.call(scene_reapply_layout);
        frame.call(glow_load_textures);
        frame.call(input_worker_start, address(input_callback), 1);
        frame.call(race_sounds_reset);
        set(globals::race_held.address, 0);
        frame.call(hud_load_race);
        frame.call(drivers_load_race_plans);
        start_cars();
        frame.call(race_setup_standings, globals::race_standings, get(laps));
        set(globals::race_results_ready.address, 0);
        if (globals::cars_simulated(rdram) != 0)
            for (int32_t i = 0; i < car_count(); ++i) frame.call(wall_window_start, wdc::car::object(i));

        frame.call(frame_callback_set, address(race_callback));
        frame.call(scene_apply_layout);
        set(globals::race_leaving.address, 0);
        frame.call(countdown_begin);
        globals::race_fade(rdram) = 0xFF;
        globals::race_fade_step(rdram) = -0x18;
        for (int channel = 0; channel < 3; ++channel) MEM_W(channel * 4, globals::race_fade_color) = 0;
        if (shows_track_only() && get(mode) != demo && get(mode) != last_demo) {
            set(globals::cars_held.address, 0);
            set(globals::countdown_seconds_left.address, 0);
            globals::race_fade(rdram) = 0;
        }
        frame.call(scene_restart_track_flights);
        frame.call(pause_panel_setup);
        frame.call(race_setup_texts);
        if (get(mode) == information) globals::race_human_count(rdram) = globals::race_car_count(rdram) = 0;

        // Volumes, from the 0..n menu settings.
        set(globals::effects_volume.address, int32_t(uint32_t(globals::option_effects_volume(rdram)) * 7));
        set(globals::music_volume.address, int32_t(uint32_t(MEM_W(0, globals::options)) * 7));
        frame.call(sound_enable_positional);
        frame.call(race_exit_scene, address(menu_callback));
        const gpr hex = frame.call(heap_free_bytes), decimal = frame.call(heap_free_bytes);
        frame.call(sdk_rmonPrintf_empty, rom_text::free_0x_number_or_number_bytes, hex, decimal);
    }
    recomp_context* ctx() const { return context; }
    recomp_context* context;
};
}

extern "C" void race_load(uint8_t* rdram, recomp_context* ctx) {
    wdc_warp_load(rdram, ctx);
    wdc_apply_custom_grid(rdram);
    const wdc::guest::Frame frame(rdram, ctx, 0x70);
    Loader{rdram, frame, ctx}.load();
}
