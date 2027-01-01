// Differential test for every body in src/native_functions.h that
// tests/oracle/oracle.cpp does not already verify.
//
// The original ROM code runs twice, translated by the pinned recompiler: with
// no port edits (stock) and with the hooks it carried before recovery
// (frozen). The native body must make the same calls with the same arguments,
// stack depth and visible memory, and leave the same RDRAM and preserved
// registers. Callees are recorded, never run: each scribbles over the o32
// caller-saved registers, writes its documented outputs and returns a seeded
// value, so a body that relies on anything else diverges.
#undef NDEBUG
#include "guest_globals.h"
#include "game_audio.h"
#include "game_camera.h"
#include "game_cheats.h"
#include "game_driving.h"
#include "game_framerate.h"
#include "game_grid.h"
#include "game_hud.h"
#include "game_laps.h"
#include "game_visibility.h"
#include "game_warp.h"
#include "guest_call.h"
#include "native_functions.h"
#include "rumble.h"

#include <cassert>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#define X(name) extern "C" void stock_##name(uint8_t*, recomp_context*); \
    extern "C" void frozen_##name(uint8_t*, recomp_context*);
#include "recovered_entries.inc"
#undef X
extern "C" void wdc_warp_load(uint8_t*, recomp_context*);
extern "C" int wdc_camera_top_down(uint8_t*, uint64_t, uint32_t*, uint32_t*);

