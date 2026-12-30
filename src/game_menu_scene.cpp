#include "game_car.h"
#include "game_career_object.h"
#include "game_screen.h"
#include "race_timebase.h"
#include "guest_entries.h"
#include "guest_globals.h"
#include "guest_texts.h"

#include <initializer_list>

extern "C" {
void display_change_mode_and_wait(uint8_t*, recomp_context*); // display mode: change, and wait until the VI shows it
void cartridge_start_delayed_reads(uint8_t*, recomp_context*); // starts the cartridge reads that were put off
void unpack_stream_allocate_buffers(uint8_t*, recomp_context*); // allocates the unpacker's block buffers
void retrace_wait(uint8_t*, recomp_context*); // waits for a retrace
void car_repaint_lamps(uint8_t*, recomp_context*); // car: repaints its lamps when they changed
void scene_update_cameras(uint8_t*, recomp_context*); // scene, repeated: moves its camera
void scene_choose_view(uint8_t*, recomp_context*); // scene, view: choose
void scene_turn_to_car(uint8_t*, recomp_context*); // scene, car: follow
void scene_request_layout(uint8_t*, recomp_context*); // layout, players: ask for a layout of the views
void scenes_reset(uint8_t*, recomp_context*); // resets the four scenes
void aimed_camera_set_target(uint8_t*, recomp_context*); // aimed camera, matrix: what it looks at
void chase_camera_turn(uint8_t*, recomp_context*); // chase camera, angle bits: turn around the car
void chase_camera_set_offset(uint8_t*, recomp_context*); // chase camera, x, y, z bits: offset
void chase_camera_set_distance(uint8_t*, recomp_context*); // chase camera, distance bits
void chase_camera_set_height(uint8_t*, recomp_context*); // chase camera, height bits
void driving_line_place_at(uint8_t*, recomp_context*); // out place, line, segment, part bits: place on the driving line
void memory_fill(uint8_t*, recomp_context*); // address, byte, bytes: fill
void memory_copy(uint8_t*, recomp_context*); // to, from, bytes: copy
void sound_stop_all(uint8_t*, recomp_context*); // stops all sound and music
void frame_arena_allocate(uint8_t*, recomp_context*); // command, packet, shared bytes: allocate the frame arenas
void glow_load_textures(uint8_t*, recomp_context*); // loads the glow textures
void weather_set(uint8_t*, recomp_context*); // weather number: sets it
void input_worker_start(uint8_t*, recomp_context*); // callback, divider: start the input worker
void car_reset(uint8_t*, recomp_context*); // car: ready to race
void car_set_grid_slot(uint8_t*, recomp_context*); // car, slot: its place on the grid
void car_set_brake_lights(uint8_t*, recomp_context*); // car, on: brake lights
void car_set_reversing_lights(uint8_t*, recomp_context*); // car, on: reversing lights
void car_place_unsimulated_on_ground(uint8_t*, recomp_context*); // car: sets it down on the ground
void car_measure_displacement_and_speed(uint8_t*, recomp_context*); // car: how far it moved and how fast that is
void car_spin_unsimulated_wheels(uint8_t*, recomp_context*); // car: rolls the wheels
void car_pose_unsimulated_wheels(uint8_t*, recomp_context*); // car: poses the wheels
void car_store_pose_before_sample(uint8_t*, recomp_context*); // car: remembers its pose
void car_find_unsimulated_ground(uint8_t*, recomp_context*); // car: finds the ground under it
void car_find_driving_line_place(uint8_t*, recomp_context*); // car: finds its place on the driving line
void car_shadow_make_models(uint8_t*, recomp_context*); // car: readies its model
void car_load_by_model_number(uint8_t*, recomp_context*); // car, model, palette, preview: load
void track_restart_moving_parts(uint8_t*, recomp_context*); // track: scenery
void track_choose_course(uint8_t*, recomp_context*); // track, course: select
void track_load_by_number(uint8_t*, recomp_context*); // track, number: load
void track_reserve_memory(uint8_t*, recomp_context*); // track, bytes: reserve
void heap_free_bytes(uint8_t*, recomp_context*); // free heap bytes
void heap_free_all(uint8_t*, recomp_context*); // frees every allocation
void heap_allocate(uint8_t*, recomp_context*); // bytes: allocate
void menu_load_screen(uint8_t*, recomp_context*); // loads the front end's screen
void menu_load_background_scene(uint8_t*, recomp_context*); // loads the track and cars behind the menus
void screen_allocate_memory(uint8_t*, recomp_context*); // screen: allocate everything the menus draw with
void screen_setup(uint8_t*, recomp_context*); // screen: load the art and set up the page
void screen_show_first_title(uint8_t*, recomp_context*); // screen: first start after power on
void screen_menu(uint8_t*, recomp_context*); // screen: its menu
void menu_car_preview(uint8_t*, recomp_context*); // menu: its car preview
void car_preview_place_cars(uint8_t*, recomp_context*); // car preview: moves the shown car and the camera
void sdk_osWritebackDCacheAll(uint8_t*, recomp_context*); // writes the whole data cache back
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
}

