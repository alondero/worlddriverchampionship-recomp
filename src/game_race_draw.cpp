#include "game_car.h"
#include "guest_memory.h"
#include "race_display.h"

extern "C" {
void swap_call_once(uint8_t*, recomp_context*); // function to run before the next picture is swapped in: set
void cartridge_start_delayed_reads(uint8_t*, recomp_context*); // starts the cartridge reads that were put off
void car_repaint_lamps(uint8_t*, recomp_context*); // car: repaints its lamps
void scene_queue_geometry(uint8_t*, recomp_context*); // scene: first pass, geometry
void scene_draw_nodes(uint8_t*, recomp_context*); // scene: second pass, display list
void cars_forget_light_positions(uint8_t*, recomp_context*); // lets every car's lights be placed anew
void sound_requests_reset(uint8_t*, recomp_context*); // sounds: begin frame
void sound_requests_assign_voices(uint8_t*, recomp_context*); // sounds: give voices to this frame's requests
void frame_begin_scene_list(uint8_t*, recomp_context*); // begins the BOSS command list
void frame_run_scene_list(uint8_t*, recomp_context*); // starts the RSP on it
void frame_request_full_clears(uint8_t*, recomp_context*); // clears the whole picture in the next 3 frames
void frame_fill_picture(uint8_t*, recomp_context*); // red, green, blue: clears the picture
void frame_blend_rectangle(uint8_t*, recomp_context*); // left, top, right, bottom, red, green, blue, alpha: blends over it
void frame_set_scissor(uint8_t*, recomp_context*); // left, top, width, height: scissor
void frame_begin_list(uint8_t*, recomp_context*); // picks the picture to draw in; begins the display list
void frame_submit(uint8_t*, recomp_context*); // finishes the frame's lists and submits them
void frame_count_race_frame(uint8_t*, recomp_context*); // counts down the frames that clear the picture
void course_object_move_joints(uint8_t*, recomp_context*); // course object, seconds: move its parts
void animation_texture_advance(uint8_t*, recomp_context*); // animated texture, seconds: advance
void color_cycle_apply_palette(uint8_t*, recomp_context*); // colour cycle, seconds: advance
void pause_panel_update(uint8_t*, recomp_context*); // pause panel: update
void pause_panel_hook_empty(uint8_t*, recomp_context*); // pause panel: begin drawing
void pause_panel_draw(uint8_t*, recomp_context*); // pause panel: draw
void results_update_hook_empty(uint8_t*, recomp_context*); // race texts: update
void results_draw_hook_empty(uint8_t*, recomp_context*); // race texts: begin drawing
void race_draw_text(uint8_t*, recomp_context*); // race texts: draw
void countdown_play_sounds(uint8_t*, recomp_context*); // countdown: its sounds
void countdown_draw(uint8_t*, recomp_context*); // countdown: draw on the active scene
}

// Drawing a race: the order of a whole frame, and what moves on the track by
// itself. src/game_race_frame.cpp calls these. Game thread.
namespace {
using namespace wdc::guest;

constexpr uint32_t scenes = 0x800ABE40, scene_bytes = 0x1418;
constexpr gpr scene_count = address(0x8007E574), car_count = address(0x80080D90); // s32
constexpr gpr display = address(0x8007D75C);                     // descriptor: s32 width, height
constexpr gpr clear_frames = address(0x8007EDBC);                // s32, frames that still clear the whole picture
constexpr gpr fade = address(0x8007DF48), fade_color = address(0x8007DF50); // s32 0..255; s32 red, green, blue
constexpr gpr before_swap = address(0x8000A240);
constexpr int drawn = 0x9FC;                                     // car, s32: a scene of the last frame lit it

// Track data. Each list is a u32 address and an s32 count.
constexpr gpr track = address(0x800821B0);
struct List { int items, count, stride; };
constexpr List animated_textures{0x16C, 0x170, 0x30}, course_objects{0x2FC, 0x300, 0x28}, color_cycles{0x380, 0x37C, 0x10};

void advance(uint8_t* rdram, const Frame& frame, const List& list, recomp_func_t* function, float seconds) {
    for (int32_t i = 0; i < int32_t(MEM_W(list.count, MEM_W(0, track))); ++i)
        frame.call(function, ADD32(MEM_W(list.items, MEM_W(0, track)), i * list.stride), seconds);
}
}