namespace {
using wdc::guest::address;
constexpr uint32_t ram_bytes = 0x800000;
constexpr uint32_t objects = 0x80200000, objects_bytes = 0x40000;
constexpr uint32_t stack_top = 0x807A0000, stack_low = stack_top - 0x1000;
constexpr uint32_t car_records = objects + 0x8000, team_records = objects + 0x8800, event_records = objects + 0x9000;
constexpr uint32_t track_records = objects + 0xA000, menu = objects + 0x6000;
constexpr uint32_t commands = 0x80220000, packets = 0x80238000;
// Everything a scenario may set up or a body may write. A write outside these
// windows survives into the full comparison at the end of each function.
constexpr std::pair<uint32_t, uint32_t> windows[] = {
    {0x80000000, 0x100000}, {objects, objects_bytes}, {stack_low, 0x2000},
    {globals::track_section_list.address - 0x80, 0x1100}};

struct Random {
    uint64_t state;
    uint32_t next() {
        state += 0x9E3779B97F4A7C15ull;
        uint64_t z = state;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return uint32_t(z >> 31);
    }
    int32_t range(int32_t low, int32_t high) { return low + int32_t(next() % uint32_t(high - low + 1)); }
    bool chance(int percent) { return range(0, 99) < percent; }
    float real(float low, float high) { return low + (high - low) * float(next() >> 8) / float(1 << 24); }
    template <typename T, std::size_t N> T pick(const T (&values)[N]) { return values[next() % N]; }
};

struct Guest {
    uint8_t* rdram;
    void word(uint32_t at, uint32_t value) { MEM_W(0, address(at)) = value; }
    void half(uint32_t at, uint32_t value) { MEM_H(0, address(at)) = value; }
    void byte(uint32_t at, uint32_t value) { MEM_B(0, address(at)) = value; }
    void real(uint32_t at, float value) { word(at, std::bit_cast<uint32_t>(value)); }
    uint32_t word(uint32_t at) { return MEM_W(0, address(at)); }
    float real(uint32_t at) { return std::bit_cast<float>(word(at)); }
    void noise(Random& random, uint32_t at, uint32_t bytes) {
        for (uint32_t i = 0; i < bytes; i += 4) word(at + i, random.next());
    }
    void reals(Random& random, uint32_t at, int count, float low, float high) {
        for (int i = 0; i < count; ++i) real(at + i * 4, random.real(low, high));
    }
};

struct Call {
    std::string name;
    uint32_t stack;
    std::vector<uint32_t> arguments;
    uint64_t memory;
    bool operator==(const Call&) const = default;
};
struct Stop {};

using Watch = std::vector<std::pair<uint32_t, uint32_t>>;
struct Scenario {
    const char* name;
    recomp_func_t *stock, *frozen, *native;
    // Prepares registers and memory; the same seed prepares every variant.
    std::function<void(Random&, Guest, recomp_context&)> prepare;
    Watch watch{};
    // Guest state a callee may change behind the body's back.
    std::function<void(Random&, Guest)> disturb{};
    enum Result { Nothing, Integer } result = Nothing;
    bool matches_stock = true; // false where the port changes order on purpose
    unsigned seeds = 300; // more for bodies with many branches
};

// State of the variant that is running.
const Scenario* scenario;
uint64_t seed;
std::vector<Call> calls;
std::string_view switch_off_after; // callee at which switched_cheat goes off
wdc::cheats::Cheat switched_cheat;
bool compare_stock;
bool tight_arena;
uint32_t indirect_target;

struct Callee {
    int arguments;
    // Writes documented outputs and returns v0; the default is noise.
    std::function<uint32_t(Random&, Guest, recomp_context&)> effect{};
    bool port_only = false; // host service the original does not call
    int floats = 0; // leading arguments in f12 and f14, not a0 and a1
    unsigned vectors = 0; // mask of the arguments that point to a float32 vector it reads
    int components = 3;
    int glyphs = -1; // index of an argument that points to a glyph string
};
uint32_t arena_block(Random& random) { return objects + 0x30000 + uint32_t(random.range(0, 0xFF)) * 0x80; }
uint32_t display_record(Random& random) { return objects + 0x1000 + uint32_t(random.range(0, 7)) * 0x10; }
void vector_out(Random& random, Guest guest, gpr at) {
    guest.reals(random, uint32_t(at), 3, -500.0f, 500.0f);
}
const std::map<std::string, Callee, std::less<>>& callees() {
    static const auto boolean = [](Random& random, Guest, recomp_context&) { return uint32_t(random.chance(60)); };
    static const auto small = [](Random& random, Guest, recomp_context&) { return uint32_t(random.range(0, 3)); };
    static const auto block = [](Random& random, Guest, recomp_context&) { return arena_block(random); };
    static const auto real = [](Random& random, Guest, recomp_context& ctx) {
        ctx.f0.fl = random.real(-1000.0f, 1000.0f);
        return random.next();
    };
    static const auto unit = [](Random& random, Guest, recomp_context& ctx) {
        ctx.f0.fl = random.real(-1.0f, 1.0f);
        return random.next();
    };
    static const auto vector = [](Random& random, Guest guest, recomp_context& ctx) {
        vector_out(random, guest, ctx.r4);
        return random.next();
    };
    static const auto copy = [](Random& random, Guest guest, recomp_context& ctx) {
        for (int i = 0; i < 12; i += 4) guest.word(uint32_t(ctx.r4) + i, guest.word(uint32_t(ctx.r5) + i));
        return random.next();
    };
    // Flat vectors keep their height; exact zeros select the fallbacks.
    static const auto flat = [](Random& random, Guest guest, recomp_context& ctx) {
        for (int i = 0; i < 8; i += 4) guest.real(uint32_t(ctx.r4) + i, random.chance(40) ? 0.0f : random.real(-9.0f, 9.0f));
        return random.next();
    };
    static const auto car = [](Random& random, Guest, recomp_context&) { return car_records + random.range(0, 36) * 20; };
    static const auto team = [](Random& random, Guest, recomp_context&) { return team_records + random.range(0, 15) * 40; };
    static const auto event = [](Random& random, Guest, recomp_context&) { return event_records + random.range(0, 20) * 112; };
    static const auto track = [](Random& random, Guest, recomp_context&) { return track_records + random.range(0, 58) * 8; };
    // Teams 3 and 10 have their own texts.
    static const auto id = [](Random& random, Guest guest, recomp_context& ctx) {
        return random.chance(60) ? guest.word(uint32_t(ctx.r4)) : uint32_t(random.pick({3, 10, 5})); };
    static const std::map<std::string, Callee, std::less<>> table{
        {"display_select_descriptor", {1}}, {"swap_call_once", {1}}, {"retrace_wait", {0}},
        {"scene_queue_geometry", {1}}, {"scene_draw_nodes", {1}}, {"cars_forget_light_positions", {0}}, {"vec3_rotate_around_axis", {3, vector, false, 0, 5}},
        {"matrix_transform_point", {3, vector, false, 0, 3}}, {"vec2_angle", {2, real, false, 2}},
        {"segments_crossing_point", {5, [](Random& random, Guest guest, recomp_context& ctx) {
            guest.real(guest.word(uint32_t(ctx.r29) + 0x10), random.real(0.0f, 1.0f));
            return uint32_t(random.range(0, 2)); }, false, 0, 15}},
        {"vec3_negate", {2, vector, false, 0, 2}}, {"vec3_add", {3, vector, false, 0, 6}},
        {"vec3_add_scaled", {4, vector, false, 0, 6}}, {"vec3_subtract_in_place", {2, vector, false, 0, 2}}, {"vec3_cross", {3, vector, false, 0, 6}},
        {"vec3_blend", {4, vector, false, 0, 3}}, {"vec3_normalize_in_place", {1, vector, false, 0, 1}}, {"vec2_copy", {2, flat, false, 0, 2, 2}},
        {"vec2_subtract", {3, flat, false, 0, 6, 2}}, {"vec2_scale_in_place", {2, flat, false, 0, 1, 2}}, {"vec2_blend", {4, flat, false, 0, 3, 2}},
        {"vec2_normalize_in_place", {1, flat, false, 0, 1, 2}}, {"vec2_normalize", {2, flat, false, 0, 2, 2}}, {"matrix_level", {3}},
        {"ground_find_start_polygon", {2}}, {"car_sound_request_echo", {1}}, {"car_sound_request_tires", {1}}, {"car_sound_request_engine_or_event", {4}},
        {"view_volume_prepare", {0}}, {"view_volume_test_box", {3, boolean}}, {"frame_begin_scene_list", {0}}, {"frame_run_scene_list", {0}},
        {"frame_fill_picture", {3}}, {"frame_begin_list", {0}}, {"profiler_draw_bar", {0}}, {"input_remove_hidden_actions", {1}},
        {"input_take_oldest_sample", {0, boolean}}, {"scene_memory_copy_matrix", {1, block}}, {"music_advance_tick", {0}},
        {"voice_empty_idle_mix_plan", {0}}, {"voice_find_sample_in_ram", {3, block}}, {"voice_start_mix_block", {2}}, {"voice_add_to_mix_block", {5}},
        {"voice_add_loop_second_part", {3}}, {"rumble_update_driving", {4}}, {"menu_handle_buttons", {0}}, {"menu_move_scene", {0}},
        {"menu_fade_title_to_demo", {1}}, {"menu_fade_to_race", {0}}, {"menu_fade_title_in_from_black", {0}}, {"menu_fade_title_in_from_white", {0}},
        {"menu_leave_for_race", {0}}, {"screen_update", {1}},
        {"screen_transition_frame", {1, [](Random& random, Guest, recomp_context&) { return uint32_t(random.range(0, 14)); }}},
        {"screen_page", {1, [](Random& random, Guest, recomp_context&) { return uint32_t(random.pick({0x2D, 0x2D, 0x2C, 0})); }}},
        {"screen_draw_page", {1}}, {"career_load_built_in_replay", {2}}, {"sdk_guScaleF", {4}},
        {"wdc::warp::leave_menu", {0, {}, true}}, {"wdc_warp_race", {0, {}, true}},
        {"display_descriptor_address", {1, [](Random& random, Guest, recomp_context&) { return display_record(random); }}},
        {"display_request_mode", {1, [](Random& random, Guest guest, recomp_context&) {
            guest.word(0x8007D758, display_record(random)); return random.next(); }}},
        {"display_select_mode", {1}}, {"rumble_forbid_changes", {0}}, {"rumble_permit_changes", {0}}, {"frame_callback_set", {1}},
        {"cartridge_read", {4}}, {"cartridge_unpacked_size", {1}}, {"unpack_offer_memory", {2}}, {"cartridge_unpack_file", {3}},
        {"input_take_press", {2, boolean}}, {"replay_end_recording", {1}}, {"replay_end_playback", {1}}, {"race_car_has_finished", {1, boolean}},
        {"race_draw_frame", {0}}, {"race_simulate_sample", {1}}, {"replay_read_controls", {1}}, {"race_advance_animated_textures", {1, {}, false, 1}},
        {"race_move_course_objects", {1, {}, false, 1}}, {"race_advance_color_cycles", {1, {}, false, 1}}, {"replay_record_play_or_hold_sample", {1, boolean}},
        {"race_is_over", {0, boolean}}, {"scene_make_mirror", {2}}, {"scene_place", {5}}, {"scene_set_plain_background", {2}},
        {"scene_set_visible", {2}}, {"scenes_begin_frame", {0}}, {"scene_set_draw_range", {2}}, {"camera_set_lens_factor", {2}},
        {"chase_camera_set_layout_offset", {4}}, {"chase_camera_set_layout_distance_scale", {2}},
        {"triangle_blend_colors", {8, [](Random& random, Guest guest, recomp_context& ctx) {
            for (int i = 0; i < 3; ++i) guest.byte(guest.word(uint32_t(ctx.r29) + 0x1C) + i, random.chance(20) ? 0 : random.next());
            return random.next(); }, false, 0, 15}},
        {"vec3_add_scaled_in_place", {3, vector, false, 0, 3}}, {"rotation_scale", {2}}, {"matrix_copy", {2}},
        {"course_voices_update_all", {0}}, {"reflection_make_texture_coordinates", {1}}, {"rsp_leave_idle", {0}}, {"glow_set_display_size", {1}},
        {"input_read_pads_now", {1}}, {"input_worker_end", {0}}, {"scene_memory_reflecting_model_reference", {1, block}}, {"car_shadow_place_and_shape", {3}},
        {"boot_set_missing_controller_warning", {0}}, {"boot_set_wrong_console_warning", {0}}, {"boot_set_no_pak_question", {0}}, {"boot_ask_no_pak", {0, small}},
        {"boot_set_new_pak_notice", {0}}, {"boot_show_new_pak_notice", {0, boolean}}, {"boot_show_warning", {1, boolean}}, {"pak_manager_repair_pak", {0}},
        {"boot_ask_damaged_pak", {0, small}}, {"pak_manager_read_notes_in_view", {0}}, {"pak_manager_run", {0, boolean}},
        {"boot_check_pak_room", {0, boolean}}, {"boot_ask_no_pak_room", {0, small}}, {"pak_manager_select_first_pak", {0}},
        {"pak_manager_scan_ports", {0, [](Random& random, Guest, recomp_context&) { return random.pick({0u, 1u, 1u, 0x100u}); }}},
        {"heap_free_all", {0}}, {"pause_menu_handle_input", {0}}, {"pause_apply_at_frame_start", {0}}, {"results_handle_buttons", {0}},
        {"results_update_at_frame_start", {0}}, {"results_open", {0}}, {"countdown_sample", {0}}, {"font_load_letters", {5}},
        {"image_set_size_and_format", {4}}, {"image_set_palette", {2}}, {"image_get_texels", {1}}, {"image_set_texels", {2}}, {"image_set_hires_row_height", {2}},
        {"rdp_wait", {0}}, {"display_unblank", {0}}, {"frame_callback_is_set", {1, [](Random& random, Guest, recomp_context&) { return uint32_t(random.chance(75)); }}},
        {"stick_dead_zone_and_curve", {2, real}}, {"gearbox_select_gear", {2}}, {"steering_update_angle", {3}},
        {"engine_update_speed_and_torque", {4, real, false, 1}}, {"memory_fill", {3}}, {"vec3_from_fixed_point", {2, vector}},
        {"rsp_matrix_move", {3}}, {"sound_stop_all", {0}}, {"model_transform_rigid_points", {1}}, {"profiler_end_frame", {0}},
        {"scene_memory_matrices", {1, block}}, {"draw_memory_display_list", {1, block}}, {"scene_memory_placed_models", {2, block}},
        {"scene_memory_model_reference", {1, block}},
        {"career_car_model", {1, [](Random& random, Guest, recomp_context&) { return uint32_t(random.range(0, 34)); }}},
        {"career_car_by_model", {2}},
        {"osRecvMesg_recomp", {3}}, {"osViSetMode_recomp", {1}}, {"osViSetSpecialFeatures_recomp", {1}},
        {"osViSwapBuffer_recomp", {1}},
        {"osViGetCurrentFramebuffer_recomp", {0, [](Random& random, Guest guest, recomp_context&) {
            return random.chance(60) ? guest.word(0x8007D750) : random.next(); }}},
        {"wdc_ai_get_length", {0}}, {"wdc_ai_get_status", {0}}, {"wdc_ai_set_buffer", {2}},
        {"wdc_motor_init", {3, small}}, {"wdc_motor_start", {1}}, {"wdc_motor_stop", {1}},
        {"wdc::rumble::refresh", {0, {}, true}},
        {"graphics_wait_task", {0}}, {"car_request_palette", {1}}, {"scene_append_draw", {2}},
        {"affine_multiply_in_place", {2}},
        {"rotation_from_angles", {4, [](Random& random, Guest guest, recomp_context& ctx) {
            guest.reals(random, uint32_t(ctx.r4), 12, -1.0f, 1.0f); return random.next(); }}},
        {"vec3_rotate_back", {3, vector}},
        {"memory_copy", {3, [](Random& random, Guest guest, recomp_context& ctx) {
            for (uint32_t i = 0; i < uint32_t(ctx.r6); i += 4) guest.word(uint32_t(ctx.r4) + i, guest.word(uint32_t(ctx.r5) + i));
            return random.next(); }}},
        {"vec3_copy", {2, copy}}, {"vec3_add_in_place", {2, copy}}, {"vec3_dot", {2, [](Random& random, Guest, recomp_context& ctx) {
            // Whole units often, so range checks meet their exact bounds.
            ctx.f0.fl = random.chance(50) ? float(random.range(-1, 13) * 24) : random.real(-1000.0f, 1000.0f);
            return random.next(); }}},
        {"vec3_subtract", {3, vector, false, 0, 6}},
        {"vec3_distance_squared", {2, [](Random& random, Guest, recomp_context& ctx) {
            ctx.f0.fl = random.chance(10) ? 147456.0f : random.real(0.0f, 400000.0f); return random.next(); }}},
        {"course_voice_place", {2}}, {"course_voice_assign_request", {2}}, {"course_sound_request", {1}},
        {"sound_requests_sort", {0}}, {"course_voices_silence", {0}}, {"course_voices_retire_unclaimed", {0}}, {"course_voice_move_with_request", {2}},
        {"sound_request_choose_voice", {4, [](Random& random, Guest guest, recomp_context& ctx) {
            for (gpr out : {ctx.r5, ctx.r6, ctx.r7}) guest.half(uint32_t(out), random.chance(50) ? -1 : random.range(0, 23));
            return random.next(); }}},
        {"model_transform_articulated_points", {2}}, {"rsp_end_job_with_signal", {0}}, {"frame_show_coverage", {0}},
        {"frame_set_scissor", {4}}, {"frame_describe_task", {2}}, {"profiler_start_span", {5}},
        {"profiler_open_span_color", {1}}, {"profiler_return_to_color", {2}}, {"input_attach_records", {1}}, {"scene_memory_articulated_model_reference", {1}},
        {"scene_memory_node", {1, block}}, {"draw_memory_triangles", {1, block}}, {"car_load_by_model_number", {4, boolean}},
        {"heap_allocate", {1, block}},
        {"rumble_effects_stop", {0}}, {"ticker_draw", {1}}, {"text_set_color", {4}}, {"career_car_name", {1}},
        {"career_car_paint", {1}}, {"career_car_model", {1}}, {"career_driver_name", {1}}, {"career_track_course", {1}},
        {"career_track_id", {1}}, {"career_track_layout", {1}}, {"career_track_direction", {1}}, {"career_track_laps", {1}},
        {"career_track_best_race", {1, real}}, {"career_track_set_qualified", {2}}, {"career_event_id", {1, small}},
        {"career_event_current_track", {1}}, {"career_event_current_round", {1, [](Random& random, Guest, recomp_context&) { return random.chance(40) ? 0 : random.next(); }}}, {"career_event_qualifying_time", {1, real}},
        {"career_gt1_events_offered", {1, boolean}}, {"career_gt1_teams_offered", {1, boolean}}, {"career_driver", {1}},
        {"career_current_event", {1}}, {"career_select_track", {2}}, {"image_set_color", {4}},
        {"image_get_color", {2, [](Random& random, Guest guest, recomp_context& ctx) {
            for (int i = 0; i < 3; ++i) guest.byte(uint32_t(ctx.r5) + i, random.next());
            return random.next(); }}},
        {"image_draw", {5}}, {"image_draw_part_of_width", {5}}, {"image_draw_in_tiles", {6}}, {"sdk_osWritebackDCacheAll", {0}},
        {"sdk_rmonPrintf_empty", {1}}, {"osCreateMesgQueue_recomp", {3}}, {"osCreateThread_recomp", {6}},
        {"osSendMesg_recomp", {3}}, {"osSpTaskLoad_recomp", {1}}, {"osStartThread_recomp", {1}},
        {"wdc_compare_string", {2, small}}, {"wdc_sp_start_task", {1}},
        {"wdc_savestate_tick", {0, {}, true}}, {"wdc_render_dispatcher_tick", {0, {}, true}},
        {"wdc_wait_for_preview_reload", {0, {}, true}},
        // Race texts.
        {"frame_request_full_clears", {0}}, {"results_go_to_next_page", {0}}, {"text_set_game", {3}}, {"text_pixel_width", {1, small}},
        {"text_draw_centered", {3}}, {"text_draw_right_aligned", {3}}, {"career_event_is_last_round", {1, boolean}}, {"career_standings_car", {2}},
        // Scene cameras. Following a car and changing the view leave their mark.
        {"race_leave", {0}}, {"camera_move_to_point", {2, {}, false, 0, 2}}, {"camera_set_view_angle", {2}}, {"chase_camera_turn", {2}},
        {"chase_camera_go_behind_target", {1}}, {"aimed_camera_measure_target_distance", {1}}, {"aimed_camera_turn_to_point", {2, {}, false, 0, 2}}, {"aimed_camera_turn_to_target", {1}},
        {"trackside_camera_zoom", {1}}, {"matrix_look_at_point", {4, {}, false, 0, 14}},
        {"path_place_at", {6, [](Random& random, Guest guest, recomp_context& ctx) {
            guest.reals(random, uint32_t(ctx.r4), 16, -500.0f, 500.0f); return random.next(); }}},
        {"vec3_negate_in_place", {1, vector, false, 0, 1}}, {"vec3_scale_in_place", {2, vector, false, 0, 1}},
        {"vec3_direction_between", {3, vector, false, 0, 6}},
        {"scene_choose_view", {2, [](Random& random, Guest guest, recomp_context& ctx) {
            if (uint32_t(ctx.r5) < 9) guest.word(uint32_t(ctx.r4) + 0x74, uint32_t(ctx.r5));
            return random.next(); }}},
        {"scene_turn_to_car", {2, [](Random& random, Guest guest, recomp_context& ctx) {
            guest.word(uint32_t(ctx.r4) + 0x2E0, uint32_t(ctx.r5)); return random.next(); }}},
        // Race HUD.
        {"math_table_sine", {1, unit, false, 1}}, {"math_table_cosine", {1, unit, false, 1}},
        {"sprite_draw_part", {8}}, {"sprite_draw_whole", {4}}, {"sprite_end_drawing", {1}}, {"hud_draw_time", {5}},
        {"hud_text_width", {1, [](Random& random, Guest, recomp_context&) { return uint32_t(random.range(2, 61)); }, false, 0, 0, 3, 0}},
        {"hud_draw_text", {4, {}, false, 0, 0, 3, 1}}, {"hud_draw_centered_text", {4, {}, false, 0, 0, 3, 1}}, {"hud_choose_view_contents", {1, small}},
        // Race loading.
        {"display_change_mode_and_wait", {1}}, {"recording_setup_recorder", {4}}, {"recording_rewind_recorder", {1}}, {"recording_start", {1}}, {"replay_start_playback", {1}},
        {"drivers_load_race_plans", {0}}, {"driver_start", {1}}, {"race_setup_standings", {2}}, {"smoke_setup_car", {2}}, {"race_exit_scene", {1}},
        {"scene_set_background_color", {4}}, {"scene_restart_track_flights", {0}}, {"scene_set_course_mirrored", {1}}, {"scene_request_layout", {2}}, {"scene_reapply_layout", {0}},
        {"scenes_reset", {0}}, {"random_set_seed", {1}}, {"wall_window_start", {1}}, {"race_sounds_reset", {0}}, {"sound_enable_positional", {0}},
        {"glow_load_textures", {0}}, {"weather_set", {1}}, {"hud_load_race", {0}}, {"car_reset", {1}}, {"car_set_grid_slot", {2}},
        {"car_find_unsimulated_ground", {1}}, {"car_find_driving_line_place", {1}}, {"cars_build_palettes", {0}}, {"car_shadow_make_models", {1}}, {"track_restart_moving_parts", {1}},
        {"track_choose_course", {2}}, {"track_load_by_number", {2}}, {"track_turn_course_around", {1}}, {"track_reserve_memory", {2}}, {"heap_free_bytes", {0}},
        {"pause_panel_setup", {0}}, {"race_setup_texts", {0}}, {"countdown_begin", {0}},
        {"wdc_warp_load", {0, {}, true}}, {"wdc_apply_custom_grid", {0, {}, true}},
        // Menus. Records come from career_records().
        {"input_hide_held_actions", {2, [](Random& random, Guest guest, recomp_context& ctx) {
            guest.word(uint32_t(ctx.r4), guest.word(uint32_t(ctx.r4)) & ~uint32_t(ctx.r5)); return random.next(); }}},
        {"stick_as_dpad", {1, [](Random& random, Guest guest, recomp_context& ctx) {
            guest.word(uint32_t(ctx.r4), random.pick({0x10, 0x10, 1, 4, 5, 0xE, 0x14, 0, 3})); return random.next(); }}},
        {"sound_effect_play", {4}}, {"pause_or_resume_race", {1}}, {"pause_ask_before_leaving", {0}}, {"pause_menu_change_setting", {1}},
        {"text_set_baby", {3}}, {"text_set_small", {4}}, {"text_set_shadow", {2}}, {"career_car_set_paint", {2}}, {"career_car_team_id", {1, small}},
        {"career_car_specification", {1, small}}, {"career_car_engine_text", {1}}, {"career_car_torque_text", {1}}, {"career_car_power_text", {1}}, {"career_car_gearbox_text", {1}},
        {"career_car_wheelbase_text", {1}}, {"career_car_track_width_text", {1}}, {"career_car_weight_text", {1}}, {"career_car_tires_text", {1}}, {"career_car_brakes_text", {1}},
        {"career_car_unlock_rank", {1}}, {"career_car_owner_wants_driver", {1, boolean}}, {"career_team_name", {1}}, {"career_team_id", {1, id}},
        {"career_team_select_car", {2, car}}, {"career_team_set_raced", {2}}, {"career_team_events_finished", {1, small}}, {"career_team_set_events_finished", {2}},
        {"career_driver_rank_from_points", {1, small}}, {"career_track_is_qualified", {1, boolean}}, {"career_event_name", {1}}, {"career_event_best_cup", {1, boolean}},
        {"menu_labels_set_page_lines", {1}}, {"menu_labels_list_teams", {1}}, {"menu_labels_list_career_teams", {1}}, {"menu_labels_list_courses", {1}}, {"car_preview_show_another", {4}},
        {"car_preview_phase", {1, [](Random& random, Guest, recomp_context&) { return uint32_t(random.pick({3, 3, 3, 0, 1})); }}},
        {"car_preview_request_car", {3}}, {"car_preview_move_on_to_car", {2}}, {"track_panel_draw", {1}}, {"track_panel_show_line", {2}}, {"track_panel_choice", {1, small}},
        {"track_panel_load_venue_track", {1}}, {"pak_page_load_has_ended", {1, boolean}}, {"pak_page_save_has_ended", {1, boolean}}, {"pak_page_open", {1}},
        {"pak_page_confirm_transfer", {1, boolean}}, {"pak_page_previous_slot", {1}}, {"pak_page_next_slot", {1}}, {"pak_page_draw", {1}}, {"career_start_and_apply_name_codes", {2}},
        {"career_retire_from_event", {1}}, {"career_leave_time_attack", {1}}, {"career_leave_arcade_race", {1}}, {"career_leave_versus_race", {1}}, {"career_leave_team_3", {1}},
        {"career_team_10_stopped_lending", {1, boolean}}, {"career_history_with_team_3", {1, small}}, {"career_gt1_just_opened", {1, boolean}}, {"career_set_gt1_just_opened", {2}},
        {"career_collect_team_news", {1}}, {"career_add_joining_news", {2}}, {"career_take_car_and_join_team", {2}}, {"career_own_car", {1, car}}, {"career_driver_is_employed", {1, boolean}},
        {"career_set_driver_employed", {2}}, {"career_own_team_id", {1, [](Random& random, Guest, recomp_context&) { return uint32_t(random.pick({3, 10, 5})); }}},
        {"career_own_team", {1, team}}, {"career_team_by_id", {2, team}}, {"career_clear_entrants", {1}}, {"career_set_current_event", {2}}, {"career_series_event", {2, event}},
        {"career_track_by_id", {2, track}}, {"career_remember_series", {1}}, {"career_return_to_series", {1}}, {"career_start_championship_event", {1}}, {"career_setup_test_drive", {1}},
        {"career_set_first_versus_car", {3}}, {"career_set_second_versus_car", {3}}, {"career_forget_versus_score", {1}}, {"career_setup_versus_race", {1}}, {"career_load_built_in_ghost", {2}},
        {"career_race_ghost", {1}}, {"career_watch_ghost", {1}}, {"career_forget_ghost", {1}}, {"career_has_ghost_to_save", {1, boolean}}, {"career_has_replay_to_save", {1, boolean}},
        {"career_select_quick_race_team", {2}}, {"career_quick_race_team", {1, team}}, {"career_selected_track_id", {1}}, {"career_quick_race_car", {1, car}}, {"career_select_quick_race_car", {2}},
        {"career_setup_win_sequence", {2}}, {"career_setup_credits", {1}}, {"details_open_or_close", {2}}, {"details_draw", {1}}, {"details_fill_for_page", {2}},
        {"details_load_team_helmet_and_logo", {2}}, {"image_load", {2}},
        {"sdk_sprintf", {2, [](Random& random, Guest guest, recomp_context& ctx) {
            for (int i = 0; i < 8; i += 4) guest.word(uint32_t(ctx.r4) + i, random.next());
            return random.next(); }}},
        {"indirect", {0}},
    };
    return table;
}

uint64_t memory_hash(uint8_t* rdram) {
    uint64_t hash = 0xCBF29CE484222325ull;
    for (const auto& [start, bytes] : scenario->watch)
        for (uint32_t i = 0; i < bytes; i += 4) hash = (hash ^ uint32_t(MEM_W(i, address(start)))) * 0x100000001B3ull;
    return hash;
}

void record(uint8_t* rdram, recomp_context* ctx, std::string_view name) {
    const auto found = callees().find(name);
    if (found == callees().end()) {
        std::cerr << scenario->name << ": undocumented callee " << name << '\n';
        std::abort();
    }
    const Callee& callee = found->second;
    if (callee.port_only) {
        if (!compare_stock) calls.push_back({std::string(name), ctx ? uint32_t(ctx->r29) : 0, {}, memory_hash(rdram)});
        return;
    }
    Call call{std::string(name), uint32_t(ctx->r29), {}, memory_hash(rdram)};
    const int arguments = callee.arguments;
    const auto argument = [&](int i) { return i < 4 ? uint32_t((&ctx->r4)[i]) : uint32_t(MEM_W(i * 4, ctx->r29)); };
    for (int i = 0; i < arguments; ++i) call.arguments.push_back(argument(i));
    // A debug print reads one argument for each conversion in its format, and
    // an aligned pair for a double.
    if (name == "sdk_rmonPrintf_empty" || name == "sdk_sprintf") {
        int slot = arguments;
        bool conversion = false;
        for (uint32_t at = argument(arguments - 1); MEM_BU(0, address(at)) != 0; ++at) {
            const char letter = char(MEM_BU(0, address(at)));
            if (letter == '%') conversion = true;
            else if (conversion && std::string_view("dxfcs").find(letter) != std::string_view::npos) {
                conversion = false;
                if (letter == 'f') {
                    slot = (slot + 1) & ~1;
                    call.arguments.push_back(argument(slot++));
                }
                call.arguments.push_back(argument(slot++));
            }
        }
    }
    // A glyph string ends at a null pointer.
    if (callee.glyphs >= 0)
        for (uint32_t at = argument(callee.glyphs), i = 0; i < 9; ++i, at += 4) {
            call.arguments.push_back(MEM_W(0, address(at)));
            if (call.arguments.back() == 0) break;
        }
    if (callee.floats > 0) call.arguments[0] = ctx->f12.u32l;
    if (callee.floats > 1) call.arguments[1] = ctx->f14.u32l;
    for (int i = 0; i < arguments && i < 4; ++i)
        for (int at = 0; (callee.vectors >> i & 1) && at < callee.components * 4; at += 4)
            call.arguments.push_back(MEM_W(at, address(call.arguments[i])));
    if (name == "indirect") call.arguments.push_back(indirect_target);
    calls.push_back(call);
    if (name == switch_off_after) wdc::cheats::set_enabled(switched_cheat, false);
    if (calls.size() > 2500) throw Stop{};

    Random random{seed * 7919 + calls.size() * 104729};
    Guest guest{rdram};
    if (scenario->disturb) scenario->disturb(random, guest);
    const uint32_t result = callee.effect ? callee.effect(random, guest, *ctx) : random.next();
    const float real = ctx->f0.fl;
    // The callee's own home area, then every register o32 lets it destroy.
    for (int i = 0; i < 16; i += 4) MEM_W(i, ctx->r29) = random.next();
    for (int index : {1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 24, 25, 31})
        (&ctx->r0)[index] = address(random.next());
    for (int index = 0; index < 20; ++index) (&ctx->f0)[index].u32l = random.next();
    ctx->hi = random.next();
    ctx->lo = random.next();
    ctx->f0.fl = real;
    ctx->r2 = address(result);
}

std::vector<uint8_t> images[3]; // stock or frozen, native, initial
std::vector<uint8_t> boot;

void copy_windows(std::vector<uint8_t>& to, const std::vector<uint8_t>& from) {
    for (const auto& [start, bytes] : windows)
        std::memcpy(to.data() + (start & 0x7FFFFF), from.data() + (start & 0x7FFFFF), bytes);
}

struct Policies {
    bool cheats[std::size_t(wdc::cheats::Cheat::Count)]{};
    float throttle = 0, brake = 0;
    bool between = false, faster_menus = false, full = false;
    int width = 4, height = 3, distance = 1, laps = 0;
    bool full_track = false, full_cars = false;
};
Policies policies(Random& random) {
    Policies value;
    for (bool& cheat : value.cheats) cheat = random.chance(40);
    value.throttle = random.chance(50) ? random.real(0.0f, 1.0f) : 0.0f;
    value.brake = random.chance(50) ? random.real(0.0f, 1.0f) : 0.0f;
    value.between = random.chance(25);
    value.faster_menus = random.chance(60);
    random.chance(50); // keeps the seeds of the fields below
    value.width = random.pick({4, 16, 32});
    value.height = value.width == 4 ? 3 : 9;
    value.distance = random.pick({1, 2, 5, 8, 16});
    value.laps = random.pick({0, 1, 2, 3, 4, 5, 7, 20});
    value.full_track = random.chance(40);
    value.full_cars = random.chance(40);
    return value;
}
void apply(const Policies& value) {
    for (std::size_t i = 0; i < std::size(value.cheats); ++i)
        wdc::cheats::set_enabled(wdc::cheats::Cheat(i), value.cheats[i]);
    wdc::driving::publish(0, {value.throttle, value.brake});
    wdc::camera::set_output_size(value.width, value.height);
    wdc::visibility::configure(value.full_cars, value.full_track, value.distance);
    wdc::laps::configure(value.laps);
    wdc::framerate::configure(value.faster_menus);
    wdc::framerate::start_worker(0, 0);
    // A picture that falls between two samples.
    wdc::framerate::set_picture(!value.between, 1);
}

recomp_context context(Random& random) {
    recomp_context ctx{};
    for (int i = 1; i < 32; ++i) (&ctx.r0)[i] = address(random.next());
    for (int i = 0; i < 32; ++i) (&ctx.f0)[i].u32l = std::bit_cast<uint32_t>(random.real(-99.0f, 99.0f));
    ctx.f_odd = &ctx.f0.u32h;
    ctx.r29 = address(stack_top);
    return ctx;
}

std::vector<Call> run(recomp_func_t* entry, std::vector<uint8_t>& image, recomp_context& ctx, const Policies& policy) {
    apply(policy);
    calls.clear();
    try { entry(image.data(), &ctx); } catch (const Stop&) {}
    return calls;
}

[[noreturn]] void fail(const char* variant, const std::string& what) {
    std::cerr << scenario->name << " seed " << seed << " differs from " << variant << ": " << what << '\n';
    std::abort();
}
void print(const Call& call) {
    std::cerr << "  " << call.name << std::hex << " sp=" << call.stack << " memory=" << call.memory;
    for (uint32_t argument : call.arguments) std::cerr << ' ' << argument;
    std::cerr << std::dec << '\n';
}

void compare(const char* variant, recomp_func_t* reference, const Policies& policy) {
    Random setup{seed};
    recomp_context want = context(setup);
    for (const auto& [start, bytes] : windows)
        std::memcpy(images[2].data() + (start & 0x7FFFFF), boot.data() + (start & 0x7FFFFF), bytes);
    Guest(images[2].data()).noise(setup, objects, objects_bytes);
    scenario->prepare(setup, Guest{images[2].data()}, want);
    recomp_context got = want;
    copy_windows(images[0], images[2]);
    copy_windows(images[1], images[2]);
    const auto wanted = run(reference, images[0], want, policy);
    want.f_odd = got.f_odd = nullptr;
    got.f_odd = &got.f0.u32h;
    const auto made = run(scenario->native, images[1], got, policy);

    for (std::size_t i = 0; i < std::max(wanted.size(), made.size()); ++i) {
        if (i < wanted.size() && i < made.size() && wanted[i] == made[i]) continue;
        std::cerr << "call " << i << " of " << wanted.size() << " / " << made.size() << '\n';
        if (i < wanted.size()) print(wanted[i]);
        if (i < made.size()) print(made[i]);
        fail(variant, "calls");
    }
    // The body's own frame and argument home area are not guest results.
    std::memset(images[0].data() + (stack_low & 0x7FFFFF), 0, stack_top + 16 - stack_low);
    std::memset(images[1].data() + (stack_low & 0x7FFFFF), 0, stack_top + 16 - stack_low);
    for (const auto& [start, bytes] : windows) {
        if (!std::memcmp(images[0].data() + (start & 0x7FFFFF), images[1].data() + (start & 0x7FFFFF), bytes)) continue;
        for (uint32_t i = 0; i < bytes; i += 4) {
            const uint32_t a = Guest{images[0].data()}.word(start + i), b = Guest{images[1].data()}.word(start + i);
            if (a != b) {
                std::cerr << std::hex << start + i << ": " << a << " / " << b << std::dec << '\n';
                fail(variant, "memory");
            }
        }
    }
    if (calls.size() > 2500) return; // stopped inside an endless loop
    for (int index : {16, 17, 18, 19, 20, 21, 22, 23, 28, 29, 30, 31})
        if ((&want.r0)[index] != (&got.r0)[index]) fail(variant, "r" + std::to_string(index));
    for (int index = 20; index < 32; ++index)
        if ((&want.f0)[index].u64 != (&got.f0)[index].u64) fail(variant, "f" + std::to_string(index));
    if (scenario->result == Scenario::Integer && want.r2 != got.r2) fail(variant, "v0");
}

// Frame arena cursors for bodies that may add placement packets. A full arena
// makes every optional packet a no-op, which is how stock behaviour is compared.
void arena(Guest guest) {
    guest.word(0x8007ED84, commands);
    guest.word(0x8007FE74, tight_arena ? commands + 0x40 : packets);
}
const Watch arena_watch{{0x8007ED84, 4}, {0x8007FE74, 4}};

// Pak packers, progression and race setup: never shown a session cheat.
constexpr uint32_t accessor_callers[] = {
    0x800648D0, 0x8006491C, 0x80064B44, 0x80064B88, 0x80064840, 0x80064888, 0x80056A88, 0x800681FC,
};
void accessor(Random& random, Guest guest, recomp_context& ctx) {
    const uint32_t record = objects + 0x1000;
    ctx.r4 = address(record);
    ctx.r31 = address(random.pick(accessor_callers));
    guest.word(record, random.range(-1, 60));
    if (random.chance(50)) guest.word(record, random.range(5, 13));
    guest.word(record + 8, random.range(-1, 36));
    guest.word(record + 0x50, random.range(-1, 21));
    for (uint32_t at : {0x4u, 0x5u, 0x10u, 0x4Cu, 0x10FDu, 0x10FEu, 0x10FFu})
        if (random.chance(70)) guest.byte(record + at, 0);
    if (random.chance(50)) guest.byte(record, 0);
    if (random.chance(50)) guest.byte(record + 1, 0);
    guest.word(record + 0x14, random.range(0, 4));
    guest.word(record + 0x1060, random.range(0, 9));
    ctx.r5 = address(uint32_t(random.range(-2, 12)));
}

void menu_globals(Random& random, Guest guest) {
    guest.word(0x80099AF0, random.range(0, 2));
    guest.word(0x80099828, random.pick({7, 8, 17, 19, 21, 28, 31, 37, 6, 38, 12}));
}
void sound_globals(Random& random, Guest guest) {
    guest.byte(0x8007E834, random.range(0, 31));
    guest.byte(0x8007E838, random.next());
    const int bank = random.range(0, 1);
    guest.byte(0x8007E844, bank);
    guest.half(0x8007E858, random.chance(80));
    guest.half(0x8007E868, random.chance(40) ? -1 : random.range(0, 200));
    guest.word(0x8007E570, objects + 0x400);
    // A short list of requests that point at source records.
    uint32_t request = 0;
    for (int i = random.range(0, 6); i > 0; --i) {
        const uint32_t next = request;
        request = objects + 0x2000 + i * 0x40;
        guest.word(request, objects + 0x3000 + i * 0x40);
        guest.half(request + 8, random.pick({0, 5, 6, 6, 3}));
        guest.word(request + 0x10, next);
        guest.half(objects + 0x3000 + i * 0x40 + 4, random.range(-1, 3));
    }
    guest.word(0x8007E860, request);
    guest.noise(random, 0x800B1BD0, 0x500);
    guest.noise(random, 0x800B2280, 0x38 * 24);
    for (int i = 0; i < 24; ++i) guest.half(0x800B2280 + i * 0x38 + 4, random.range(-1, 3));
}

void swap_globals(Random& random, Guest guest) {
    for (uint32_t at = 0x8007D74C; at <= 0x8007D760; at += 4) guest.word(at, objects + 0x100 * random.range(0, 5));
    guest.word(0x8007D764, random.chance(60) ? guest.word(0x8007D760) : objects + 0x700);
    guest.word(0x8007D768, random.chance(50));
    guest.word(0x8007D76C, random.chance(15));
    guest.word(0x8007D770, random.chance(50) ? random.range(1, 9) : 0);
    guest.word(0x8007D844, random.chance(30) ? 0x80001000 : 0);
    guest.word(0x8007D84C, random.next());
    guest.word(0x8007EDB8, random.chance(85));
    guest.word(0x8007FE10, random.chance(50));
    guest.word(0x800AAA30, random.range(0, 1));
    guest.word(0x800AAA38, 1);
}
void blend_globals(Random& random, Guest guest) {
    const uint32_t mode = objects + 0x100;
    guest.word(0x8007D75C, mode);
    guest.word(0x8007D760, random.chance(85) ? mode : mode + 0x40);
    guest.word(mode, random.pick({320, 640}));
    guest.word(mode + 4, random.pick({240, 480, 237, 1, 3}));
    guest.word(mode + 0x10, random.pick({320, 640, 336, 1024, 7, 2}));
    guest.word(0x8007D750, 0x80300000 + random.range(0, 99) * 64);
    guest.word(0x8007E0AC, random.chance(60) ? random.next() : 0);
    guest.word(0x8007ED84, commands);
}
void audio_globals(Random& random, Guest guest) {
    for (int i = 0; i < 10; ++i) guest.word(0x800D59B0 + i * 4, random.range(0, 31));
    for (int i = 0; i < 32; ++i) {
        guest.byte(0x800D5910 + i, random.chance(50) ? random.next() : 0);
        guest.word(0x800D5930 + i * 4, random.chance(10) ? random.next() : random.range(0, 4));
    }
    guest.byte(0x8009289C, random.range(3, 255));
    guest.word(0x800928C0, random.range(0, 0xFFF) * 4);
}

void mix_globals(Random& random, Guest guest) {
    guest.word(0x800927A0, random.chance(50));
    guest.word(0x800928B4, random.range(0, 1));
    guest.byte(0x8007E850, random.pick({4, 6, 8}));
    for (uint32_t plan = 0; plan < 2; ++plan) {
        guest.word(0x800928B8 + plan * 4, random.chance(10) ? random.range(0x25, 0x27) : random.range(0, 4));
        for (int i = 0; i < 6; ++i) {
            const uint32_t block = 0x800D5B58 + plan * 17760 + i * 444;
            guest.half(block, random.range(1, 128));
            guest.half(block + 2, random.chance(40) ? 0x4000 - random.range(-3, 128) * 4 : random.range(0, 0xF7F) * 4);
            for (int voice = 0; voice < 10; ++voice) {
                guest.word(block + 8 + voice * 0x1C, random.chance(50) ? 0 : random.range(1, 0x30000));
                guest.half(block + 0x128 + voice * 0x10, random.chance(50) ? 0 : random.range(1, 128));
            }
        }
    }
    for (int voice = 0; voice < 10; ++voice) {
        const uint32_t at = 0x800D47B0 + voice * 0x60;
        guest.word(at + 8, random.range(0, 9000));
        guest.word(at + 0x10, random.chance(30) ? 0 : random.chance(5) ? random.next() | 0x80000000 : random.range(1, 0x28000));
        guest.word(at + 0x28, random.chance(60) ? guest.word(at + 8) + random.range(-3, 300) : random.range(0, 9000));
        guest.word(at + 0x2C, random.range(0, 3));
        guest.half(at + 0x54, random.pick({0, 0, 1, 2, 3, -1}));
        // The original revives an exhausted voice, which the port keeps stopped.
        if (compare_stock && guest.word(at + 8) >= guest.word(at + 0x28)) guest.half(at + 0x54, random.pick({0, 2, -1}));
    }
}
void submit_globals(Random& random, Guest guest) {
    // It runs the recovered blend, audio, mixer and swap bodies too.
    mix_globals(random, guest);
    swap_globals(random, guest);
    audio_globals(random, guest);
    blend_globals(random, guest);
    guest.word(0x8007D824, random.chance(30));
    guest.word(0x8007D840, random.chance(50) ? 0x80001000 : 0);
    guest.word(0x8007ED84, commands + random.range(0, 100) * 8);
    guest.word(0x8007ED88, commands);
    guest.word(0x8007ED90, random.range(0, 0x8000));
    guest.word(0x8007ED94, random.range(0, 1));
    guest.word(0x8007FD30, random.range(0, 1));
    guest.word(0x8007FE74, packets + random.range(0, 999));
    guest.word(0x800B3830, packets);
    guest.word(0x800B3834, packets + 0x100);
}
// The port asks how large the models are and what is left of the first pass's
// memory before it queues a thing, see src/game_scene_room.h. Here everything
// has room, as the ROM assumes; wdc_scene_room covers the rest.
constexpr uint32_t empty_model = objects + 0x3F000;
void scene_room(Guest guest) {
    guest.word(0x8007ED40, commands);
    guest.word(0x8007FE70, packets);
    for (uint32_t at = 0; at < 0x40; at += 4) guest.word(empty_model + at, 0);
}
void empty_props(Guest guest, uint32_t table, int count) {
    for (int i = 0; i < count; ++i) guest.word(table + i * 0x10, empty_model);
}
void empty_car_models(Guest guest, uint32_t car) {
    const uint32_t model = guest.word(car);
    guest.word(model + 0xF4, empty_model);
    for (int i = 0; i < 8; ++i) guest.word(model + 0x2C4 + i * 0x10, empty_model);
    for (uint32_t shadow : {0x65Cu, 0x694u}) guest.word(car + shadow, empty_model);
}
void track_globals(Random& random, Guest guest) {
    scene_room(guest);
    const uint32_t scene = objects + 0x300, track = objects + 0x800, path = objects + 0x900;
    guest.word(0x8007DF70, random.chance(95));
    guest.word(0x8007E570, scene);
    guest.word(scene + 0x7C, random.chance(40) ? random.range(1, 3) : 0);
    guest.word(scene + 0x1400, random.range(0, 2));
    guest.word(scene + 0x2E0, objects + 0x4000);
    guest.word(objects + 0x4000 + 0x3C4, random.chance(85) ? path : 0);
    guest.word(objects + 0x4000 + 0x3C8, random.range(0, 5));
    guest.word(0x8007E574, random.range(0, 4));
    guest.word(0x8007E580, random.range(0, 3));
    guest.word(0x8007E594, random.chance(70) ? objects + 0x700 : 0);
    guest.word(0x8007E930, random.range(0, 8));
    guest.word(0x8007ED6C, objects + 0x500);
    guest.word(0x8007ED40, commands);
    guest.word(0x8007ED68, random.next());
    for (int i = 0; i < 100; ++i) guest.word(globals::track_section_list.address + i * 4, objects + 0x10000); // the last frame's
    guest.word(0x800821B0, track);
    guest.word(0x800821B8, random.range(0, 4));
    for (int i = 0; i < 5; ++i) {
        guest.half(objects + 0x724 + i * 4, random.range(0, 3));
        guest.half(objects + 0x726 + i * 4, random.range(0, 5));
        guest.word(objects + 0x880 + i * 4, path);
    }
    guest.word(track + 0x4C, objects + 0x880);
    guest.word(track + 0x34, objects + 0xC00);
    for (int i = 0; i < 6; ++i)
        guest.half(path + i * 24 + 0x3E, random.chance(40) ? 0x8000 | random.range(0, 7) : random.range(0, 11) | random.pick({0, 0x7000}));
    guest.word(path + 0x20, objects + 0xB00);
    for (int i = 0; i < 8; ++i) guest.half(objects + 0xB00 + i * 2, random.chance(15) ? 0xFFFF : random.range(0, 11));
    // A lap of twelve linked sections.
    for (int i = 0; i < 12; ++i) {
        const uint32_t at = objects + 0x10000 + i * 0x40, model = objects + 0x11000 + i * 0x10;
        guest.word(objects + 0xC00 + i * 4, random.chance(95) ? at : 0);
        guest.word(at, objects + 0x10000 + (i + 1) % 12 * 0x40);
        guest.word(at + 4, objects + 0x10000 + (i + 11) % 12 * 0x40);
        guest.word(at + 8, model);
        guest.word(at + 0x18, objects + 0x12000 + i * 0x100);
        for (uint32_t range : {0x1Cu, 0x1Du}) guest.byte(at + range, random.chance(70) ? random.range(0, 9) : random.range(10, 40));
        guest.byte(at + 0x1E, random.range(0, 3));
        guest.byte(at + 0x1F, random.range(0, 2));
        guest.word(at + 0x20, objects + 0x13000 + i * 0x100);
        empty_props(guest, objects + 0x12000 + i * 0x100, 3);
        guest.word(model + 4, random.range(8, 99));
    }
}

void layout_globals(Random& random, Guest guest, bool settled = false) {
    for (int i = 0; i < 8; ++i) {
        const uint32_t display = objects + 0x1000 + i * 0x10;
        guest.word(display, random.pick({320, 640, 512, 319}));
        guest.word(display + 4, random.pick({240, 480, 237}));
        guest.word(display + 8, random.pick({320, 321, 640}));
        guest.word(display + 0xC, random.pick({240, 241, 480}));
    }
    guest.word(0x8007D758, random.chance(85) ? display_record(random) : 0);
    for (auto [now, next, value] : {std::array<uint32_t, 3>{0x8007E578, 0x8007E57C, uint32_t(random.pick({0, 1, 1, 3}))},
             {0x8007E580, 0x8007E584, uint32_t(random.range(1, 2))}, {0x8007E5B4, 0x8007E5B8, uint32_t(random.range(0, 1))}}) {
        guest.word(next, value);
        guest.word(now, random.chance(70) ? value : random.range(0, 3));
    }
    // The port drops the ROM's overscan margins, so the original is compared
    // only while no layout is applied.
    if (settled && compare_stock) {
        guest.word(0x8007D758, display_record(random));
        for (uint32_t at : {0x8007E578u, 0x8007E580u, 0x8007E5B4u}) guest.word(at, guest.word(at + 4));
    }
    guest.word(0x8007EDC0, random.range(0, 2));
    for (int i = 0; i < 4; ++i) guest.word(0x800ABE40 + i * 0x1418 + 0x74, random.range(0, 1));
}
// Everything one car's sound events read.
void car_sound_globals(Random& random, Guest guest, uint32_t car, uint32_t index) {
    sound_globals(random, guest);
    guest.byte(0x8007E834, random.chance(95) ? random.range(0, 31) : 32);
    for (int player = 0; player < 2; ++player) guest.word(0x800ABE30 + player * 4, random.chance(70) ? index : random.range(0, 3));
    guest.word(0x80092CC8, random.chance(30));
    guest.word(car + 0x2F4, random.chance(70) ? objects + 0x100 : 0);
    for (uint32_t at : {0x188u, 0x290u}) guest.word(car + at, random.chance(75) ? random.range(-1, 1) : random.range(1, 0x9000));
    guest.half(car + 0xA0E, random.chance(50) ? int(guest.word(car + 0x188)) - random.range(18, 23) : random.range(0, 200));
    guest.word(car + 0xDE4, random.range(0, 6));
    guest.half(car + 0xA0C, random.chance(20) ? random.range(30, 33) : random.chance(50) ? int(guest.word(car + 0xDE4)) : random.range(-1, 6));
    guest.half(car + 0xA06, random.chance(30) ? -1 : random.range(0, 15));
    const float forces[] = {0.0f, 0.0f, 0.5f, 1.0f, -1.0f, 2.0f, -2.0f, guest.real(0x8009A9D8)};
    guest.real(car + 0xF10, random.pick(forces));
    guest.real(car + 0xF14, random.pick(forces));
    guest.half(0x8007E878, random.range(0, 4));
    for (int i = 0; i < 6; ++i) guest.real(0x800B21C0 + i * 4, random.pick(forces));
    for (int i = -1; i < 16; ++i) {
        guest.half(0x800B20D0 + i * 12 + 4, random.chance(50) ? random.range(0x43, 0x4E) : random.next());
        guest.half(0x800B20D0 + i * 12 + 6, random.range(0, 5));
        guest.word(0x800B20D0 + i * 12, 0); // no view has requested it yet: see check_second_view
    }
    guest.word(car + 0xAC8, random.chance(20));
}
void car_draw_globals(Random& random, Guest guest, uint32_t car, uint32_t index) {
    const uint32_t scene = objects + 0x300, path = objects + 0x900, model = objects + 0x17000;
    car_sound_globals(random, guest, car, index);
    guest.word(0x8007E570, scene);
    guest.word(scene + 0x7C, random.chance(20) ? 1 : 0);
    guest.word(car, model);
    empty_car_models(guest, car);
    guest.word(car + 0x3C4, random.chance(80) ? path : 0);
    guest.word(car + 0x3C8, random.range(0, 5));
    guest.word(car + 0x2F4, random.chance(80) ? objects + 0x15000 : 0);
    guest.word(car + 0x2F8, objects + 0x15100);
    guest.word(objects + 0x15108, objects + 0x16000);
    for (int i = 0; i < 3; ++i) guest.half(objects + 0x15000 + i * 2, random.range(0, 40));
    guest.word(objects + 0x15008, random.next());
    guest.real(car + 0x624, random.chance(80) ? random.real(0.0f, 60.0f) : random.pick({-1.5f, -1.6f, 0.0f, 1.0f, 32.0f, 32.5f, 200.0f, 201.0f, 900.0f}));
    // On the edge of the view now and then: depth 32, a slope of 1.
    const bool edge = random.chance(10);
    if (edge) guest.real(car + 0x624, 32.0f);
    if (edge) guest.real(objects + 0x57C, 1.0f);
    guest.real(car + 0x628, edge ? random.pick({37.0f, -37.0f, 38.0f, -38.0f}) : random.real(-12.0f, 12.0f));
    guest.real(car + 0x630, random.chance(30) ? random.pick({140.0f, 140.5f}) : random.real(0.0f, 280.0f));
    guest.word(car + 0x9FC, random.chance(50));
    for (int i = 0; i < 3; ++i) guest.byte(car + 0x9B8 + i, random.chance(20) ? 0 : random.next());
    guest.word(car + 0x9BC, random.pick({0, 100, 0xE1, 0xE2, 0xFF}));
    guest.word(car + 0xB68, random.chance(4));
    guest.word(scene + 0x2E0, random.chance(20) ? car : objects + 0x4000);
    guest.word(objects + 0x4000 + 0x3C4, path);
    guest.word(scene + 0x74, random.range(0, 3));
    guest.real(scene + 0x60, 200.0f);
    guest.real(scene + 0x98, random.chance(50) ? random.real(1.0f, 60.0f) : random.real(1.0f, 1200.0f));
    guest.word(scene + 0x70, random.chance(50) ? random.pick({0x20, 0x40, 0x80, 0x100, 0x120, 0x1C0}) : random.pick({0, 0, 0, 0x400, 0x400, 0x200}));
}
void car_view_globals(Random& random, Guest guest) {
    track_globals(random, guest);
    const uint32_t track = guest.word(0x800821B0);
    guest.word(track + 0x304, random.next());
    guest.real(objects + 0x57C, random.real(0.5f, 1.5f));
    guest.word(0x8007E920, random.pick({0, 4, 12, 12, 12}));
    for (int i = 0; i < 12; ++i) guest.word(globals::track_section_list.address + i * 4, objects + 0x10000 + i * 0x40);
    guest.word(0x8007D7F4, random.chance(80));
    guest.word(0x8007D808, random.chance(95));
    guest.word(0x8007DF78, random.chance(60));
    guest.word(0x8007E8D0, random.chance(30));
    guest.word(0x8007E8D4, random.next());
    guest.word(0x8007F748, random.chance(85));
    guest.word(0x800923E8, random.chance(50));
}
void race_globals(Random& random, Guest guest) {
    submit_globals(random, guest);
    layout_globals(random, guest, true);
    guest.word(0x8007FE14, random.chance(90));
    guest.word(0x8007D794, random.chance(25));
    guest.word(0x8007DF94, random.range(0, 2));
    guest.word(0x8007DF44, random.chance(60));
    guest.word(0x8007DF48, random.pick({-1, 0, 30, 62, 63, 64, 0xFD, 0xFE, 0xFF, 0xFF}));
    guest.word(0x8007DF4C, random.pick({0, 0, 1, 2, -40, 24}));
    guest.word(0x8007E0A8, random.next());
    guest.noise(random, 0x8007DF50, 12);
    guest.word(0x8007E0AC, random.range(0, 255));
    guest.word(0x8007E530, random.next());
    guest.real(0x800B75F0, random.pick({0.0f, 1.0f / 30, 1.0f / 60, -1.0f / 30}));
    guest.word(0x80099970, random.range(-1, 9));
    guest.word(0x80099974, random.range(-1, 9));
    guest.word(0x80092CB0, random.chance(20));
    guest.word(0x800923E4, random.pick({5, 3, 8}));
    guest.word(0x8007DDF4, random.range(0, 6));
    guest.word(0x80080D90, random.range(0, 6));
    guest.word(0x800821B0, objects + 0x800);
    const float lap = random.real(100.0f, 4000.0f), race_length = lap * float(guest.word(0x8007DDF4));
    guest.real(objects + 0x860, lap);
    for (int i = 0; i < 6; ++i) {
        const uint32_t car = 0x800BA7F0 + i * 0x18A0;
        guest.word(0x8007DDB0 + i * 4, 0x800BA7F0 + random.range(0, 5) * 0x18A0 + random.pick({0, 0, 4}));
        guest.real(car + 0x3A4, random.chance(50) ? 0.0f : random.real(0.0f, 80.0f));
        guest.real(car + 0xA28, random.chance(20) ? race_length : random.real(0.0f, 9000.0f));
        guest.real(car + 0xAC0, random.chance(20) ? 0.0f : random.real(0.0f, 400.0f));
    }
}

// A chase camera that follows a target matrix, clear of the car's own walls.
void chase_globals(Random& random, Guest guest, uint32_t camera, uint32_t target) {
    guest.reals(random, camera, 0x108 / 4, -40.0f, 40.0f);
    guest.reals(random, target, 0x10, -40.0f, 40.0f);
    guest.word(camera + 0x80, target);
    guest.word(camera + 0xF8, random.chance(30));
    guest.word(0x8007DF40, random.chance(80));
    for (uint32_t car : {0x800BA7F0u, 0x800BC090u}) {
        const int first = random.range(0, 49);
        guest.word(car + 0xF18, first);
        guest.word(car + 0xF1C, (first + random.range(0, 3)) % 50);
    }
}
void scene_camera_globals(Random& random, Guest guest, uint32_t scene) {
    const uint32_t track = objects + 0x800, line = objects + 0x900, script = objects + 0x700;
    const uint32_t keys = objects + 0x5000, points = objects + 0x5400;
    guest.word(0x8007D848, random.chance(80) ? 0x8000C560 : 0x8004E950);
    guest.word(0x800923E4, random.pick({3, 4, 4, 5, 0x11, 0x11, 0x11, 0x11}));
    guest.word(0x8007DF44, random.chance(30));
    guest.word(0x8007E0AC, random.pick({0, 0, 1, 0x50, 0xBE, 0xBF, 0xC0, 0xC1, 0xC2}));
    guest.word(0x8007E598, random.pick({0, 1, 13, 14, 14, 15, 15, 15, 7}));
    guest.real(0x8007E590, random.chance(30) ? 0.0f : random.chance(20) ? random.pick({4.25f, 0.75f}) : random.real(0.0f, 5.0f));
    guest.word(0x8007E58C, random.range(0, 4));
    guest.real(0x800B75F0, random.pick({0.0f, 1.0f / 30, 1.0f / 60}));
    guest.reals(random, 0x800B0EA0, 3, -40.0f, 40.0f);
    guest.word(0x800821B0, track);
    guest.word(0x800821B8, random.range(0, 4));
    guest.word(track + 0x5C, script);
    guest.word(track + 0xC8, keys + 0x200);
    guest.word(track + 0xE8, objects + 0x6000);
    guest.word(track + 0xEC, 4);
    for (int i = 0; i < 4; ++i) {
        guest.reals(random, objects + 0x6000 + i * 0x38, 9, -900.0f, 900.0f);
        guest.half(objects + 0x6034 + i * 0x38, random.chance(50) ? random.next() & 0x1F : 0);
        guest.word(script + i * 0x20, script + (i + 1) % 4 * 0x20);
        for (int entry = 0; entry < 5; ++entry) guest.half(script + i * 0x20 + 0x14 + entry * 2, random.range(0, 11));
    }
    guest.word(0x800B0EAC, script + random.range(0, 3) * 0x20);
    for (int i = 0; i < 5; ++i) guest.half(line + 0x14 + i * 2, random.range(0, 11));
    guest.word(line + 8, random.range(1, 7));
    guest.reals(random, line + 0x28, 24 * 9 / 4, 1.0f, 90.0f);
    for (int i = 0; i < 12; ++i) {
        const uint32_t key = keys + i * 0x10, data = points + i * 0x100;
        const uint32_t type = random.pick({1u, 2u, 3u, 4u, 5u, 6u, 0u, 7u, 0x3809u, 0x3849u, 0x3C09u, 0x5007u, 0xB80Au, 0xBC0Au, 0xD008u, 0x380Au, 0x3C0Au, 0x80000001u});
        guest.word(keys + 0x200 + i * 4, key);
        guest.word(key, type | (random.next() & 0x380));
        guest.word(key + 4, data);
        guest.real(key + 8, random.chance(80) ? random.real(0.5f, 2.0f) : 60.0f);
        guest.reals(random, data, 0x40, -300.0f, 300.0f);
        guest.word(data, random.range(2, 6));
        for (int point = 0; point < 15; ++point) guest.real(data + 0x10 + point * 0x10, random.chance(15) ? 0.0f : random.real(0.1f, 2.0f));
    }
    for (int i = 0; i < 2; ++i) {
        const uint32_t car = 0x800BA7F0 + i * 0x18A0;
        guest.word(car, objects + 0x2100);
        guest.reals(random, objects + 0x2100, 4, -3.0f, 3.0f);
        guest.reals(random, car + 0x10, 16, -40.0f, 40.0f);
        guest.reals(random, car + 0x2A0, 8, 0.5f, 4.0f);
        guest.word(car + 0x3C4, random.chance(85) ? line : 0);
        guest.word(car + 0x3C8, random.range(0, 7));
        guest.real(car + 0x3CC, random.real(0.0f, 30.0f));
        guest.word(car + 0xA24, random.range(0, 1));
        guest.real(car + 0xA28, random.chance(20) ? 10.0f : random.real(0.0f, 20.0f));
        guest.real(car + 0x3A4, random.real(0.0f, 30.0f));
    }
    const uint32_t car = 0x800BA7F0 + random.range(0, 1) * 0x18A0, target = scene + (random.chance(50) ? 0x9C : 0xE0);
    chase_globals(random, guest, scene + 0x11C, objects + 0x2000);
    guest.reals(random, scene + 0x9C, 0x20, -40.0f, 40.0f);
    guest.reals(random, scene + 0x224, 0x14, -40.0f, 40.0f);
    guest.word(scene + 0x1410, random.chance(20));
    guest.word(scene + 0x2DC, target);
    guest.word(scene + 0x1400, random.pick({0, 1, 1, 1, 2, 3, 3, 3}));
    guest.word(scene + 0x74, random.pick({-1, 0, 0, 1, 2, 3, 4, 5, 6, 8, 9}));
    guest.word(scene + 0x78, random.chance(40));
    guest.word(scene + 0x88, random.chance(50) ? objects + 0x7000 : 0);
    guest.word(objects + 0x72DC, objects + 0x2200);
    guest.word(scene + 0x2E0, car);
    guest.word(scene + 0x2B0, random.range(-1, 2));
    guest.word(scene + 0x2B4, random.range(0, 5));
    guest.word(scene + 0x2B8, random.chance(80) ? -1 : random.range(0, 2));
    guest.word(scene + 0x2C0, random.chance(30) ? 0 : keys + random.range(0, 11) * 0x10);
    // A camera the scene keeps can have any combination of behaviours.
    if (random.chance(35)) {
        const uint32_t key = keys + random.range(0, 11) * 0x10;
        guest.word(key, random.next() & 0xFFFF);
        guest.word(scene + 0x2C0, key);
        guest.word(scene + 0x74, 7);
        for (int i = 0; i < 2; ++i) guest.word(0x800BA7F0 + i * 0x18A0 + 0x3C4, line);
        guest.word(scene + 0x2B8, 1);
        if (random.chance(50)) guest.word(scene + 0x1400, 0);
    } else if (random.chance(20)) {
        // The last of the views shown when the driving line has no camera.
        for (int i = 0; i < 2; ++i) guest.word(0x800BA7F0 + i * 0x18A0 + 0x3C4, 0);
        guest.word(scene + 0x1400, 2);
        guest.word(scene + 0x2B0, random.range(-1, 0));
        guest.word(scene + 0x2B4, random.range(4, 5));
        guest.word(scene + 0x2B8, -1);
    } else if (random.chance(25)) {
        // A scripted camera that repeats, near the end of its points.
        const uint32_t key = keys + random.range(0, 11) * 0x10;
        guest.word(key, 0x3809 | (random.next() & 0x380));
        for (int i = 0; i < 12; ++i) guest.word(keys + 0x200 + i * 4, key);
        guest.word(scene + 0x2C0, key);
        guest.word(scene + 0x74, 7);
        guest.word(scene + 0x1400, 3);
        for (int i = 0; i < 2; ++i) guest.word(0x800BA7F0 + i * 0x18A0 + 0x3C4, line);
        guest.word(0x8007E0AC, random.range(0, 1));
        guest.word(scene + 0x1404, random.range(1, 5));
        guest.real(scene + 0x1408, random.real(2.0f, 9.0f));
        guest.word(0x8007DF4C, 7);
        return;
    }
    guest.word(0x8007DF4C, random.range(1, 9)); // cleared by a new flight
    guest.word(scene + 0x1404, random.range(0, 7));
    guest.real(scene + 0x1408, random.chance(70) ? random.real(0.0f, 1.0f) : random.real(0.0f, 9.0f));
}
void race_text_globals(Random& random, Guest guest) {
    layout_globals(random, guest);
    const uint32_t picture = display_record(random);
    guest.word(0x8007D75C, picture);
    const bool doubled = !compare_stock && random.chance(60);
    if (compare_stock) guest.word(picture + 0xC, guest.word(picture + 4));
    guest.word(0x8007E570, 0x800ABE40);
    const int mode = random.pick({0xA, 0xA, 0xB, 0xF, 0x10, 4, 4, 1, 3, 3, 5, 8, 0x11});
    guest.word(0x800923E4, mode);
    // In a doubled buffer the port lays out the other scenes itself, which the
    // frozen translation left to the renderer; see wdc_hres_layout_rom.
    if (doubled || guest.word(picture + 0xC) == guest.word(picture + 4) * 2)
        guest.word(picture + 0xC, guest.word(picture + 4) * (mode == 0xA ? 2 : 1));
    guest.byte(0x80092C78, random.chance(85));
    guest.word(0x8007E0AC, random.chance(80));
    guest.word(0x8007D794, random.chance(15));
    guest.word(0x80092CB0, random.range(0, 9));
    guest.word(0x800923E8, random.chance(20));
    guest.word(0x800923E0, random.range(0, 7));
    guest.word(0x80092364, random.range(0, 4));
    guest.word(0x8007E574, random.range(0, 4));
    guest.word(0x8007E58C, random.range(0, 2));
    guest.word(0x800DF414, random.range(0, 2));
    guest.word(0x800DF410, random.range(-2, 3));
    guest.word(0x800DF3E0, random.range(-150, 10));
    guest.word(0x800DF3E8, random.range(0, 1));
    guest.word(0x800DF3EC, random.range(0, 5));
    for (int i = 0; i < 3; ++i) guest.byte(0x800DF40C + i, random.chance(50));
    for (int i = 0; i < 10; ++i) guest.byte(0x800DE9A0 + i, random.range(0, 2));
    guest.word(0x8007E130, random.range(0, 8));
    guest.word(0x80092368, random.range(0, 6));
    guest.word(0x80092C80, random.range(-1, 4));
    guest.word(0x80092C88, random.pick({0, 8999, 9000, 9001, -5}));
    for (int i = 0; i < 34; ++i) guest.byte(0x800DED48 + i * 0x38 + 0x10, random.chance(50));
    for (int i = 0; i < 4; ++i) {
        const uint32_t scene = 0x800ABE40 + i * 0x1418;
        for (int at = 0; at < 0x10; at += 4) guest.word(scene + at, random.range(0, 320));
        guest.word(scene + 8, random.range(1, 320));
        guest.word(scene + 0x2E0, 0x800BA7F0 + i * 0x18A0);
        guest.word(0x800BA7F0 + i * 0x18A0 + 0xA24, random.range(-1, 4));
    }
}
void race_hud_globals(Random& random, Guest guest) {
    layout_globals(random, guest);
    const uint32_t picture = display_record(random), line = objects + 0x900;
    const int player = random.range(0, 1);
    const uint32_t scene = 0x800ABE40 + player * 0x2830;
    guest.word(0x8007D75C, picture);
    guest.word(picture + 8, random.pick({320, 0x180, 0x181, 640}));
    if (random.chance(50)) guest.word(picture + 0xC, guest.word(picture + 4) * 2);
    else guest.word(picture + 0xC, random.pick({240, 0x100, 0x101, 480, 500}));
    guest.word(picture + 4, random.chance(80) ? guest.word(picture + 4) : random.pick({0x17F, 0x180}));
    guest.word(0x8007E570, scene);
    guest.word(0x8007E574, random.pick({1, 2, 2, 3, 4, 4}));
    guest.word(0x8007E530, random.next());
    guest.word(0x8007D794, random.chance(25));
    guest.word(0x800923E4, random.pick({3, 5, 1, 1, 4, 7, 7, 7}));
    guest.byte(0x80099980, random.chance(50) ? 'K' : 'M');
    guest.word(0x80080D8C, random.range(0, 40));
    guest.word(0x8007DDF4, random.pick({1, 3, 5, 9, 10, 12, 21}));
    guest.word(0x8007DDF8, random.chance(70));
    guest.reals(random, 0x800923EC, 2, 0.0f, 300.0f);
    guest.reals(random, 0x80090920, 2, -90.0f, 90.0f);
    guest.reals(random, 0x80090928, 2, -0.3f, 0.3f);
    guest.word(0x8007FE80, random.range(0, 1));
    guest.word(0x8007FE84, random.range(0, 1));
    guest.word(0x80080640, random.range(0, 1));
    for (uint32_t at : {0x8008003Cu, 0x800802ACu, 0x800802B0u}) guest.word(at, random.range(1, 90));
    for (uint32_t font : {0x80080644u, 0x800809B4u})
        for (uint32_t at : {0x48u, 0x118u, 0x168u}) guest.word(font + at, random.range(1, 30));
    // Glyph strings of the fonts end soon.
    for (uint32_t font : {0x80080644u, 0x800809B4u})
        for (uint32_t at = 0x1A0; at < 0x360; at += 0x10) guest.word(font + at + 0xC, 0);
    for (int i = 0; i < 8; ++i) for (uint32_t at : {8u, 0xCu}) guest.word(0x800805F0 + i * 8 + at, random.range(0, 90));
    const int cars = random.range(2, 6), own = random.range(0, 1);
    guest.word(0x80080D90, cars);
    for (int i = 0; i < cars; ++i) {
        const uint32_t car = 0x800BA7F0 + i * 0x18A0;
        guest.reals(random, car + 0x14, 0x10, -300.0f, 300.0f);
        guest.word(car + 0x3C4, random.chance(85) ? line : 0);
        guest.word(car + 0x3C8, random.range(0, 5));
        const float speed = random.chance(80) ? random.real(0.0f, 95.0f) : random.real(-9.0f, 1.0f);
        guest.real(car + 0x3A4, speed);
        guest.real(car + 0xB64, random.chance(15) ? 89.5f : random.chance(10) ? random.real(1.0f, 6.0f) : speed / random.real(1.0f, 1.4f));
        guest.word(car + 0xDE4, random.range(-1, 6));
        guest.word(car + 0x2F0, random.chance(40));
        guest.real(car + 0x1898, random.chance(15) ? 0.0f : random.real(-300.0f, 900.0f));
        guest.word(car + 0xA18, random.range(0, 11));
        guest.word(car + 0xA24, random.range(0, 7));
        guest.reals(random, car + 0xA44, 12, 0.0f, 300.0f);
        guest.reals(random, car + 0xABC, 2, 0.0f, 300.0f);
    }
    const int second_top = random.pick({0, 0, 0x40, 0x41, 120});
    for (int i = 0; i < 4; ++i) {
        const uint32_t view = 0x800ABE40 + i * 0x1418, hud = view + 0x2C4;
        guest.word(view, random.range(0, 320));
        guest.word(view + 4, i == 2 ? second_top : random.range(0, 240));
        guest.word(view + 8, random.range(1, 640));
        guest.word(view + 0xC, random.range(1, 480));
        guest.word(view + 0x2E0, 0x800BA7F0 + (own ^ (i >> 1)) * 0x18A0);
        guest.word(view + 0x7C, random.chance(5));
        guest.word(view + 0x1400, random.pick({0, 0, 0, 2}));
        guest.word(view + 0x1414, random.chance(20) ? 0 : guest.word(0x8007E530) - random.pick({0, 20, 31, 32, 32, 33, 40, 48, 64, 66, 72, 100, 300}));
        guest.word(view + 0x2E8, random.range(0, 2));
        guest.word(view + 0x2EC, random.chance(30));
        guest.word(view + 0x2F0, random.range(0, 2));
        guest.word(hud, random.range(-1, 1));
        guest.word(hud + 4, random.range(0, 500));
        guest.word(hud + 8, random.range(0, 200));
        guest.word(hud + 0xC, random.range(0, 1));
        guest.word(hud + 0x10, random.range(0, 1));
        guest.real(hud + 0x14, random.chance(20) ? -1.0f : random.real(0.0f, 4.2f));
    }
}
void race_load_globals(Random& random, Guest guest) {
    // Cleared by the loader, so not zero before.
    for (uint32_t at : {0x8007D824u, 0x80092CC8u, 0x8007DF50u, 0x8007DF54u, 0x8007DF58u}) guest.word(at, 1);
    layout_globals(random, guest, true);
    const uint32_t track = objects + 0x800;
    for (int i = 0; i < 0xA0; i += 4) guest.word(0x80092360 + i, random.range(0, 34));
    guest.word(0x80092360, random.range(1, 2));
    guest.word(0x80092364, random.range(0, 6));
    guest.word(0x800923D0, random.range(-1, 13));
    guest.word(0x800923D4, random.range(0, 5));
    guest.word(0x800923D8, random.chance(50));
    guest.word(0x800923DC, random.chance(40));
    guest.word(0x800923E4, random.chance(25) ? random.range(0, 9) : random.pick({3, 4, 5, 5, 7, 0xA, 0xB, 0xF, 0x10, 0x11, 0x12, 0x13}));
    guest.word(0x800923E8, random.chance(30));
    guest.reals(random, 0x800923EC, 2, -90.0f, 300.0f);
    guest.byte(0x80099981, random.chance(30) ? 'L' : random.next());
    guest.word(0x8009997C, random.range(0, 2));
    guest.word(0x80099970, random.range(-1, 9));
    guest.word(0x80099974, random.range(-1, 9));
    guest.word(0x800821B0, track);
    guest.word(track + 0x2C, 4);
    guest.word(0x8007D764, random.chance(50) ? display_record(random) : objects + 0x700);
    guest.word(objects + 0x700, random.pick({320, 321}));
    guest.word(objects + 0x704, random.pick({240, 241}));
    guest.word(0x8007DD00, random.next());
    guest.word(0x8007DD04, random.next());
    guest.word(0x8007D6E4, random.chance(20));
    guest.word(0x8007D704, random.next());
    guest.word(0x8007E700, random.next());
    guest.word(0x8007DF40, random.next());
    guest.noise(random, 0x800BC38C, 4);
    for (int i = 0; i < 6; ++i) guest.byte(0x800BA7F0 + i * 0x18A0 + 0x189C, random.next());
}

#define ENTRIES(name) #name, stock_##name, frozen_##name, name

// Career records with their ids, and few earned flags. Cars, teams, events and
// tracks each run one past their last id, which no cheat may unlock.
void career_records(Random& random, Guest guest) {
    const auto flag = [&](uint32_t at) { guest.byte(at, random.chance(75) ? 0 : random.range(1, 2)); };
    for (int i = 0; i <= 36; ++i) {
        guest.word(car_records + i * 20 + 8, i - 1);
        flag(car_records + i * 20);
        flag(car_records + i * 20 + 1);
    }
    for (int i = 0; i <= 15; ++i) {
        guest.word(team_records + i * 40, i);
        flag(team_records + i * 40 + 0x10);
        guest.word(team_records + i * 40 + 0x14, random.range(1, 3));
    }
    for (int i = 0; i <= 20; ++i) {
        guest.word(event_records + i * 112 + 0x50, i);
        flag(event_records + i * 112 + 0x4C);
    }
    for (int i = 0; i <= 58; ++i) {
        guest.word(track_records + i * 8, i);
        flag(track_records + i * 8 + 5);
    }
}
void menu_page_globals(Random& random, Guest guest) {
    career_records(random, guest);
    const uint32_t career = 0x80097D00;
    guest.word(0x80099AF0, random.range(0, 2));
    guest.word(0x80099828, random.range(0, 0x2E));
    guest.word(0x800DF92C, team_records + random.range(0, 15) * 40);
    guest.word(0x800DF930, car_records + random.range(0, 36) * 20);
    guest.word(0x800B74A4, random.chance(50));
    for (int i = 0; i < 0x2E; ++i)
        if (random.chance(40)) guest.word(0x80098E44 + i * 8, random.range(2, 6));
    guest.noise(random, 0x80092360, 0xA0);
    // What Quick Race and championship setup read.
    for (int i = 0; i < 8; ++i) {
        guest.word(career + 0x10DC + i * 4, random.range(0, 7));
        guest.word(career + 0x107C + i * 8, random.range(0, 34));
        guest.byte(career + 0x6E8 + i * 112 + 0x4C, random.chance(10));
        guest.word(career + 0x6E8 + i * 112 + 0x50, 10 + i);
    }
    guest.word(career + 0x1068, random.range(0, 57));
    guest.word(career + 0x106C, random.range(0, 34));
    guest.byte(career + 0x1075, random.chance(60));
    guest.byte(career + 0x10FD, random.chance(20));
    guest.word(0x800923E4, random.pick({3, 5, 8, 2}));
    guest.word(menu + 0x17A0, random.range(0, 6));
    guest.word(menu + 0x17A4, random.range(0, 6));
    guest.word(menu + 0x17A8, random.range(1, 10));
    guest.byte(menu + 0x17AD, random.chance(50));
    guest.word(menu + 0x17B0, random.range(0, 90));
    guest.word(menu + 0x17E4, random.range(3, 4));
    guest.byte(menu + 0x17ED, random.chance(50) ? random.range(1, 255) : 0);
    guest.word(menu + 0x17F4, random.chance(10) ? 0x0C : random.range(0, 0x2E)); // the options page counts its own lines
    guest.word(menu + 0x17F8, random.range(0, 0x2E));
    guest.byte(menu + 0x17FC, random.chance(70));
    for (int i = 0; i < 10; ++i) {
        guest.byte(menu + 0x1790 + i, random.chance(60));
        guest.word(menu + 0x17B4 + i * 4, random.range(-20, 40));
    }
    guest.word(menu + 0x179C, random.range(0, 6));
    guest.byte(menu + 0x17AE, random.chance(60));
    arena(guest);
}
void menu_scenarios(std::vector<Scenario>& list) {
    constexpr unsigned many = 1500; // 47 pages
    const Watch menu_watch{{menu + 0x1790, 0x70}, {0x80099828, 4}, {0x800DF92C, 8}, {0x80098E40, 0x170}, {0x80099AF0, 4}, {0x80092360, 0xA0}};
    // Callees may move the state a body has to read again.
    const auto disturb = [](Random& random, Guest guest) {
        if (random.chance(6)) guest.word(menu + 0x17A0, random.range(0, 6));
        if (random.chance(4)) guest.byte(menu + 0x1790 + random.range(0, 9), random.chance(50));
        if (random.chance(3)) guest.word(menu + 0x17B0, random.range(0, 50));
        if (random.chance(3)) guest.word(0x800DF930, car_records + random.range(0, 36) * 20);
        if (random.chance(3)) guest.word(0x800DF92C, team_records + random.range(0, 15) * 40);
    };
    const auto page = [](Random& random, Guest guest, recomp_context& ctx) {
        menu_page_globals(random, guest);
        ctx.r4 = address(menu);
    };
    for (auto& [name, stock, frozen, native] : std::initializer_list<std::tuple<const char*, recomp_func_t*, recomp_func_t*, recomp_func_t*>>{
             {ENTRIES(menu_page_draw)}, {ENTRIES(menu_page_open)}, {ENTRIES(menu_list_team_cars)}, {ENTRIES(menu_list_events)}})
        list.push_back({name, stock, frozen, native, page, menu_watch, disturb, Scenario::Nothing, true, many});

    list.push_back({ENTRIES(menu_page_move_selection), [page](Random& random, Guest guest, recomp_context& ctx) {
        page(random, guest, ctx);
        ctx.r5 = address(random.pick({0u, 1u, 0x100u, 0xFFu}));
        guest.word(menu + 0x17A8, random.chance(10) ? 0 : random.range(1, 10));
        guest.byte(menu + 0x1790, 1); // the search ends
    }, menu_watch, {}, Scenario::Nothing, true, many});
    list.push_back({ENTRIES(menu_page_leave), [page](Random& random, Guest guest, recomp_context& ctx) {
        page(random, guest, ctx);
        static constexpr uint32_t targets[] = {2, 4, 7, 8, 9, 0x10, 0x11, 0x12, 0x13, 0x14, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E,
            0x1F, 0x21, 0x22, 0x24, 0x25, 0x26, 0x28, 0x29, 0x2A, 0x2B};
        const uint32_t to = random.chance(90) ? random.pick(targets) : random.range(-1, 0x2F);
        ctx.r5 = address(to);
        const uint32_t from = 0x80099828;
        // The pages that some arrivals ask about.
        if (random.chance(35))
            guest.word(from, to == 0x1E ? random.pick({9, 15}) : to == 0x24 ? 15 : to == 0x12 ? 0x14 :
                to == 2 || to == 9 ? 0 : to == 0x2B ? random.pick({0x12, 0x2B}) : to);
    }, menu_watch, disturb, Scenario::Nothing, true, many * 2});

    // The championship's own records, in place. Few are offered, so the search
    // runs on; ids past the list belong to no series.
    const auto offered = [](Random& random, Guest guest, recomp_context& ctx) {
        ctx.r4 = address(objects);
        const bool none = random.chance(40);
        for (int i = 0; i < 9; ++i) {
            const uint32_t event = objects + 0x6E8 + i * 112, team = objects + 0x144 + i * 40;
            guest.word(event + 0x50, random.range(9, 21));
            guest.byte(event + 0x4C, i == 8 || (!none && random.chance(20)));
            guest.word(team, random.range(6, 16));
            guest.byte(team + 0x10, i == 8 || (!none && random.chance(20)));
        }
    };
    list.push_back({ENTRIES(career_gt1_events_offered), offered, {}, {}, Scenario::Integer});
    list.push_back({ENTRIES(career_gt1_teams_offered), offered, {}, {}, Scenario::Integer});

    const uint32_t panel = objects + 0x1000;
    list.push_back({ENTRIES(track_panel_load_car_class), [panel](Random& random, Guest guest, recomp_context& ctx) {
        menu_page_globals(random, guest);
        ctx.r4 = address(panel);
    }, {{panel + 0x500, 0xC0}}, disturb});
    for (auto& [name, stock, frozen, native] : std::initializer_list<std::tuple<const char*, recomp_func_t*, recomp_func_t*, recomp_func_t*>>{
             {ENTRIES(track_panel_show_venue)}, {ENTRIES(track_panel_change_layout)}})
        list.push_back({name, stock, frozen, native, [panel](Random& random, Guest guest, recomp_context& ctx) {
            menu_page_globals(random, guest);
            if (random.chance(30)) for (int i = 0; i <= 58; ++i) guest.byte(track_records + i * 8 + 5, 0);
            ctx.r4 = address(panel);
            ctx.r5 = address(random.pick({0u, 1u, 0x100u, 0x80u}));
            guest.word(panel + 0x588, random.range(-2, 7));
            guest.word(panel + 0x594, random.range(0, 9));
        }, {{panel + 0x580, 0x40}}});
    list.push_back({ENTRIES(details_set_car), [panel](Random& random, Guest guest, recomp_context& ctx) {
        menu_page_globals(random, guest);
        ctx.r4 = address(panel);
        ctx.r5 = address(guest.word(0x800DF92C));
        ctx.r6 = address(guest.word(0x800DF930));
    }, {{panel + 0x7C0, 0x14}}, [panel](Random& random, Guest guest) {
        if (random.chance(5)) guest.word(panel + 0x7D0, random.range(20, 28));
        if (random.chance(3)) guest.word(0x800DF92C, team_records + random.range(0, 15) * 40);
    }});

    const auto pause_globals = [](Random& random, Guest guest, recomp_context&) {
        guest.word(0x800923E4, random.chance(30) ? 2 : random.range(-1, 0x14));
        guest.word(0x800923E8, random.chance(40));
        guest.word(0x80092CB0, random.chance(20) ? random.range(1, 3) : 0);
        guest.word(0x8007D794, random.chance(85));
        guest.word(0x80092C58, random.chance(60) ? -1 : random.range(0, 2));
        guest.word(0x80080D94, random.range(0, 3));
        guest.word(0x800DE998, random.pick({6, 6, 6, 2, 5}));
        guest.word(0x800DE940, random.pick({0, 1, 1, 1, 2, 3, 4, 5, 5}));
        guest.byte(0x800DE994, random.chance(35));
        guest.byte(0x800DE995, 0);
        guest.word(0x80099C60, random.chance(50));
        guest.word(0x80099970, random.range(0, 9));
        guest.word(0x80099974, random.range(0, 9));
        guest.word(0x80097D00 + 0x1060, random.range(0, 3));
        guest.byte(0x80097D00 + 0x10FF, random.chance(20));
    };
    const Watch pause_watch{{0x800DE940, 4}, {0x800DE994, 8}, {0x8007E130, 4}, {0x80098D60, 4}, {0x800B7400, 4}, {0x800B747C, 4}};
    list.push_back({ENTRIES(pause_menu_handle_input), pause_globals, pause_watch, [](Random& random, Guest guest) {
        if (random.chance(5)) guest.word(0x8007D794, random.chance(60));
        if (random.chance(4)) guest.byte(0x800DE994, random.chance(50));
        if (random.chance(3)) guest.word(0x800DE940, random.range(0, 5));
        if (random.chance(3)) guest.word(0x800923E4, random.range(0, 9));
    }, Scenario::Nothing, true, many});
    list.push_back({ENTRIES(pause_menu_set_texts), pause_globals, pause_watch});
}

std::vector<Scenario> scenarios() {
    const uint32_t object = objects + 0x1000;
    const Watch object_watch{{object, 0x100}};
    std::vector<Scenario> list;
    for (auto& [name, stock, frozen, native] : std::initializer_list<std::tuple<const char*, recomp_func_t*, recomp_func_t*, recomp_func_t*>>{
             {ENTRIES(career_car_is_available)}, {ENTRIES(career_car_companion_flag)}, {ENTRIES(career_team_is_available)}, {ENTRIES(career_team_class)},
             {ENTRIES(career_track_is_available)}, {ENTRIES(career_event_is_available)}, {ENTRIES(career_restarts_left)}, {ENTRIES(career_race_select_flag)},
             {ENTRIES(career_ending_flag)}})
        list.push_back({name, stock, frozen, native, accessor, {}, {}, Scenario::Integer});
    list.push_back({ENTRIES(career_set_restarts), accessor});
    menu_scenarios(list);

    list.push_back({ENTRIES(game_dispatch_scenes), [](Random& random, Guest guest, recomp_context&) {
        guest.word(0x8007D848, 0x80000400 + random.range(0, 0x1000) * 4);
    }, {{0x8007D848, 4}}, [](Random& random, Guest guest) {
        if (random.chance(30)) guest.word(0x8007D848, 0x80000400 + random.range(0, 0x1000) * 4);
    }});

    list.push_back({ENTRIES(input_map_controller_actions), [](Random& random, Guest guest, recomp_context& ctx) {
        // A real ring record so pedal actions apply, or a detached one.
        const uint32_t record = random.chance(80) ? 0x800B97E8 + random.range(0, 7) * 0x200 : objects + 0x100;
        const uint32_t pad = 0x800AAAE0;
        guest.noise(random, record, 0x7C);
        guest.word(record + 0x74, pad);
        guest.byte(record + 0x27, random.chance(30) ? random.next() : 0);
        guest.half(pad, random.next());
        guest.byte(pad + 2, random.next());
        guest.byte(pad + 3, random.next());
        guest.byte(pad + 4, random.chance(20) ? random.pick({8, 4, 1}) : 0);
        guest.word(0x8007DF94, random.chance(20) ? 2 : 0);
        ctx.r4 = address(record);
    }});

    list.push_back({ENTRIES(smoke_add_puff), [](Random& random, Guest guest, recomp_context& ctx) {
        const uint32_t trail = objects + 0x100, buffer = objects + 0x200;
        const int capacity = random.range(1, 40);
        guest.word(trail, buffer);
        for (int i = 4; i <= 12; i += 4) guest.word(trail + i, random.range(-2000, 2000) * 65536);
        guest.word(trail + 0x10, objects + 0x4000);
        guest.word(trail + 0x14, random.range(0, capacity - 1));
        guest.word(trail + 0x18, random.range(0, capacity));
        guest.word(buffer, objects + 0x5000);
        guest.word(buffer + 4, capacity);
        guest.word(buffer + 0x10, objects + 0x6000);
        guest.reals(random, objects + 0x300, 3, -2000.0f, 2000.0f);
        guest.reals(random, objects + 0x320, 3, -1.0f, 1.0f);
        guest.word(0x8007DC20, random.chance(30));
        ctx.r4 = address(trail);
        ctx.r5 = address(objects + 0x300);
        ctx.r6 = address(random.range(-4096, 4096));
        ctx.r7 = address(objects + 0x320);
        guest.word(stack_top + 0x10, random.range(0, 4));
        guest.word(stack_top + 0x14, random.next());
    }});

    list.push_back({ENTRIES(input_brake_light_callback), [](Random& random, Guest guest, recomp_context& ctx) {
        guest.word(0x800ABE30, random.range(0, 7));
        guest.word(0x800ABE34, random.range(0, 7));
        ctx.r4 = address(objects + 0x100);
    }});

    list.push_back({ENTRIES(scene_draw_cars), [](Random& random, Guest guest, recomp_context&) {
        guest.word(0x80080D90, random.range(-1, 8));
        guest.word(0x8007E570, random.chance(70) ? 0x800ABE40 : objects);
        guest.word(0x8007D848, random.chance(70) ? 0x8004E950 : 0x8000C560);
        // The player always hides the staged cars on pages 0 and 44.
        guest.word(0x80094810, compare_stock ? 7 : random.pick({0, 44, 7}));
        // The recovered car draw runs too; its scene follows the active one.
        const uint32_t scene = guest.word(0x8007E570);
        car_view_globals(random, guest);
        for (int i = 0; i < 9; ++i) car_draw_globals(random, guest, 0x800BA7F0 + i * 0x18A0, i % 4);
        guest.word(0x8007E570, scene);
        for (uint32_t at = 0x60; at < 0xA0; at += 4) guest.word(scene + at, guest.word(objects + 0x300 + at));
    }, {}, [](Random& random, Guest guest) {
        if (random.chance(2)) guest.word(0x80080D90, random.range(0, 8));
        if (random.chance(2)) guest.word(0x8007E570, random.chance(50) ? 0x800ABE40 : objects);
    }});

    list.push_back({ENTRIES(wheels_spin_and_pose), [](Random& random, Guest guest, recomp_context& ctx) {
        const uint32_t car = objects + 0x8000;
        guest.reals(random, car, 0x380, -8.0f, 8.0f);
        guest.reals(random, car + 0xBA4 + 0x30, 4, -40.0f, 120.0f);
        guest.reals(random, car + 0xBA4 + 0xF8, 4, -0.3f, 0.3f);
        if (random.chance(20)) guest.real(car + 0xBA4 + 0xF8, -0.11f);
        if (random.chance(20)) guest.real(car + 0xBA4 + 0x30, 10.0f);
        ctx.r4 = address(car);
    }, {{objects + 0x8000, 0xE00}}});

    list.push_back({ENTRIES(car_sound_release), [](Random& random, Guest guest, recomp_context& ctx) {
        ctx.r4 = address(objects + 0x4000);
        for (uint32_t slot : {0xA04u, 0xA06u}) guest.half(objects + 0x4000 + slot, random.range(-1, 15));
        for (int i = 0; i < 16; ++i) guest.word(0x800B20D0 + i * 12, random.chance(50) ? random.next() : 0);
    }});
    list.push_back({ENTRIES(sound_requests_reset), [](Random& random, Guest guest, recomp_context&) {
        sound_globals(random, guest);
        guest.noise(random, 0x800B20D0, 16 * 12);
    }});
    list.push_back({ENTRIES(sound_requests_assign_voices), [](Random& random, Guest guest, recomp_context&) {
        sound_globals(random, guest);
        if (random.chance(20)) guest.byte(0x8007E834, 0);
    }, {{0x800B2280, 0x38 * 24}}});

    list.push_back({ENTRIES(course_object_draw), [object](Random& random, Guest guest, recomp_context& ctx) {
        ctx.r4 = address(object);
        scene_room(guest);
        guest.word(object, empty_model);
        guest.word(object + 0x10, objects + 0x300);
        for (uint32_t count : {0x2Cu, 0x34u}) guest.word(objects + 0x300 + count, 0); // a joint without points or children
        guest.word(object + 0x24, random.chance(50) ? objects + 0x400 : 0);
        guest.word(0x8007ED6C, objects + 0x500);
        guest.word(0x8007E570, objects + 0x700);
    }, {{objects, 0x2000}, {objects + 0x30000, 0x8000}}});

    list.push_back({ENTRIES(frame_submit), [](Random& random, Guest guest, recomp_context&) {
        submit_globals(random, guest);
    }, {{0x8007D840, 4}, {0x8007ED84, 0x40}, {0x800B4BB0, 0x20}, {commands, 0x500}}, [](Random& random, Guest guest) {
        if (random.chance(10)) guest.word(0x8007FD30, random.range(0, 1));
        if (random.chance(10)) guest.word(0x8007ED94, random.range(0, 1));
    }});

    list.push_back({ENTRIES(frame_arena_allocate), [](Random& random, Guest, recomp_context& ctx) {
        ctx.r4 = address(random.pick({0x40000u, 0x60000u, 0x20000u, 0x12348u}));
        ctx.r5 = address(random.range(0, 0x80000));
        ctx.r6 = address(random.range(0, 0x80000));
    }, {{0x8007ED50, 8}, {0x8007ED90, 4}, {0x800B3830, 16}}});

    list.push_back({ENTRIES(input_worker_start), [](Random& random, Guest guest, recomp_context& ctx) {
        guest.word(0x800923E4, random.range(0x0E, 0x15));
        const bool race = random.chance(60);
        ctx.r4 = race ? address(0x8000C0D0) : 0;
        ctx.r5 = address(race ? 1 : random.range(-1, 3));
    }, {{0x8007FDF0, 0x80}}, {}, Scenario::Nothing, false});

    list.push_back({ENTRIES(hud_draw_needle), [](Random& random, Guest guest, recomp_context& ctx) {
        ctx.r4 = address(objects + 0x100);
        for (int i = 0; i < 3; ++i) {
            const uint32_t vertex = objects + 0x200 + i * 0x20;
            (&ctx.r5)[i] = address(vertex);
            guest.word(vertex, random.range(-2000, 4000));
            guest.word(vertex + 4, random.range(-2000, 2000));
        }
        guest.word(0x8007FE80, random.range(0, 2));
        guest.word(0x8007FE84, random.range(0, 2));
        guest.word(0x8007D75C, objects + 0x400);
        guest.word(objects + 0x408, random.pick({320, 640}));
        arena(guest);
    }, {{objects + 0x30000, 0x8000}}});

    list.push_back({ENTRIES(car_build_palettes), [](Random& random, Guest guest, recomp_context& ctx) {
        const uint32_t car = objects + 0x4000, model = objects + 0x5000;
        ctx.r4 = address(car);
        guest.word(car, model);
        for (uint32_t at : {0x7Cu, 0x80u, 0x8Cu, 0x94u, 0x84u, 0x88u}) guest.word(model + at, objects + 0x6000 + at * 8);
        guest.word(0x8007DF80, random.chance(30));
        guest.word(0x8007DF7C, random.chance(30));
    }, {{objects + 0x4000, 0x600}}});

    list.push_back({ENTRIES(ticker_draw_news), [object](Random& random, Guest guest, recomp_context& ctx) {
        ctx.r4 = address(object);
        guest.word(object + 0x20, random.chance(60));
        guest.word(object + 0x2C, compare_stock ? 0 : random.range(-5, 900));
        arena(guest);
    }, {{0x8007ED84, 4}, {0x8007FE74, 4}, {object, 0x40}}});
    list.push_back({ENTRIES(title_band_draw), [object](Random& random, Guest guest, recomp_context& ctx) {
        ctx.r4 = address(object);
        menu_globals(random, guest);
        guest.word(object + 0x60, random.range(-1, 3));
        guest.word(object + 0x74, random.chance(20));
        guest.word(object + 0x78, guest.word(0x80099AF0) ^ uint32_t(random.chance(10)));
        guest.byte(object + 0x30, random.chance(50));
        arena(guest);
    }, arena_watch, [object](Random& random, Guest guest) {
        if (random.chance(15)) menu_globals(random, guest);
        if (random.chance(15)) guest.word(object + 0x78, guest.word(0x80099AF0));
    }});
    list.push_back({ENTRIES(separator_bar_draw), [object](Random&, Guest guest, recomp_context& ctx) {
        ctx.r4 = address(object);
        arena(guest);
    }, arena_watch});
    list.push_back({ENTRIES(text_draw), [object](Random& random, Guest guest, recomp_context& ctx) {
        ctx.r4 = address(object);
        ctx.r5 = address(random.range(-400, 400));
        ctx.r6 = address(random.range(-300, 300));
        guest.byte(object + 0x10, random.chance(50) ? random.next() : 0);
    }, object_watch, [object](Random& random, Guest guest) { guest.noise(random, object + 8, 8); }});
    list.push_back({ENTRIES(menu_draw_button_list), [object](Random& random, Guest guest, recomp_context& ctx) {
        ctx.r4 = address(object);
        guest.word(object + 0x17A8, random.range(-1, 10));
        guest.word(object + 0x17A0, random.range(0, 9));
        guest.word(object + 0x179C, random.range(0, 6));
        guest.byte(object + 0x17AE, random.chance(60));
        guest.word(object + 0x17B0, random.range(0, 200));
        for (int i = 0; i < 10; ++i) {
            guest.byte(object + 0x1790 + i, random.chance(50));
            guest.word(object + 0x17B4 + i * 4, random.range(-20, 40));
        }
        arena(guest);
    }, {{0x8007ED84, 4}, {0x8007FE74, 4}, {object + 0x1790, 0x60}}, [object](Random& random, Guest guest) {
        if (random.chance(5)) guest.word(object + 0x17A0, random.range(0, 9));
        if (random.chance(5)) guest.word(object + 0x17B0, random.range(0, 200));
        if (random.chance(5)) guest.word(object + 0x17A8, random.range(1, 10));
        if (random.chance(5)) guest.word(object + 0x17B4 + random.range(0, 9) * 4, random.range(-20, 40));
    }});

    list.push_back({ENTRIES(car_preview_load), [object](Random& random, Guest guest, recomp_context& ctx) {
        ctx.r4 = address(object);
        guest.word(object + 0x14C, random.range(0, 7));
    }, {{object + 0x100, 0x100}, {0x800BA7F0, 0xC500}}, [object](Random& random, Guest guest) {
        if (random.chance(20)) guest.word(object + 0x14C, random.range(0, 7));
        if (random.chance(20)) guest.word(object + 0x174, random.next());
    }});

    list.push_back({ENTRIES(career_setup_championship_race), [object](Random& random, Guest guest, recomp_context& ctx) {
        ctx.r4 = address(object);
        ctx.r5 = address(random.pick({0, 1, 2, 2, 2, 3, 10, -1}));
        for (int i = 0; i < 8; ++i) {
            guest.word(object + 0x10DC + i * 4, random.range(0, 7));
            guest.word(object + 0x107C + i * 8, random.range(0, 34));
        }
        guest.byte(object + 0x1100, random.chance(50) ? random.next() : 0);
        guest.word(object + 0x20C, 12);
        guest.word(object + 0x20C + 0x14, random.range(1, 3));
        guest.word(0x80092368, random.chance(70) ? 33 : random.range(0, 34));
    }, {{0x80092360, 0xA0}, {0x80099B54, 0xA0}, {object + 0x1000, 0x110}}});

    list.push_back({ENTRIES(framebuffer_swap), [](Random& random, Guest guest, recomp_context&) {
        swap_globals(random, guest);
    }, {{0x8007D740, 0x40}, {0x8007D844, 0xC}, {0x800927A4, 4}, {0x8009297C, 4}}, [](Random& random, Guest guest) {
        if (random.chance(10)) guest.word(0x8007D754, random.next());
        if (random.chance(10)) guest.word(0x8007D768, random.chance(50));
        if (guest.word(0x8007D76C) && random.chance(20)) guest.word(0x8007D76C, 0);
    }});

    list.push_back({ENTRIES(drivetrain_apply_human_input), [](Random& random, Guest guest, recomp_context& ctx) {
        const uint32_t record = random.chance(80) ? 0x800B97E8 + random.range(0, 7) * 0x200 : objects + 0x100;
        const uint32_t car = random.chance(60) ? 0x800BA7F0 : random.chance(50) ? 0x800BC090 : objects + 0x4000;
        const uint32_t drive = car + 0xBA4;
        guest.noise(random, record, 0x7C);
        guest.word(record + 0x74, 0x800AAAE0);
        // Mostly on the throttle; the low bits are digital A and B.
        // Only the port tags analog pedals (bits 29 and 30).
        const uint32_t tags = compare_stock ? 0 : 0x60000000;
        guest.word(record, (random.next() & (tags | 0x13FFFF)) | (random.chance(70) ? 0x10000 : 0) | (random.chance(30) ? 0x40000 : 0));
        guest.reals(random, car, 0x1890 / 4, -40.0f, 60.0f);
        // Race progress, compared against a lead of exactly 25.
        for (uint32_t other : {0x800BA7F0u, 0x800BC090u}) guest.real(other + 0xA28, float(random.range(0, 4)) * 12.5f + (random.chance(50) ? 0.5f : 0.0f));
        guest.word(drive + 0x240, random.range(0, 6));
        guest.byte(drive + 0xCF8, random.next());
        guest.word(0x80092350, random.chance(60));
        guest.word(0x800923E4, random.pick({3, 4, 4, 8}));
        guest.word(0x800923FC, random.chance(60));
        guest.word(0x8007DF94, random.chance(20) ? 2 : 0);
        ctx.r5 = address(record);
        ctx.r6 = address(car);
    }, {{0x800BA7F0, 0x3140}, {0x800B97E8, 0x1000}, {objects, 0x6000}}, [](Random& random, Guest guest) {
        // The gearbox moves the gear between reads.
        for (uint32_t car : {0x800BA7F0u, 0x800BC090u, objects + 0x4000})
            if (random.chance(20)) guest.word(car + 0xBA4 + 0x240, random.range(0, 6));
        if (random.chance(10)) guest.word(0x800B97E8 + random.range(0, 7) * 0x200, random.next() & (compare_stock ? 0x17FFFF : 0x6017FFFF));
    }});

    list.push_back({ENTRIES(track_section_draw), [object](Random& random, Guest guest, recomp_context& ctx) {
        const uint32_t scene = objects + 0x300;
        ctx.r4 = address(object);
        guest.byte(object + 0x1E, random.range(0, 6));
        guest.word(object + 0x18, objects + 0x2000);
        scene_room(guest);
        guest.word(object + 0x8, empty_model);
        empty_props(guest, objects + 0x2000, 6);
        guest.word(0x8007E570, scene);
        guest.word(scene + 0x7C, random.chance(40) ? random.range(1, 3) : 0);
        guest.word(0x8007E580, random.range(0, 3));
        guest.word(0x8007E930, random.range(0, 8));
        guest.word(0x8007ED6C, objects + 0x500);
        guest.word(0x8007ED40, commands);
        guest.word(0x800821B0, random.next());
    }, {{0x8007ED40, 4}, {commands, 0x100}, {objects + 0x30000, 0x8000}}, [object](Random& random, Guest guest) {
        if (random.chance(5)) guest.word(objects + 0x37C, random.range(0, 1));
        if (random.chance(5)) guest.byte(object + 0x1E, random.range(0, 6));
        if (random.chance(5)) guest.word(0x8007ED40, commands + 0x80);
    }, Scenario::Integer});

    list.push_back({ENTRIES(frame_motion_blur), [](Random& random, Guest guest, recomp_context&) {
        blend_globals(random, guest);
    }, {{0x8007ED84, 4}, {commands, 0x100}}, [](Random& random, Guest guest) {
        if (random.chance(10)) guest.word(0x8007E0AC, random.next());
        if (random.chance(10)) guest.word(objects + 0x110, 320);
    }});

    list.push_back({ENTRIES(audio_retire_buffer_and_mix), [](Random& random, Guest guest, recomp_context&) {
        audio_globals(random, guest);
    }, {{0x800928C0, 8}, {0x800D5880, 0x1E0}}, [](Random& random, Guest guest) {
        if (random.chance(20)) guest.byte(0x8009289C, random.range(3, 255));
        if (random.chance(20)) guest.word(0x800928C0, random.range(0, 0xFFF) * 4);
    }});

    list.push_back({ENTRIES(rumble_detect_paks_and_pulse), [](Random& random, Guest guest, recomp_context&) {
        guest.byte(0x80092DE4, random.chance(90));
        guest.byte(0x80092DE0, random.chance(20));
        guest.word(0x80092DEC, random.chance(50));
        for (uint32_t gate : {0x8007D858u, 0x8007D794u, 0x8007DF44u}) guest.word(gate, random.chance(10));
        for (int player = 0; player < 2; ++player) {
            guest.byte(0x800DF460 + player, random.chance(80));
            for (uint32_t at = 0x800DF464; at <= 0x800DF478; at += 4)
                guest.half(at + player * 2, random.chance(40) ? 0 : random.range(-2, 9));
        }
    }, {{0x800DF460, 0x20}, {0x80092DE0, 0x10}}, [](Random& random, Guest guest) {
        if (random.chance(10)) guest.word(random.pick({0x8007D858u, 0x8007D794u, 0x8007DF44u}), random.chance(50));
        if (random.chance(10)) guest.half(0x800DF468 + random.range(0, 1) * 2, random.range(0, 1));
    }});

    list.push_back({ENTRIES(career_setup_quick_race), [object](Random& random, Guest guest, recomp_context& ctx) {
        ctx.r4 = address(object);
        guest.word(object + 0x1068, random.range(0, 57));
        guest.word(object + 0x106C, random.range(0, 34));
        // Opponent ranks on both sides of the last full grid.
        for (int model = 0; model < 35; ++model) guest.half(0x800962BC + model * 18, random.range(20, 30));
        guest.byte(object + 0x1075, random.chance(60));
        guest.byte(object + 0x10FC, random.chance(50) ? random.next() : 0);
        guest.word(0x800923E4, random.pick({3, 3, 3, 5, 5, 8, 2}));
        for (int i = 0; i < 0xA0; i += 4) guest.word(0x80099B54 + i, random.range(0, 34));
    }, {{0x80092360, 0xA0}, {0x80099B54, 0xA0}, {object + 0x1000, 0x110}}, [object](Random& random, Guest guest) {
        if (random.chance(5)) guest.word(object + 0x106C, random.range(0, 34));
        if (random.chance(5)) guest.word(0x800923E0, compare_stock ? random.range(2, 5) : random.range(1, 6)); // the port maps 1 lap to a profile
    }});

    list.push_back({ENTRIES(chase_camera_update), [](Random& random, Guest guest, recomp_context& ctx) {
        const uint32_t camera = (random.chance(80) ? 0x800ABE40 : objects) + 0x11C;
        const uint32_t target = objects + 0x2000, car = objects + 0x4000;
        guest.reals(random, camera, 0x108 / 4, -40.0f, 40.0f);
        guest.reals(random, target, 0x10, -40.0f, 40.0f);
        if (random.chance(20)) for (int i = 0; i < 12; i += 4) guest.word(camera + 0x30 + i, random.chance(80) ? 0 : random.pick({0x80000000u, 0x3F800000u}));
        for (uint32_t axis : {0u, 4u}) if (random.chance(40)) guest.word(target + axis, 0);
        guest.word(camera + 0x80, target);
        guest.real(camera + 0x8C, random.chance(90) ? random.real(0.5f, 3.0f) : 0.0f);
        guest.word(camera + 0xF8, random.chance(30));
        guest.word(0x8007D848, random.chance(80) ? 0x8000C560 : 0x8004E950);
        guest.word(0x8007DF40, random.chance(80));
        const int first = random.range(0, 49);
        guest.word(car + 0xF18, first);
        guest.word(car + 0xF1C, (first + random.range(0, 5)) % 50);
        guest.real(car + 0x3A4, random.chance(30) ? random.pick({10.5f, 20.0f}) : random.real(0.0f, 30.0f));
        ctx.r4 = address(camera);
        ctx.r5 = random.chance(30);
        ctx.r6 = random.chance(85) ? address(car) : 0;
    }, {{0x800ABE40 + 0x11C, 0x110}, {objects + 0x11C, 0x110}}});

    list.push_back({ENTRIES(car_sound_update_events), [](Random& random, Guest guest, recomp_context& ctx) {
        const uint32_t scene = 0x800ABE40 + random.range(0, 3) * 0x1418, index = random.range(0, 3);
        const uint32_t car = 0x800BA7F0 + index * 0x18A0;
        car_sound_globals(random, guest, car, index);
        guest.word(0x8007E570, scene);
        guest.word(scene + 0x2E0, random.chance(60) ? car : 0);
        guest.word(scene + 0x74, random.range(-1, 2));
        ctx.r4 = address(car);
    }, {{0x800BA7F0, 0x18A0 * 4}, {0x800B20C0, 0x140}, {0x8007E850, 0x30}}, [](Random& random, Guest guest) {
        if (random.chance(10)) guest.half(0x800BA7F0 + random.range(0, 3) * 0x18A0 + 0xA0E, random.range(0, 1));
    }});

    list.push_back({ENTRIES(track_list_visible_sections), [](Random& random, Guest guest, recomp_context&) {
        track_globals(random, guest);
    }, {{0x8007ED40, 4}, {0x8007E910, 0x20}, {commands, 0x100}, {objects + 0x30000, 0x8000},
        {globals::track_section_list.address, 0x80}}});

    list.push_back({ENTRIES(car_setup_dynamics), [](Random& random, Guest guest, recomp_context& ctx) {
        const uint32_t car = random.chance(60) ? 0x800BA7F0 : 0x800BC090;
        guest.noise(random, car, 0x18A0);
        guest.word(0x80092350, random.next());
        guest.reals(random, objects + 0x100, 16, -900.0f, 900.0f);
        ctx.r4 = address(car + 0xBA4);
        ctx.r5 = address(objects + 0x100);
        ctx.r6 = random.chance(60) ? 27 : random.range(0, 35);
    }, {{0x800BA7F0, 0x3140}, {0x80092350, 4}}, [](Random& random, Guest guest) {
        // Settling moves the contact history.
        for (uint32_t car : {0x800BA7F0u, 0x800BC090u}) guest.noise(random, car + 0xBA4 + 0x28C, 0xC0);
    }});

    list.push_back({ENTRIES(menu_run_frame), [](Random& random, Guest guest, recomp_context&) {
        submit_globals(random, guest);
        layout_globals(random, guest, true);
        guest.word(0x8007FE14, random.chance(80));
        guest.word(0x80092EB8, random.chance(50));
        guest.byte(0x80092E14, random.chance(40));
        guest.word(0x80094F94, random.range(12, 16));
        guest.byte(0x80092EBC, random.chance(90));
        guest.byte(0x80092EC0, random.chance(50));
        guest.word(0x80092EC4, random.range(-5, 4));
        guest.word(0x80092ECC, random.pick({0, 5, 6, 7, 9, 10, 11, 20, 21, 599, 600, 601}));
        guest.word(0x80099828, random.chance(70) ? 0x2C : random.range(0, 46));
        guest.word(0x80099970, random.range(-1, 9));
        guest.word(0x80099974, random.range(-1, 9));
        guest.word(0x8007D790, random.chance(40));
    }, {{0x80092EB0, 0x20}, {0x80094F94, 4}, {0x800927A4, 4}, {0x8009297C, 4}, {0x800923E4, 4}},
    [](Random& random, Guest guest) {
        if (random.chance(40)) guest.word(0x8007FE14, 1);
        if (random.chance(3)) guest.word(0x80092EB8, random.chance(50));
        if (random.chance(5)) guest.word(0x80092ECC, random.range(0, 25));
    }});

    list.push_back({ENTRIES(audio_build_commands), [](Random& random, Guest guest, recomp_context& ctx) {
        mix_globals(random, guest);
        ctx.r4 = address(commands);
    }, {{0x800928B4, 0xC}, {commands, 0x2000}}, {}, Scenario::Integer});

    list.push_back({ENTRIES(audio_update_voices_and_plan), [](Random& random, Guest guest, recomp_context& ctx) {
        mix_globals(random, guest);
        ctx.r4 = address(random.range(0, 0xFFF) * 4);
        ctx.r5 = address(random.chance(10) ? random.range(-1, 0) : random.range(1, 400));
    }, {{0x800928B4, 0xC}, {0x800D47B0, 0x3C0}, {0x800D5888, 4}, {0x800D5B58, 17760 * 2}}, [](Random& random, Guest guest) {
        const uint32_t voice = 0x800D47B0 + random.range(0, 9) * 0x60;
        if (random.chance(5)) guest.word(voice + 4, random.next());
        if (random.chance(5)) guest.half(voice + 0x24, random.range(0, 1));
    }});

    list.push_back({ENTRIES(race_run_frame), [](Random& random, Guest guest, recomp_context&) {
        race_globals(random, guest);
    }, {{0x8007E0A8, 0x500}, {0x8007DF40, 0x50}, {0x8009297C, 4}, {0x800927A4, 4}}, [](Random& random, Guest guest) {
        if (random.chance(40)) guest.word(0x8007FE14, 1);
        if (random.chance(30)) guest.word(0x8007EDC0, random.range(0, 1));
        if (random.chance(2)) guest.word(0x8007DF48, 0xFF);
        if (random.chance(2)) guest.word(0x8007D794, random.chance(30));
        if (random.chance(2)) guest.word(0x80080D90, random.range(0, 6));
    }});

    list.push_back({ENTRIES(scene_apply_layout), [](Random& random, Guest guest, recomp_context&) {
        layout_globals(random, guest);
    }, {{0x8007E574, 0x48}, {0x800ABEB0, 0x1C}, {0x800AD2C8, 0x1C}, {0x800AE6E0, 0x1C}, {0x800AFAF8, 0x1C}},
    [](Random& random, Guest guest) {
        if (random.chance(3)) guest.word(0x8007E5B4, random.range(0, 1));
        if (random.chance(3)) guest.word(0x8007E580, random.range(1, 2));
        if (random.chance(3)) guest.word(0x800ABEB4, random.range(0, 1));
    }, Scenario::Nothing, false});

    list.push_back({ENTRIES(car_queue_draw), [](Random& random, Guest guest, recomp_context& ctx) {
        const uint32_t index = random.range(0, 3), car = 0x800BA7F0 + index * 0x18A0;
        car_view_globals(random, guest);
        car_draw_globals(random, guest, car, index);
        ctx.r4 = address(car);
    }, {{0x8007ED40, 4}, {0x800BA7F0, 0x18A0 * 4}, {commands, 0x100}, {objects + 0x30000, 0x8000}},
    [](Random& random, Guest guest) {
        if (random.chance(2)) guest.word(0x8007ED6C, objects + random.pick({0x500, 0x1500}));
        if (random.chance(2)) guest.word(0x8007E8D0, random.range(0, 1));
        if (random.chance(2)) guest.word(objects + 0x374, random.range(0, 3));
    }});

    list.push_back({ENTRIES(boot_scene), [](Random& random, Guest guest, recomp_context&) {
        submit_globals(random, guest);
        // Nothing to mix: the frame submission is compared on its own.
        for (int voice = 0; voice < 10; ++voice) guest.word(0x800D47B0 + voice * 0x60 + 0x10, 0);
        for (int voice = 0; voice < 10; ++voice) guest.half(0x800D47B0 + voice * 0x60 + 0x54, 0);
        guest.word(0x800928B8, 0);
        guest.word(0x800928BC, 0);
        for (int pad = 0; pad < 5; ++pad) guest.word(0x800B7428 + pad * 0x7C, random.chance(40));
        guest.word(0x80000300, random.range(0, 2));
        guest.word(0x80092414, random.range(0, 3));
        for (int port = 0; port < 4; ++port) guest.word(0x800C77A8 + port * 4, random.pick({0, 1, 2, 2}));
        guest.word(0x8007EDC0, random.range(0, 1));
    }, {{0x800C7600, 0x120}, {0x80092410, 8}}, [](Random& random, Guest guest) {
        if (random.chance(40)) guest.word(0x8007EDC0, random.chance(85));
        if (random.chance(5)) guest.word(0x80092414, random.range(0, 3));
        if (random.chance(5)) guest.word(0x800C77A8 + random.range(0, 3) * 4, random.range(0, 2));
    }});

    list.push_back({ENTRIES(race_draw_text), [](Random& random, Guest guest, recomp_context&) {
        arena(guest);
        race_text_globals(random, guest);
    }, {{0x80099C60, 4}, {0x80092C78, 0x40}, {0x800DF3E0, 0x38}, {0x8007ED84, 4}, {0x8007FE74, 4}}, [](Random& random, Guest guest) {
        if (random.chance(3)) guest.word(0x80092CB0, random.range(0, 8));
        if (random.chance(3)) guest.word(0x800923E4, random.pick({1, 4, 3}));
    }});

    list.push_back({ENTRIES(scene_update_cameras), [](Random& random, Guest guest, recomp_context& ctx) {
        const uint32_t scene = random.pick({0x800ABE40u, 0x800ABE40u, 0x800AE670u, 0x800AD258u});
        scene_camera_globals(random, guest, scene);
        ctx.r4 = address(scene);
        ctx.r5 = random.chance(30);
    }, {{0x800ABE40, 0x3C48}, {0x8007DF48, 0x14}, {0x8007E0AC, 4}, {0x8007E58C, 0x10}, {0x800B0EA0, 0x10}}});

    // The port opens and closes a placement bracket around every HUD.
    list.push_back({ENTRIES(hud_draw_race), [](Random& random, Guest guest, recomp_context&) {
        guest.word(0x8007ED84, commands);
        guest.word(0x8007FE74, packets);
        race_hud_globals(random, guest);
    }, {{0x8007FE80, 8}, {0x80080324, 4}, {0x800801EC, 4}, {0x80080254, 4}, {0x80080640, 4}, {0x80080D5C, 0x34},
        {0x800AC104, 0x18}, {0x800AE934, 0x18}, {0x8007ED84, 4}, {0x8007FE74, 4}}, {}, Scenario::Nothing, false});

    // It starts the input worker, whose order the port changes.
    list.push_back({ENTRIES(race_load), [](Random& random, Guest guest, recomp_context&) {
        race_load_globals(random, guest);
    }, {{0x80092360, 0xA0}, {0x8007DF40, 0x170}, {0x8007E530, 0x90}, {0x80080D90, 8}, {0x8007F748, 4}, {0x800AC128, 8},
        {0x800AD240, 4}, {0x800BB360, 0x40}}, [](Random& random, Guest guest) {
        if (random.chance(1)) guest.word(0x800923E4, random.range(0, 0x13));
    }, Scenario::Nothing, false});
    return list;
}
}