// The scene behind the menus: a track with three cars on it, which the car
// preview (src/game_car_preview.cpp) moves, repaints and films. Loading it and
// the front end's screen after power on or a race, and moving it once for each
// input sample. src/game_menu_frame.cpp runs the menus themselves. Game thread.
namespace {
using namespace wdc::screen;
namespace records = wdc::career;

constexpr int intro = 0x11;                         // race mode, ends on a white picture

constexpr int menu_cars = 3, players = 2;
constexpr int car_bytes = 0xD800;                   // of model and textures; its address is the car's first word
constexpr int lit = 0x9FC;                          // car, s32: a scene of the last frame lit it
constexpr int track_bytes = 600000, menu_track = 10; // the oval
constexpr int driving_line = 0x5C;                  // track data, u32

// Every player has a view and a mirror, two scenes. The menus draw only the first.
constexpr uint32_t player_scenes = 0x2830;
constexpr int chase_camera = 0x11C, chasing = 3;    // scene field, view
gpr view(int player) { return address(globals::scenes.address + uint32_t(player) * player_scenes); }
gpr camera(int player) { return ADD32(view(player), chase_camera); }

constexpr uint32_t shown_parts[] = {globals::draw_track.address, globals::draw_props.address, globals::draw_sky.address, globals::draw_cars.address, globals::draw_car_shadows.address, globals::draw_reflections.address};
constexpr gpr menu_frame = address(entry::menu_run_frame);

// Two pictures of 320 by 480, 16 bits a pixel. The menus' display mode is 3.
constexpr int row_bytes = 640, picture_bytes = 480 * row_bytes, menu_display = 3;

void each_car(uint8_t* rdram, const Frame& frame, std::initializer_list<recomp_func_t*> steps) {
    for (int32_t i = 0; i < int32_t(globals::race_car_count(rdram)); ++i)
        for (recomp_func_t* step : steps) frame.call(step, wdc::car::object(i));
}

// Changes to the menus' display mode, with nothing left of the last scene in
// either picture. After the introduction that is its white picture between
// black bars, which the title page fades from.
void open_display(uint8_t* rdram, const Frame& frame) {
    if (int32_t(MEM_W(4, globals::shown_display(rdram))) >= 480) return;
    const auto fill = [&](int32_t from, int value, int32_t bytes) {
        frame.call(memory_fill, ADD32(globals::frame_buffers(rdram), from), value, bytes);
    };
    if (globals::next_race_kind(rdram) != intro) {
        fill(0, 0, 2 * picture_bytes);
        frame.call(sdk_osWritebackDCacheAll);
        frame.call(display_change_mode_and_wait, menu_display);
        return;
    }
    // The first picture is still shown while the second is painted.
    constexpr int bar = 121 * row_bytes, lower_bar = 359 * row_bytes;
    fill(picture_bytes, 0, bar);
    fill(picture_bytes + bar, 0xFF, 239 * row_bytes);
    fill(picture_bytes + lower_bar, 0, bar);
    frame.call(sdk_osWritebackDCacheAll);
    frame.call(display_change_mode_and_wait, menu_display);
    const gpr first = globals::frame_buffers(rdram);
    frame.call(memory_copy, first, ADD32(first, picture_bytes), picture_bytes);
    frame.call(sdk_osWritebackDCacheAll);
}
}

// menu_car_preview_camera(out address): the camera the car preview works with.
extern "C" void menu_car_preview_camera(uint8_t* rdram, recomp_context* ctx) {
    const gpr out = ctx->r4;
    wdc_require_guest_range(out, 4, 4);
    MEM_W(0, out) = camera(0);
}

// menu_leave(): leaves the menus after the current frame.
extern "C" void menu_leave(uint8_t* rdram, recomp_context*) { globals::menu_active(rdram) = 0; }

// menu_load_screen(): loads the front end's screen. After power on it opens
// the title page and leaves it for the introduction at once.
extern "C" void menu_load_screen(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(sound_stop_all);
    globals::high_resolution(rdram) = 1;
    frame.call(screen_allocate_memory, globals::menu_screen);
    frame.call(sdk_rmonPrintf_empty, rom_text::hey); // "hey\n"
    if (globals::menu_power_on(rdram) != 0) {
        frame.call(sdk_rmonPrintf_empty, rom_text::there); // "there\n"
        frame.call(screen_show_first_title, globals::menu_screen);
        globals::menu_power_on(rdram) = 0;
        frame.call(memory_copy, globals::next_race, globals::introduction_race_setup, int(records::RaceSetup::bytes));
        globals::menu_active(rdram) = 0;
    }
    frame.call(screen_setup, globals::menu_screen);
}