// race_before_swap(): runs while no graphics task reads the last frame's data.
// Repaints the lamps of the cars that were drawn, and starts the texture reads
// that the track's animations asked for.
extern "C" void race_before_swap(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    for (int32_t i = 0; i < int32_t(MEM_W(0, car_count)); ++i)
        if (MEM_W(drawn, wdc::car::object(i)) != 0) frame.call(car_repaint_lamps, wdc::car::object(i));
    frame.call(cartridge_start_delayed_reads);
    frame.call(pause_panel_update);
    frame.call(results_update_hook_empty);
}

// race_draw_frame(): draws a frame of the race and submits it, then gives the
// voices to the sounds that the cars asked for while they were drawn. At a
// display's rate the picture shows the race between two samples.
extern "C" void race_draw_frame(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    const auto each_scene = [&](recomp_func_t* draw, recomp_func_t* countdown) {
        for (int32_t i = 0; i < int32_t(MEM_W(0, scene_count)); ++i) {
            frame.call(draw, address(scenes + uint32_t(i) * scene_bytes));
            frame.call(countdown);
        }
    };
    const auto width = [&] { return int32_t(MEM_W(0, MEM_W(0, display))); };
    const auto height = [&] { return int32_t(MEM_W(4, MEM_W(0, display))); };
    const auto color = [&](int channel) { return int32_t(MEM_W(channel * 4, fade_color)); };

    frame.call(swap_call_once, before_swap);
    frame.call(cars_forget_light_positions);
    frame.call(sound_requests_reset);
    wdc::race_display::begin_drawing(rdram);
    frame.call(frame_begin_scene_list);
    each_scene(scene_queue_geometry, countdown_play_sounds);
    frame.call(pause_panel_hook_empty);
    frame.call(results_draw_hook_empty);
    frame.call(frame_run_scene_list);

    frame.call(frame_begin_list);
    if (MEM_W(0, clear_frames) != 0) {
        frame.call(frame_set_scissor, 0, 0, width(), height());
        frame.call(frame_fill_picture, 0, 0, 0);
    }
    each_scene(scene_draw_nodes, countdown_draw);
    frame.call(pause_panel_draw);
    frame.call(race_draw_text);
    if (MEM_W(0, fade) != 0) {
        frame.call(frame_set_scissor, 0, 0, width(), height());
        frame.call(frame_blend_rectangle, 0, 0, width(), height(), color(0), color(1), color(2), int32_t(MEM_W(0, fade)));
        // A coloured fade also covers what no scene draws over again.
        if (color(0) != 0 || color(1) != 0 || color(2) != 0) frame.call(frame_request_full_clears);
    }
    frame.call(frame_submit);
    wdc::race_display::finish_drawing(rdram, ctx);
    frame.call(frame_count_race_frame);
    frame.call(sound_requests_assign_voices);
}

// race_advance_animated_textures(f12 seconds): advances the track's animated textures.
extern "C" void race_advance_animated_textures(uint8_t* rdram, recomp_context* ctx) {
    const float seconds = ctx->f12.fl;
    advance(rdram, Frame(rdram, ctx, 0x28), animated_textures, animation_texture_advance, seconds);
}

// race_move_course_objects(f12 seconds): moves the parts of the course objects.
extern "C" void race_move_course_objects(uint8_t* rdram, recomp_context* ctx) {
    const float seconds = ctx->f12.fl;
    advance(rdram, Frame(rdram, ctx, 0x28), course_objects, course_object_move_joints, seconds);
}

// race_advance_color_cycles(f12 seconds): turns the track's colour cycles, palettes
// whose colours take each other's place.
extern "C" void race_advance_color_cycles(uint8_t* rdram, recomp_context* ctx) {
    const float seconds = ctx->f12.fl;
    advance(rdram, Frame(rdram, ctx, 0x28), color_cycles, color_cycle_apply_palette, seconds);
}