namespace wdc::rumble {
void refresh(int port, bool running) {
    if (!compare_stock) calls.push_back({"wdc::rumble::refresh", 0, {uint32_t(port), uint32_t(running)}, 0});
}
}
// The parts of src/game_warp.cpp that recovered bodies ask for.
extern "C" void wdc_warp_race(uint8_t* rdram, recomp_context* ctx) {
    record(rdram, ctx, "wdc_warp_race");
    if (!compare_stock && seed % 4 == 0) MEM_W(0, address(0x8007DF44)) = 1;
}
extern "C" void wdc_warp_load(uint8_t* rdram, recomp_context* ctx) {
    record(rdram, ctx, "wdc_warp_load");
    if (!compare_stock && seed % 4 == 0) MEM_W(0, address(0x800923E4)) = 3;
}
extern "C" void wdc_apply_custom_grid(uint8_t* rdram) {
    record(rdram, nullptr, "wdc_apply_custom_grid");
    if (!compare_stock && seed % 5 == 0) MEM_W(0, address(0x80092368)) = 7;
}
bool wdc::warp::boot_pending() { return !compare_stock && Random{seed + calls.size()}.chance(seed % 3 == 0 ? 60 : 0); }
int32_t wdc::warp::race_laps(uint8_t* rdram, int32_t course_laps) { return wdc::laps::quick_race(rdram, course_laps); }
void wdc::warp::leave_menu(uint8_t* rdram) {
    record(rdram, nullptr, "wdc::warp::leave_menu");
    if (!compare_stock && seed % 4 == 0) MEM_B(0, address(0x80092EBC)) = 0;
}