// menu_load_background_scene(): loads the scene behind the menus: the track, three cars
// of the first model, and cameras 4 units behind two of them. Waits for the
// first input sample.
extern "C" void menu_load_background_scene(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    const auto cars = [&]() -> int32_t { return globals::race_car_count(rdram); };
    globals::race_car_count(rdram) = menu_cars;
    frame.call(track_reserve_memory, globals::track, track_bytes);
    for (int32_t i = 0; i < cars(); ++i) {
        const gpr car = wdc::car::object(i);
        MEM_W(0, car) = frame.call(heap_allocate, car_bytes);
        frame.call(car_load_by_model_number, car, 0, 0, 0);
        frame.call(car_shadow_make_models, car);
    }
    frame.call(track_load_by_number, globals::track, menu_track);
    frame.call(track_choose_course, globals::track, 0);
    frame.call(weather_set, 0);
    frame.call(track_restart_moving_parts, globals::track);
    for (int32_t i = 0; i < cars(); ++i) {
        const gpr car = wdc::car::object(i);
        frame.call(car_set_grid_slot, car, cars() - i - 1);
        frame.call(car_reset, car);
    }

    globals::unknown_8059C(rdram) = 0;
    for (uint32_t part : shown_parts) MEM_W(0, address(part)) = 1;
    globals::draw_tire_marks(rdram) = 0;
    frame.call(scenes_reset);
    open_display(rdram, frame);
    globals::high_resolution_scenes(rdram) = 0;
    globals::next_high_resolution_scenes(rdram) = 1;
    frame.call(scene_request_layout, 3, 1); // letterboxed, one player

    for (int player = 0; player < players; ++player) {
        MEM_W(player * 4, globals::player_cars) = player;
        frame.call(scene_turn_to_car, view(player), wdc::car::object(player));
        frame.call(scene_choose_view, view(player), chasing);
        frame.call(chase_camera_turn, camera(player), 1.55f);
        frame.call(chase_camera_set_offset, camera(player), 0.0f, 1.8f, 0.0f);
        frame.call(chase_camera_set_distance, camera(player), 4.0f);
        frame.call(chase_camera_set_height, camera(player), 2.0f);
    }
    frame.call(aimed_camera_set_target, camera(0), globals::menu_blank_matrix);
    frame.call(glow_load_textures);
    frame.call(input_worker_start, 0, 0);
    while (globals::samples_waiting(rdram) == 0) frame.call(retrace_wait);
    frame.call(driving_line_place_at, globals::menu_start_place, int32_t(MEM_W(driving_line, globals::track(rdram))), 0, 0.0f);
}

// menu_work_between_frames(): runs while no graphics task reads the last frame's
// data, like race_before_swap in a race. Repaints the lamps of the cars that were
// drawn and starts the cartridge reads that were put off.
extern "C" void menu_work_between_frames(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    for (int32_t i = 0; i < int32_t(globals::race_car_count(rdram)); ++i)
        if (const gpr car = wdc::car::object(i); MEM_W(lit, car) != 0) frame.call(car_repaint_lamps, car);
    frame.call(cartridge_start_delayed_reads);
}

// menu_move_scene(): moves the cars, by way of the car preview, and the
// camera for one input sample. Nothing is simulated.
extern "C" void menu_move_scene(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    each_car(rdram, frame, {car_store_pose_before_sample});
    for (int player = 0; player < players; ++player)
        for (recomp_func_t* lights : {car_set_brake_lights, car_set_reversing_lights})
            frame.call(lights, wdc::car::object(MEM_W(player * 4, globals::player_cars)), 0);
    frame.call(car_preview_place_cars, frame.call(menu_car_preview, frame.call(screen_menu, globals::menu_screen)));
    each_car(rdram, frame, {car_find_unsimulated_ground, car_place_unsimulated_on_ground, car_measure_displacement_and_speed, car_spin_unsimulated_wheels, car_pose_unsimulated_wheels, car_find_driving_line_place});
    frame.call(scene_update_cameras, view(0), 0);
}

// menu_open(): the scene callback that opens the menus: frees what the
// last scene held, loads the menus' own and hands the frames to menu_run_frame.
extern "C" void menu_open(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    frame.call(heap_free_all);
    frame.call(frame_arena_allocate, 0x38000, 0x38000, 0x8000);
    frame.call(unpack_stream_allocate_buffers);
    frame.call(menu_load_background_scene);
    globals::profiler_shown(rdram) = 0;
    frame.call(menu_load_screen);
    const gpr hexadecimal = frame.call(heap_free_bytes), decimal = frame.call(heap_free_bytes);
    frame.call(sdk_rmonPrintf_empty, rom_text::free_0x_number_or_number_bytes_2, hexadecimal, decimal); // "Free: 0x%08x or %d bytes\n"
    globals::cars_simulated(rdram) = 0;
    globals::unknown_94F90(rdram) = 0;
    globals::frame_callback(rdram) = menu_frame;
}