extern "C" {
void recovered_call(uint8_t* rdram, recomp_context* ctx, const char* name) { record(rdram, ctx, name); }
void wdc_render_dispatcher_tick(uint8_t* rdram) { record(rdram, nullptr, "wdc_render_dispatcher_tick"); }
void wdc_wait_for_preview_reload() {
    if (!compare_stock) calls.push_back({"wdc_wait_for_preview_reload", 0, {}, 0});
}
void switch_error(const char*, uint32_t, uint32_t) { std::abort(); }
void do_break(uint32_t) { std::abort(); }
recomp_func_t* get_function(int32_t vram) {
    indirect_target = uint32_t(vram);
    return [](uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, "indirect"); };
}

// The register interface each retired hook used, over today's policy queries.
// The queries have their own tests; these pin where and to what they applied.
// The accessors answered only these return addresses with a session cheat.
#define FROZEN_VIEW(name, view, ...) \
    void frozen_cheat_##name(uint8_t* rdram, recomp_context* ctx) { \
        for (uint32_t caller : {__VA_ARGS__}) \
            if (uint32_t(ctx->r31) == caller) ctx->r2 = wdc::cheats::view(rdram, ctx->r4, ctx->r2); \
    }
FROZEN_VIEW(car_available, car_available, 0x80058148, 0x8005A728, 0x8005AED4, 0x8006B9D4)
FROZEN_VIEW(car_seen, car_available, 0x80058030, 0x800580BC, 0x80059E60, 0x80059FB8, 0x8005A034, 0x8005A0C8, 0x8005A128)
FROZEN_VIEW(team_available, team_available, 0x800596CC, 0x80059728, 0x80066584)
FROZEN_VIEW(team_class, team_class, 0x80058464, 0x8005AE80, 0x8005E788)
FROZEN_VIEW(track_available, track_available, 0x80059374, 0x80059404, 0x8005EFBC, 0x8005EFFC, 0x8005F078, 0x8005F0D4, 0x8005F1DC, 0x8005F23C)
FROZEN_VIEW(event_available, event_available, 0x8005B298, 0x80066520)
void frozen_cheat_restart_count(uint8_t*, recomp_context* ctx) {
    for (uint32_t caller : {0x80045AD4, 0x80045AE8, 0x80046788})
        if (uint32_t(ctx->r31) == caller) ctx->r2 = wdc::cheats::restart_count(ctx->r2);
}
void frozen_cheat_restart_spend(uint8_t* rdram, recomp_context* ctx) {
    if (uint32_t(ctx->r31) == 0x80045AFC && wdc::cheats::enabled(wdc::cheats::Cheat::InfiniteRestarts)) ctx->r5 = MEM_W(0x1060, ctx->r4);
}
void frozen_cheat_ending(uint8_t*, recomp_context* ctx) {
    if (uint32_t(ctx->r31) == 0x800592D4) ctx->r2 = wdc::cheats::ending(ctx->r2);
}
bool frozen_between_pictures(void) { return !wdc::framerate::counts_picture(); }
void frozen_warp_race(uint8_t* rdram, recomp_context* ctx) { wdc_warp_race(rdram, ctx); }
int frozen_warp_boot_pending(void) { return wdc::warp::boot_pending(); }
void frozen_remove_overscan(uint8_t*, recomp_context* ctx) { ctx->r20 = ctx->r21 = 0; }
void frozen_car_distance(uint8_t*, recomp_context* ctx) { ctx->f8.fl *= wdc::visibility::distance_scale(); }
void frozen_car_detail(uint8_t*, recomp_context* ctx) { ctx->f6.fl = wdc::visibility::car_detail_size(ctx->f6.fl); }
uint64_t frozen_cheat_small(uint64_t value) { return wdc::cheats::enabled(wdc::cheats::Cheat::SmallCars) ? 1 : value; }
uint64_t frozen_cheat_visible(uint64_t value) { return wdc::cheats::enabled(wdc::cheats::Cheat::InvisibleCars) ? 0 : value; }
void frozen_warp_menu(uint8_t* rdram, recomp_context*) { wdc::warp::leave_menu(rdram); }
uint64_t frozen_cheat_evilrob(uint64_t value) { return wdc::cheats::enabled(wdc::cheats::Cheat::EvilRob) ? 0 : value; }
int frozen_camera_top_down(uint8_t* rdram, uint64_t camera, uint32_t* distance, uint32_t* height) { return wdc_camera_top_down(rdram, camera, distance, height); }
void frozen_track_visibility(uint8_t* rdram, recomp_context* ctx) {
    int ahead = int32_t(ctx->r7), behind = int32_t(ctx->r8);
    wdc::visibility::extend_sections(rdram, uint32_t(ctx->r17), ahead, behind);
    ctx->r7 = ahead;
    ctx->r8 = behind;
}
void frozen_audio_oneshot_pitch(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t offset = uint32_t(ctx->r17) - 0x800D47B0;
    if (offset > 9 * 0x60 || offset % 0x60 || (MEM_W(0x2C, ctx->r17) & 1) != 0) return;
    if (uint32_t(MEM_W(8, ctx->r17)) >= uint32_t(MEM_W(0x28, ctx->r17)) && wdc::audio::keeps_stopped(rdram, int(offset / 0x60))) ctx->r24 = 0;
}
void frozen_track_detail(uint8_t*, recomp_context* ctx) { ctx->r2 = address(wdc::visibility::track_detail(int32_t(ctx->r2))); }
void frozen_analog_throttle(uint8_t* rdram, recomp_context* ctx) {
    ctx->r7 = wdc::guest::word(wdc::driving::throttle(rdram, ctx->r8, std::bit_cast<float>(uint32_t(ctx->r7))));
}
void frozen_analog_brake(uint8_t* rdram, recomp_context* ctx) { wdc::driving::scale_brakes(rdram, ctx->r8, ctx->f2.fl, ctx->f0.fl); }
void frozen_rumble_tick(uint8_t* rdram, recomp_context* ctx) {
    const int player = int32_t(ctx->r17);
    wdc::rumble::refresh(player, MEM_H(player * 2, address(0x800DF464)) != 0 && MEM_H(player * 2, address(0x800DF468)) != 0);
}
void frozen_warp_laps(uint8_t* rdram, recomp_context* ctx) { ctx->r2 = address(wdc::warp::race_laps(rdram, int32_t(ctx->r2))); }
void frozen_quick_race_profile(uint8_t*, recomp_context* ctx) { ctx->r2 = address(wdc::laps::profile_column(int32_t(ctx->r2))); }
uint64_t frozen_cheat_retro(uint64_t value) { return wdc::cheats::enabled(wdc::cheats::Cheat::RetroGraphics) ? 0 : value; }
uint64_t frozen_cheat_blur(uint64_t value) { return address(wdc::cheats::blur(uint32_t(value))); }
uint64_t frozen_cheat_race_select(uint64_t value) { return wdc::cheats::race_select(value); }
uint64_t frozen_cheat_mirror(uint64_t value) { return wdc::cheats::enabled(wdc::cheats::Cheat::MirrorChampionship) ? 1 : value; }
uint64_t frozen_cheat_pink(uint64_t value) { return wdc::cheats::enabled(wdc::cheats::Cheat::PinkCars) ? 1 : value; }
uint64_t frozen_cheat_black(uint64_t value) { return wdc::cheats::enabled(wdc::cheats::Cheat::BlackCars) ? 1 : value; }
uint64_t frozen_cheat_red_skids(uint64_t value) { return wdc::cheats::enabled(wdc::cheats::Cheat::RedSkidmarks) ? 1 : value; }
uint64_t frozen_cheat_clear_scene(uint64_t value) { return wdc::cheats::enabled(wdc::cheats::Cheat::ClearScene) ? 1 : value; }
void frozen_driving_input_flags(uint8_t* rdram, recomp_context* ctx) { wdc::driving::add_pedal_actions(rdram, ctx->r4); }
void frozen_menu_car_visibility(uint8_t* rdram, recomp_context* ctx) { if (wdc::visibility::hide_menu_cars(rdram)) ctx->r15 = 0; }
void frozen_scenery_distance(uint8_t*, recomp_context* ctx) { ctx->f4.fl = wdc::visibility::scenery_cutoff(ctx->f4.fl); }
bool frozen_reserve_frame_arena(uint8_t* rdram, recomp_context* ctx) {
    uint32_t bytes = uint32_t(ctx->r4);
    const uint32_t base = wdc::visibility::reserve_command_arena(bytes);
    if (!base) return false;
    MEM_W(0x18, ctx->r29) = bytes;
    ctx->r2 = address(base);
    return true;
}
void frozen_align_hud_triangle(uint8_t* rdram, recomp_context* ctx) { wdc::camera::align_hud_triangle(rdram, ctx->r2); }
// The results drawer now doubles these positions itself; wdc_results_rom checks them.
void frozen_results_text_y(uint8_t*, recomp_context*) {}
uint64_t frozen_cheat_cinematic(uint8_t* rdram, recomp_context* ctx, uint64_t mode) {
    return address(wdc::cheats::camera_mode(rdram, gpr(MEM_W(0x130, ctx->r29)), int32_t(mode)));
}
void frozen_warp_load(uint8_t* rdram, recomp_context* ctx) { wdc_warp_load(rdram, ctx); }
void frozen_apply_custom_grid(uint8_t* rdram) { wdc_apply_custom_grid(rdram); }
void frozen_hud_normal_layout(uint8_t* rdram, recomp_context* ctx) {
    if (!wdc::hud::native_layout(rdram)) return;
    MEM_W(0x1F0, ctx->r29) = 0;
    MEM_W(0, address(0x8007FE84)) = 0;
}
void frozen_hud_normal_shift(uint8_t* rdram, recomp_context* ctx) {
    if (wdc::hud::native_layout(rdram)) MEM_W(0, address(0x8007FE84)) = 0;
    ctx->r5 = wdc::hud::race_panel(rdram, ctx->r5);
}
void frozen_hud_begin(uint8_t* rdram, recomp_context*) { wdc::hud::race_begin(rdram); }
void frozen_hud_end(uint8_t* rdram, recomp_context*) { wdc::hud::race_end(rdram); }
void frozen_race_intro_begin(uint8_t* rdram, recomp_context*) { wdc::hud::race_intro_begin(rdram); }
void frozen_race_intro_end(uint8_t* rdram, recomp_context*) { wdc::hud::race_intro_end(rdram); }
void frozen_race_intro_normal_text(uint8_t* rdram, recomp_context* ctx) { if (wdc::hud::native_layout(rdram)) ctx->r11 = 0; }
void frozen_results_normal_text(uint8_t* rdram, recomp_context* ctx) {
    if (wdc::hud::native_layout(rdram)) ctx->r25 = 0;
}
void frozen_results_end(uint8_t*, recomp_context*) {}
void frozen_menu_fill_begin(uint8_t* rdram, recomp_context*) { wdc::hud::menu_fill_begin(rdram); }
void frozen_menu_fill_end(uint8_t* rdram, recomp_context*) { wdc::hud::menu_fill_end(rdram); }
void frozen_menu_ticker_begin(uint8_t* rdram, recomp_context* ctx) { wdc::hud::menu_ticker_begin(rdram, ctx->r4); }
void frozen_menu_ticker_scroll(uint8_t* rdram, recomp_context*) { wdc::hud::menu_ticker_scroll(rdram); }
void frozen_menu_ticker_end(uint8_t* rdram, recomp_context*) { wdc::hud::menu_ticker_end(rdram); }
void frozen_menu_buttons_begin(uint8_t* rdram, recomp_context*) { wdc::hud::menu_buttons_begin(rdram); }
void frozen_menu_buttons_end(uint8_t* rdram, recomp_context*) { wdc::hud::menu_buttons_end(rdram); }
}

// The options screen can change a cheat while a guest function runs. One body
// must act on a single reading: switching the cheat off at a call inside it
// gives the same calls and memory as leaving it on.
void check_single_reading(const Scenario& entry, wdc::cheats::Cheat cheat, std::string_view callee) {
    scenario = &entry;
    compare_stock = tight_arena = false;
    Policies policy;
    policy.cheats[std::size_t(cheat)] = true;
    switched_cheat = cheat;
    int switched = 0;
    for (seed = 1; seed <= entry.seeds; ++seed) {
        Random setup{seed};
        recomp_context ctx = context(setup);
        copy_windows(images[2], boot);
        Guest(images[2].data()).noise(setup, objects, objects_bytes);
        entry.prepare(setup, Guest{images[2].data()}, ctx);
        std::vector<Call> made[2];
        for (int i = 0; i < 2; ++i) {
            copy_windows(images[i], images[2]);
            recomp_context own = ctx;
            own.f_odd = &own.f0.u32h;
            switch_off_after = i == 0 ? "" : callee;
            made[i] = run(entry.native, images[i], own, policy);
        }
        switch_off_after = "";
        if (!wdc::cheats::enabled(cheat)) ++switched;
        if (made[0] != made[1] || images[0] != images[1]) fail("a run with the setting left alone", "a setting changed inside it");
    }
    if (switched == 0) fail("its purpose", "the setting never changed");
    std::cout << entry.name << ": setting changed inside " << switched << " runs\n";
}

// A split screen draws a car twice in a frame. The second view finds no new event,
// and must leave the source that the first has just requested. The next frame frees it.
void check_second_view(const Scenario& entry) {
    constexpr uint32_t car = 0x800BA7F0, scene = 0x800ABE40, sound = 0x800B20D0 + 3 * 12;
    scenario = &entry;
    seed = 0;
    for (const bool requested : {true, false}) {
        Random random{1};
        copy_windows(images[0], boot);
        Guest guest{images[0].data()};
        recomp_context ctx = context(random);
        ctx.f_odd = &ctx.f0.u32h;
        entry.prepare(random, guest, ctx);
        ctx.r4 = address(car);
        guest.word(0x8007E570, scene);
        guest.byte(0x8007E834, 1);
        for (uint32_t none : {0x188u, 0x290u, 0x2F4u, 0xF10u, 0xF14u}) guest.word(car + none, 0);
        guest.word(car + 0xDE4, 1);
        guest.half(car + 0xA0C, 1);
        guest.half(car + 0xA06, 3);
        guest.word(sound, requested ? car : 0);
        guest.half(sound + 4, 0x52);
        run(entry.native, images[0], ctx, Policies{});
        const int sounding = int16_t(guest.word(sound + 4) >> 16), source = int16_t(guest.word(car + 0xA04));
        const bool kept = sounding == 0x52 && source == 3, freed = sounding == -1 && source == -1;
        if (!(requested ? kept : freed)) fail("a split screen", "the source of an event");
    }
}

// The sections of one course as the ROM holds them, see
// tests/extract_track_sections.py, linked in a ring as the loader does.
struct Section {
    std::array<uint32_t, 9> words; // as packed, with file offsets for pointers
    uint32_t points;               // of its model
    int ahead() const { return int(words[7] >> 24); }
    int behind() const { return int(words[7] >> 16 & 0xFF); }
    void set_range(int ahead, int behind) { words[7] = uint32_t(ahead) << 24 | uint32_t(behind) << 16 | (words[7] & 0xFFFF); }
};
struct Course { std::vector<Section> sections; };
std::vector<Course> read_courses(const char* path) {
    std::ifstream file(path, std::ios::binary);
    const auto word = [&] {
        uint8_t bytes[4];
        file.read(reinterpret_cast<char*>(bytes), 4);
        assert(file);
        return uint32_t(bytes[0]) << 24 | uint32_t(bytes[1]) << 16 | uint32_t(bytes[2]) << 8 | bytes[3];
    };
    std::vector<Course> courses(word());
    for (Course& course : courses) {
        course.sections.resize(word());
        for (Section& section : course.sections) {
            for (uint32_t& value : section.words) value = word();
            section.points = word();
        }
    }
    return courses;
}

// Runs the section walk, and the draw of what it lists, from every section of
// every course: as in the ROM, then with one draw distance after another.
void check_courses(const Scenario& walk, const std::vector<Course>& courses) {
    constexpr uint32_t sections = objects + 0x10000, section_bytes = 0x30, table = objects + 0x1D000;
    constexpr uint32_t model = 0x24; // behind the section: address and point count
    constexpr uint32_t unread = objects + 0x1F000; // props, sounds and points: only their addresses matter
    constexpr uint32_t scene = objects + 0x300, path = objects + 0x900;
    constexpr int distances[] = {2, 5, 8, wdc::visibility::unlimited_draw_distance};
    const Course* course = nullptr;
    std::size_t first = 0;
    enum View { Any, Front, Secondary } view = Any;
    int cut_ahead = -1, cut_behind = -1; // links from the first section on that become null
    Scenario entry = walk;
    // Hashed at every call; compare() checks all of memory at the end.
    entry.watch = {{0x8007ED40, 4}, {0x8007E910, 0x20}, {commands, 0x100}, {globals::track_section_list.address, 0x80}};
    entry.prepare = [&](Random& random, Guest guest, recomp_context&) {
        track_globals(random, guest);
        guest.word(0x8007DF70, 1);
        guest.word(objects + 0x4000 + 0x3C4, path);
        guest.word(objects + 0x834, table);
        if (view != Any) {
            guest.word(0x8007E574, 1); // not a four-way screen
            guest.word(scene + 0x7C, view == Secondary);
        }
        const std::size_t count = course->sections.size();
        const auto at = [&](std::size_t i) { return sections + uint32_t(i % count) * section_bytes; };
        for (int i = 0; i < 6; ++i) guest.half(path + i * 24 + 0x3E, uint32_t(first));
        for (std::size_t i = 0; i < count; ++i) {
            guest.word(table + uint32_t(i) * 4, at(i));
            for (uint32_t field = 0; field < 9; ++field) guest.word(at(i) + field * 4, course->sections[i].words[field]);
            guest.word(at(i), at(i + 1));
            guest.word(at(i) + 4, at(i + count - 1));
            guest.word(at(i) + 8, at(i) + model);
            guest.word(at(i) + 0x18, unread);
            guest.word(at(i) + 0x20, unread);
            guest.word(at(i) + model, unread);
            guest.word(at(i) + model + 4, course->sections[i].points);
        }
        empty_props(guest, unread, 0xFF);
        if (cut_ahead >= 0) guest.word(at(first + cut_ahead), 0);
        if (cut_behind >= 0) guest.word(at(first + count - cut_behind) + 4, 0);
    };
    scenario = &entry;
    tight_arena = false;
    const auto run = [&](const Policies& policy) {
        compare_stock = policy.distance == 1;
        compare(compare_stock ? "the original code" : "the frozen translation", compare_stock ? entry.stock : entry.frozen, policy);
        return int(Guest{images[1].data()}.word(0x8007E920));
    };
    seed = 0;
    int longest = 0;
    for (const Course& each : courses) {
        course = &each;
        const int count = int(each.sections.size());
        assert(count > 0 && count <= wdc::visibility::max_track_sections);
        for (first = 0; first < each.sections.size(); ++first) {
            ++seed;
            Policies policy;
            const int stock = run(policy);
            // The ROM's own list has 64 entries.
            assert(stock >= 1 && stock <= 64 && stock <= count);
            longest = std::max(longest, stock);
            policy.distance = distances[seed % std::size(distances)];
            const int listed = run(policy);
            assert(listed >= stock && listed <= count);
            if (policy.distance == wdc::visibility::unlimited_draw_distance) assert(listed == count);
        }
    }
    std::cout << courses.size() << " courses, " << seed << " sections: at most " << longest << " listed by the ROM\n";

    // A null link that ends a walk leaves an empty entry, at any distance.
    course = &courses.front();
    first = 0;
    const int ahead = course->sections[0].ahead(), behind = course->sections[0].behind();
    int empty = 0;
    for (int side = 0; side < 2; ++side) {
        cut_ahead = side == 0 ? ahead - 1 : -1;
        cut_behind = side == 1 ? behind - 1 : -1;
        for (int distance : {1, 2, 5, 8, wdc::visibility::unlimited_draw_distance})
            for (int i = 0; i < 20; ++i) {
                ++seed;
                Policies policy;
                policy.distance = distance;
                const int listed = run(policy);
                if (listed == 1 + ahead + behind) ++empty;
            }
    }
    assert(empty > 0);
    std::cout << "Null last links: " << empty << " lists with an empty entry\n";

    // Rings that no shipped course has, in a front and a secondary view. `most`
    // is what the front view lists. A secondary view takes an eighth of each
    // count, but at least 2, even where the course says 0.
    cut_ahead = cut_behind = -1;
    const auto altered = [&](const char* what, std::size_t count, int front, int back, int distance, int most) {
        Course ring;
        for (std::size_t i = 0; i < count; ++i) {
            ring.sections.push_back(courses.front().sections[i % courses.front().sections.size()]);
            ring.sections.back().set_range(front, back);
        }
        course = &ring;
        const auto fewer = [](int authored) { return std::max(authored >> 3, 2); };
        // A walk that already repeats a section is never extended.
        const int around = fewer(front) + fewer(back);
        const int secondary = 1 + around > int(count) ? 1 + around
            : distance == wdc::visibility::unlimited_draw_distance ? most : 1 + around * distance;
        for (View each : {Front, Secondary}) {
            view = each;
            const int expected = each == Front ? most : secondary;
            for (int i = 0; i < 6; ++i) {
                ++seed;
                Policies policy;
                policy.distance = distance;
                const int listed = run(policy);
                if (listed != expected) fail(what, std::to_string(listed) + " listed, not " + std::to_string(expected));
            }
        }
        view = Any;
    };
    constexpr int unlimited = wdc::visibility::unlimited_draw_distance, capacity = wdc::visibility::max_track_sections;
    for (int distance : {1, 8, unlimited}) altered("a repeated section", 4, 9, 12, distance, 22);
    for (int distance : {1, 8}) {
        altered("no section ahead", 40, 0, 3, distance, 1 + 3 * distance);
        altered("no section behind", 40, 3, 0, distance, 1 + 3 * distance);
    }
    altered("no sections around", 40, 0, 0, unlimited, 40);
        altered("the largest authored counts", 600, 255, 255, 1, 511);
    altered("a full list", capacity, 8, 8, unlimited, capacity);
    altered("a ring longer than the list", capacity + 76, 8, 8, unlimited, capacity);
    std::cout << "Altered rings: repeated sections, zero counts and full lists match\n";
}

int main(int argc, char** argv) {
    assert(argc >= 2);
    std::ifstream file(argv[1], std::ios::binary);
    const std::vector<uint8_t> rom((std::istreambuf_iterator<char>(file)), {});
    assert(rom.size() == 0x1000000);
    // The boot image: ROM 0x1000 onward at 80000400, word-swapped like RDRAM.
    boot.assign(ram_bytes, 0);
    for (uint32_t i = 0; i < 0x100000 - 0x400; ++i) boot[(0x400 + i) ^ 3] = rom[0x1000 + i];
    for (auto& image : images) image = boot;

    auto list = scenarios();
    std::size_t registered = 0;
#define X(name) \
    ++registered; \
    if (std::ranges::none_of(list, [](const Scenario& entry) { return entry.native == name; })) { \
        std::cerr << #name " has no scenario\n"; \
        return 1; \
    }
#include "recovered_entries.inc"
#undef X
    assert(registered == list.size());

    if (argc > 3 && std::string_view(argv[2]) == "--courses") {
        const auto walk = std::ranges::find_if(list, [](const Scenario& entry) { return entry.native == track_list_visible_sections; });
        check_courses(*walk, read_courses(argv[3]));
        return 0;
    }
    const std::string_view only = argc > 2 ? argv[2] : "";
    for (const Scenario& entry : list) {
        if (!only.empty() && only != entry.name) continue;
        scenario = &entry;
        std::size_t recorded = 0;
        for (seed = 1; seed <= entry.seeds; ++seed) {
            Random random{seed * 31337};
            compare_stock = false;
            tight_arena = random.chance(15);
            Policies policy = policies(random);
            // These leave out the pictures between two samples in ways that the
            // translation does not have. wdc_framerate_rom and wdc_frame_rates check them.
            for (std::string_view counting : {"course_sound_request", "tire_marks_age_and_draw", "hud_draw_race", "pause_panel_draw", "race_draw_text", "menu_run_frame"})
                if (entry.name == counting) policy.between = policy.faster_menus = false;
            // Full track detail reached course objects after their recovery; wdc_scene_room checks it.
            if (entry.native == course_object_draw) policy.full_track = false;
            // Small faces reserve larger packet arenas, which the frozen allocator
            // calls do not have; wdc_visibility_rom checks them.
            if (entry.native == race_load) policy.distance = 1, policy.full_track = policy.full_cars = false;
            compare("the frozen translation", entry.frozen, policy);
            recorded += calls.size();
            compare_stock = tight_arena = true;
            if (entry.matches_stock) compare("the original code", entry.stock, Policies{});
        }
        assert(images[0] == images[1]);
        if (entry.native == frame_motion_blur) check_single_reading(entry, wdc::cheats::Cheat::SuperBlur, "frame_callback_is_set");
        if (entry.native == car_sound_update_events) check_second_view(entry);
        std::cout << entry.name << ": " << recorded << " calls\n";
    }
}
