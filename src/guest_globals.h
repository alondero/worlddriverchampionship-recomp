#pragma once
#include "guest_call.h"

// The ROM's variables and tables, one name for each USA address. Every other
// source uses these names; nothing else in src/ spells an address.
//
// globals::name(rdram) reads or writes a value whose type is known. Where a name
// has no type (Block), it is the address of a structure, table or buffer, for
// the field constants of its owner. A bare name converts to a guest address, and
// name.address is the same as a uint32_t.
//
// A comment gives the width where the type does not, the units and the meaning.
// docs/reference/unknowns.md lists the names that start with `unknown_`.
namespace globals {
using wdc::guest::Block;
using wdc::guest::Global;

// Graphics microcode
inline constexpr Block boss_boot{0x8007C6B0};
inline constexpr Block boss_code{0x8007C780};
inline constexpr Block boss_code_end{0x8007D6E0};
inline constexpr Block boss_data{0x800A1CD0};
inline constexpr Block boss_data_end{0x800A2BE0};

// Boot, threads, queues and cartridge
inline constexpr Global<int32_t> unknown_7D6E4{0x8007D6E4}; // when set, a time attack's recorders do not start; no writer known
inline constexpr Global<int32_t> unknown_7D704{0x8007D704}; // what draw_tire_marks starts a race with; no writer known
inline constexpr Global<int32_t> cartridge_latest_request{0x8007D724};
inline constexpr Global<int32_t> cartridge_reads_outstanding{0x8007D728};
inline constexpr Global<int32_t> cartridge_reads_started{0x8007D72C}; // compared with cartridge_reads_finished
inline constexpr Global<int32_t> cartridge_reads_finished{0x8007D730};
inline constexpr Block rsp_done_message{0x8007D734};
inline constexpr Block rdp_done_message{0x8007D738};
inline constexpr Block reset_event_message{0x8007D73C};
inline constexpr Block retrace_message{0x8007D740};
inline constexpr Block controller_queue_message{0x8007D744};
inline constexpr Global<int32_t> frame_buffers{0x8007D748}; // guest address of the first of the two pictures
inline constexpr Global<int32_t> shown_frame_buffer{0x8007D74C}; // guest address of the picture on the television
inline constexpr Global<int32_t> draw_frame_buffer{0x8007D750}; // guest address of the picture being drawn
inline constexpr Global<int32_t> next_draw_frame_buffer{0x8007D754}; // guest address of the picture drawn next
inline constexpr Global<int32_t> requested_display{0x8007D758}; // display descriptor to change to, or 0
inline constexpr Global<int32_t> display{0x8007D75C}; // display descriptor that drawing uses: s32 width, height; stride in pixels at +10
inline constexpr Global<int32_t> queued_display{0x8007D760}; // display descriptor of the last picture handed over
inline constexpr Global<int32_t> shown_display{0x8007D764}; // display descriptor of the picture on the television
inline constexpr Global<int32_t> picture_visible{0x8007D768};
inline constexpr Global<int32_t> game_halted{0x8007D76C}; // framebuffer_swap stops the game at the next swap
inline constexpr Global<int32_t> black_frames{0x8007D770}; // frames the screen stays black
inline constexpr Block profiler_render_modes{0x8007D774}; // u32[2], ORed into the render mode that profiler_draw_bar leaves; no writer known
inline constexpr Global<int32_t> frame_filter{0x8007D77C}; // the RDP's texture filter bits; no reader is known
inline constexpr Global<int32_t> unknown_7D780{0x8007D780}; // set to 0 for each frame; no reader is known
inline constexpr Global<int32_t> frame_dither{0x8007D784}; // the color dither bits to go back to
inline constexpr Global<int32_t> profiler_shown{0x8007D790};
inline constexpr Global<int32_t> race_held{0x8007D794}; // nonzero: the race takes samples without a step
inline constexpr Global<int32_t> draw_car_shadows{0x8007D7F4}; // flag
inline constexpr Global<int32_t> frame_filter_switch{0x8007D7FC}; // flag, toggled by a cheat: bilinear filtering, but see frame_filter
inline constexpr Global<int32_t> draw_cars{0x8007D808}; // flag
inline constexpr Global<int32_t> clear_scene{0x8007D824}; // u32 debug flag
inline constexpr Global<float> aimed_camera_default_angle{0x8007D834}; // 26 degrees
inline constexpr Global<int32_t> before_swap_rdp_callback{0x8007D840}; // one-shot callback
inline constexpr Global<int32_t> before_swap_callback{0x8007D844}; // one-shot callback
inline constexpr Global<int32_t> frame_callback{0x8007D848}; // Dispatcher function VA.
inline constexpr Global<int32_t> screen_blanked{0x8007D84C};
inline constexpr Global<int32_t> pads_reading{0x8007D850}; // flag
inline constexpr Global<int32_t> retrace_count{0x8007D854};
inline constexpr Global<int32_t> rumble_holds{0x8007D858};
inline constexpr Global<int32_t> cartridge_delayed_count{0x8007D85C};
inline constexpr Global<int32_t> cartridge_fixed_buffers{0x8007D860};
inline constexpr Global<int32_t> cartridge_stream_buffers{0x8007D864};
inline constexpr Block cheat_view_above{0x8007DAD4}; // float32 x, y, z: 0, 0, 4
inline constexpr Global<int32_t> red_skid_marks{0x8007DC20}; // flag
inline constexpr Block button_codes{0x8007DC48};

// Recordings and drivers
inline constexpr Global<int32_t> race_recording{0x8007DD00}; // the last race; its first word is its size in bytes
inline constexpr Global<int32_t> ghost_recording{0x8007DD04}; // the same for the Time Attack ghost
inline constexpr Global<uint16_t> driver_samples{0x8007DD10}; // wraps
inline constexpr Global<uint16_t> driver_samples_last{0x8007DD14}; // for how long the first player has been last
inline constexpr Block driver_model_pace{0x8007DD18}; // float32[35], a model's speed on a racing line
inline constexpr Block race_standings{0x8007DDB0}; // the race's standings: car pointers in finishing order first
inline constexpr Block race_lap_count{0x8007DDF4}; // s32
inline constexpr Block race_against{0x8007DDF8}; // s32, nonzero when places against other cars count

// Smoke
inline constexpr Block smoke_normal_dither{0x8007DE20}; // display list that restores the dither for whatever is drawn next
inline constexpr Block smoke_mode{0x8007DE38}; // display list for smoke without dither; one with noise follows
inline constexpr Block dirt_mode{0x8007DE68}; // display list for dirt without dither; one with noise follows
inline constexpr Block smoke_texture_setup{0x8007DE98}; // display list, equal to dirt_texture_setup
inline constexpr Block dirt_texture_setup{0x8007DED8}; // display list, equal to smoke_texture_setup
inline constexpr Block puff_lists{0x8007DF18}; // addresses of smoke_mode_table, smoke_texture_table and smoke_color_table

// Race state
inline constexpr Global<int32_t> cars_simulated{0x8007DF40}; // 0 when cars are only placed on the ground
inline constexpr Global<int32_t> race_leaving{0x8007DF44}; // Transition request flag.
inline constexpr Global<int32_t> race_fade{0x8007DF48}; // 0..255, how dark the picture is
inline constexpr Global<int32_t> race_fade_step{0x8007DF4C}; // levels of 255 per sample
inline constexpr Block race_fade_color{0x8007DF50}; // s32[3]: red, green, blue
inline constexpr Global<int32_t> race_track_number{0x8007DF5C};
inline constexpr Block race_track_mirrored{0x8007DF60};
inline constexpr Block race_track_reversed{0x8007DF64};
inline constexpr Block race_course{0x8007DF68};
inline constexpr Global<int32_t> draw_sky{0x8007DF6C}; // flag
inline constexpr Global<int32_t> draw_track{0x8007DF70}; // flag
inline constexpr Global<int32_t> draw_props{0x8007DF74}; // flag
inline constexpr Global<int32_t> draw_reflections{0x8007DF78}; // flag
inline constexpr Global<int32_t> black_cars{0x8007DF7C}; // flags
inline constexpr Global<int32_t> pink_cars{0x8007DF80}; // flags
inline constexpr Global<int32_t> draw_tire_marks{0x8007DF84}; // flag
inline constexpr Global<int32_t> race_results_ready{0x8007DF88}; // the results are filed
inline constexpr Global<int32_t> unknown_7DF90{0x8007DF90}; // cleared at boot; no reader known
inline constexpr Global<int32_t> replay_activity{0x8007DF94}; // 0 none, 1 recording, 2 playing back
inline constexpr Global<int32_t> replay_slow_motion{0x8007DF98}; // frames left out after each sample, 0..6
inline constexpr Global<int32_t> replay_samples_left_out{0x8007DF9C}; // of those, still to come
inline constexpr Global<int32_t> replay_held{0x8007DFA0}; // the race stands still
inline constexpr Global<int32_t> replay_single_step{0x8007DFA4};
inline constexpr Block race_recorder{0x8007DFA8};
inline constexpr Block ghost_recorder{0x8007E028};
inline constexpr Global<int32_t> race_next_callback{0x8007E0A8}; // a dispatcher callback
inline constexpr Global<int32_t> picture_blur{0x8007E0AC}; // how much of the last picture stays; 0 in a race, unless a cheat sets it
inline constexpr Block race_results{0x8007E0B0};
inline constexpr Global<int32_t> race_results_first_place{0x8007E130}; // results[0] + 0x80
inline constexpr Block race_finishing_cars{0x8007E510}; // s32[8], car index for each place
inline constexpr Global<int32_t> race_steps{0x8007E530}; // simulation steps; the race loader sets -1
inline constexpr Block tire_mark_puff_spread{0x8007E540}; // float32[7], 1.1 to 1.8

// Scenes and cameras
inline constexpr Global<int32_t> active_scene{0x8007E570}; // two scenes per player
inline constexpr Global<int32_t> scene_count{0x8007E574}; // two for each player
inline constexpr Global<int32_t> scene_layout{0x8007E578}; // how the players' views share the picture
inline constexpr Global<int32_t> next_scene_layout{0x8007E57C}; // src/game_scene_layout.cpp
inline constexpr Global<int32_t> scene_players{0x8007E580}; // s32 player count
inline constexpr Global<int32_t> next_scene_players{0x8007E584}; // src/game_scene_layout.cpp
inline constexpr Global<int32_t> track_mirrored{0x8007E588}; // the track is drawn reversed
inline constexpr Global<int32_t> next_flight{0x8007E58C}; // of the cameras that fly along the track
inline constexpr Global<float> flight_seconds_left{0x8007E590}; // float32 seconds
inline constexpr Global<int32_t> flight_camera{0x8007E594}; // the camera record that flies along the track, or 0
inline constexpr Global<int32_t> intro_cameras{0x8007E598}; // camera changes since the introduction began
inline constexpr Block attract_view_kinds{0x8007E59C}; // s32[6] view kinds
inline constexpr Global<int32_t> high_resolution_scenes{0x8007E5B4}; // s32 flag: the letterboxed high resolution picture
inline constexpr Global<int32_t> next_high_resolution_scenes{0x8007E5B8};
inline constexpr Block hud_full_low{0x8007E5BC};
inline constexpr Block hud_rows_low{0x8007E5D4};
inline constexpr Block hud_full_high{0x8007E5EC};
inline constexpr Block hud_rows_high{0x8007E604};
inline constexpr Block hud_letterbox_low{0x8007E61C};
inline constexpr Block hud_columns_low{0x8007E634};
inline constexpr Block hud_letterbox_high{0x8007E64C};
inline constexpr Block hud_columns_high{0x8007E664};
inline constexpr Block scene_fog_material{0x8007E680};
inline constexpr Block world_up{0x8007E6E0}; // float32[3]
inline constexpr Block world_origin{0x8007E6F0}; // float32[3], zeros
inline constexpr Global<int32_t> random_seed{0x8007E700}; // read by random_next

// Car physics
inline constexpr Block steering_lock_by_speed{0x8007E710}; // float32[16], radians at 0, 10, ... 150 mph
inline constexpr Global<int32_t> race_sample_count{0x8007E750};
inline constexpr Block straight_down{0x8007E754}; // float32[3]
inline constexpr Global<int32_t> car_touching_wall{0x8007E760}; // a wall was or is being hit
inline constexpr Global<int32_t> car_integrated{0x8007E764}; // the car that the derivative callback works on
inline constexpr Global<float> car_step_seconds{0x8007E768};
inline constexpr Global<int32_t> car_integrator{0x8007E76C}; // 0 automatic, 1 Euler, else second order
inline constexpr Block surface_bumps{0x8007E770}; // float32 by surface number
inline constexpr Block surface_drag{0x8007E788}; // float32 by surface number
inline constexpr Block surface_grip{0x8007E7A0}; // float32 by surface number
inline constexpr Block wall_contact_half_size{0x8007E7C0}; // float32 length, width: 2.22, 0.996
inline constexpr Block wall_contact_corners{0x8007E7D0}; // float32[4][2], car axes
inline constexpr Block car_contact_corners{0x8007E7F0}; // float32[4][2], car axes, clockwise
inline constexpr Block car_contact_half_size{0x8007E818}; // float32 length, width, height: 2.22, 0.996, 1
inline constexpr Global<int32_t> ground_found{0x8007E824};

// Car sounds
inline constexpr Global<uint8_t> sound_stereo{0x8007E830}; // always 1
inline constexpr Global<uint8_t> sound_source_count{0x8007E834}; // positional sources in use
inline constexpr Global<uint8_t> sound_extra_count{0x8007E838};
inline constexpr Global<uint8_t> sound_silenced{0x8007E83C}; // flag: the voices are silent
inline constexpr Global<uint8_t> sound_silencing{0x8007E840}; // flag, for a race that stands still
inline constexpr Global<uint8_t> sound_write_bank{0x8007E844}; // 0 or 1
inline constexpr Global<uint8_t> sound_read_bank{0x8007E848};
inline constexpr Global<uint8_t> sound_previous_count{0x8007E84C};
inline constexpr Global<uint8_t> sound_voice_count{0x8007E850}; // 4 or 8
inline constexpr Global<int16_t> surface_sound{0x8007E854}; // sound of the ground under the car; -1 in the air
inline constexpr Global<int16_t> positional_sounds_on{0x8007E858};
inline constexpr Global<int32_t> sound_filling_requests{0x8007E85C}; // the bank being filled
inline constexpr Global<int32_t> sound_active_requests{0x8007E860}; // this frame's by distance
inline constexpr Global<int32_t> sound_previous_requests{0x8007E864}; // the last frame's
inline constexpr Global<int16_t> pending_sound{0x8007E868}; // played with the next frame
inline constexpr Block pending_sound_source{0x8007E86C}; // 12-byte source record
inline constexpr Global<int16_t> scrape_count{0x8007E878};

// Drawing cars, track and sky
inline constexpr Block car_detail_levels{0x8007E880}; // 8 bytes: float32 threshold, u16, u16 draw flags; 0 ends
inline constexpr Global<int32_t> small_cars{0x8007E8D0};
inline constexpr Global<int32_t> reflection_vectors{0x8007E8D4};
inline constexpr Block sky_matrix{0x8007E8E0}; // 1/32 scale and no offset, in the RSP's form
inline constexpr Global<int32_t> track_visible_sections{0x8007E920};
inline constexpr Global<int32_t> track_section_matrix{0x8007E924}; // 1/32 scale around the camera, in the RSP's form
inline constexpr Global<int32_t> track_prop_matrix{0x8007E928};
inline constexpr Global<int32_t> target_speeds_shown{0x8007E92C}; // the race is the target speed kind
inline constexpr Global<int32_t> track_material_threshold{0x8007E930}; // distance levels drawn with the usual materials
inline constexpr Block track_secondary_levels{0x8007E934}; // s32[7]
inline constexpr Block track_split_levels{0x8007E950}; // s32[7]
inline constexpr Block mark_materials{0x8007ED18};

// Frame lists
inline constexpr Global<int32_t> scene_commands{0x8007ED40}; // where the next command goes in the first pass's list: what to draw, and where
inline constexpr Global<int32_t> scene_commands_start{0x8007ED50}; // the scene arena, also used while loading
inline constexpr Global<int32_t> scene_commands_capacity{0x8007ED54}; // size of the scene arena in units of 8 bytes
inline constexpr Global<int32_t> viewport_depth_scale{0x8007ED58};
inline constexpr Global<int32_t> viewport_depth_offset{0x8007ED5C};
inline constexpr Global<int32_t> viewport{0x8007ED60}; // N64 viewport; s16 vertical scale at +2, quarter pixels
inline constexpr Global<uint16_t> perspective_scale{0x8007ED64};
inline constexpr Global<int32_t> scene_view_matrix{0x8007ED68}; // view and projection in the RSP's form
inline constexpr Global<int32_t> scene_camera{0x8007ED6C}; // float32 matrix, position at +0x30
inline constexpr Global<int32_t> most_scene_commands{0x8007ED70}; // s32; no reader known
inline constexpr Global<int32_t> rsp_signals_expected{0x8007ED74};
inline constexpr Global<int32_t> menu_button_seen{0x8007ED78}; // u32 that a pad button sets in menus; no reader known
inline constexpr Global<int32_t> next_graphics_task{0x8007ED80}; // 0 or 1
inline constexpr Global<int32_t> frame_commands{0x8007ED84}; // the frame's command list, where the next command goes
inline constexpr Global<int32_t> frame_commands_start{0x8007ED88};
inline constexpr Global<int32_t> frame_drawing{0x8007ED8C}; // past the setup of frame_begin_list; no reader known
inline constexpr Global<int32_t> packet_capacity{0x8007ED90};
inline constexpr Global<int32_t> packet_bank{0x8007ED94};
inline constexpr Global<int32_t> bucket_heads{0x8007ED98}; // depth buckets; 0 before they are set up
inline constexpr Global<int32_t> bucket_tails{0x8007ED9C}; // the last packet of each bucket; its head while it is empty
inline constexpr Global<int32_t> bucket_count{0x8007EDA0};
inline constexpr Block rsp_empty_sublist{0x8007EDA8};
inline constexpr Global<int32_t> graphics_task_running{0x8007EDB8};
inline constexpr Global<int32_t> clear_frames{0x8007EDBC}; // frames that still clear the whole picture
inline constexpr Global<int32_t> next_frame_buffer_index{0x8007EDC0}; // 0 or 1
inline constexpr Global<int32_t> latest_scissor{0x8007EDC4}; // its list; no reader known
inline constexpr Block blend_setup{0x8007EDC8}; // static display lists
inline constexpr Block blend_restore{0x8007EE38}; // static display lists
inline constexpr Block picture_setup{0x8007EE50}; // display list: modes, primitive depth, blend color
inline constexpr Block profiler_wait_label{0x8007EE88}; // profiler labels
inline constexpr Block sky_setup{0x8007EEA0}; // display list: texture tiles and the combiner

// Polygons and fog
inline constexpr Global<int32_t> clipped_triangle_count{0x8007EF00};
inline constexpr Block clip_planes{0x8007EF04};
inline constexpr Global<int32_t> nearest_reciprocal{0x8007EF44}; // for that depth, see scene_draw_nodes
inline constexpr Global<int32_t> use_fog_alpha{0x8007EF48}; // the fog's alpha replaces that of the color
inline constexpr Global<int32_t> hidden_faces{0x8007EF4C}; // a polygon with one of these flags is not drawn
inline constexpr Global<int32_t> fog_on{0x8007EF50}; // s32; nothing reads it
inline constexpr Global<int32_t> fog_allowed{0x8007EF54}; // 1; nothing changes it
inline constexpr Global<int32_t> polygon_winding{0x8007EF58}; // 0, or -1 when mirrored; flips the area test

// Car parts
inline constexpr Block car_near_part_lists{0x8007EF60};
inline constexpr Block car_far_part_lists{0x8007F628};
inline constexpr Global<int32_t> car_detail_steps{0x8007F748}; // how far src/game_car_draw.cpp lowers a car's detail
inline constexpr Global<int32_t> car_least_detail{0x8007F74C};
inline constexpr Global<int32_t> car_drawn_detail{0x8007F750};
inline constexpr Block car_part_kind_table{0x8007F754};
inline constexpr Block car_part_kinds{0x8007F7AC};
inline constexpr Block car_solid_combiners{0x8007F7D8}; // by part kind
inline constexpr Block car_clear_combiners{0x8007F808}; // by part kind
inline constexpr Block car_solid_blenders{0x8007F838};
inline constexpr Block car_clear_blenders{0x8007F878};
inline constexpr Block car_part_tiles{0x8007F8B8}; // u32[8] each: texture size and palette
inline constexpr Global<int32_t> car_reflection_column{0x8007F998}; // 0 to 511: which part of the surroundings it reflects
inline constexpr Block car_body_setup{0x8007F9A0};
inline constexpr Block car_shadow_setup{0x8007FA08};
inline constexpr Block car_rim_pictures{0x8007FA30};
inline constexpr Block car_restore_setup{0x8007FA58};
inline constexpr Global<int32_t> cars_aside_count{0x8007FA70}; // cars put aside in this scene

// Lamps, sun and weather
inline constexpr Global<int32_t> glow_enabled{0x8007FA80}; // 1 in the ROM
inline constexpr Block glow_texture_files{0x8007FA84}; // ROM start and end of each
inline constexpr Block sun_sprites{0x8007FAB4};
inline constexpr Block head_light_sprites{0x8007FC34};
inline constexpr Block tail_light_sprites{0x8007FC54};
inline constexpr Block glow_sprite_setup{0x8007FC78}; // display lists
inline constexpr Block glow_mark_setup{0x8007FCF8}; // display lists
inline constexpr Global<int32_t> weather_number{0x8007FD50};
inline constexpr Global<int32_t> weather{0x8007FD54}; // its record; s32 flags at +14
inline constexpr Block weathers{0x8007FD5C}; // from "Day" to "Morning Fog"

// Profiler
inline constexpr Global<int32_t> profiler_bank{0x8007FD30}; // 0 or 1: the frame being recorded
inline constexpr Global<int32_t> profiler_unused_time{0x8007FD38}; // cleared, never read
inline constexpr Global<int32_t> profiler_frame_start{0x8007FD3C}; // u32 ticks
inline constexpr Global<int32_t> profiler_frames_to_hold{0x8007FD40};

// Input samples
inline constexpr Block sample_step{0x8007FDF0}; // u64 counts, high word first; 0 measures them
inline constexpr Block sample_clock{0x8007FDF8}; // u64 counts
inline constexpr Block sample_last_stamp{0x8007FE00}; // u64, the clock at the last sample
inline constexpr Global<int32_t> sample_last_count{0x8007FE08}; // osGetCount then
inline constexpr Global<int32_t> sample_worker_running{0x8007FE10}; // u32; the VI thread and the swap then wake it
inline constexpr Global<int32_t> samples_waiting{0x8007FE14}; // 0 to 8
inline constexpr Global<int32_t> oldest_sample{0x8007FE18}; // s32 index
inline constexpr Global<int32_t> sample_poll_divider{0x8007FE1C}; // retraces left out between two samples
inline constexpr Global<int32_t> sample_callback{0x8007FE24}; // function called with each new snapshot, or 0
inline constexpr Block sample_ring_lock{0x8007FE28}; // OSMesgQueue holding one message: free
inline constexpr Block serial_bus_lock{0x8007FE44}; // the same, for the controller bus
inline constexpr Global<int32_t> sample_pak_request{0x8007FE60}; // the last message of pak_requests

// Frame memory and the 2D overlay
inline constexpr Global<int32_t> scene_data{0x8007FE70}; // where the last data of the scene arena starts; grows down
inline constexpr Global<int32_t> packet_cursor{0x8007FE74}; // where the next packet goes in the picture's arena
inline constexpr Global<int32_t> scene_matrix_count{0x8007FE78}; // matrices of the first pass; nothing reads it
inline constexpr Global<int32_t> overlay_x_shift{0x8007FE80}; // s32 left shifts
inline constexpr Global<int32_t> overlay_y_shift{0x8007FE84}; // s32 left shifts
inline constexpr Global<int32_t> sprite_commands_after{0x8007FE88};
inline constexpr Block sprite_current_setup{0x8007FE8C};
inline constexpr Block sprite_current_texture{0x8007FE90};
inline constexpr Block sprite_current_colors{0x8007FE94};
inline constexpr Block sprite_no_perspective{0x8007FE98}; // display list in the ROM's data
inline constexpr Block sprite_normal_drawing{0x8007FEB0}; // display list in the ROM's data
inline constexpr Block hud_white{0x8007FF40};
inline constexpr Block hud_yellow{0x8007FF60};
inline constexpr Block hud_red{0x8007FF80};
inline constexpr Block map_dot_shadow{0x8007FFA0};
inline constexpr Block map_own_dot{0x8007FFB0};
inline constexpr Block map_rival_dot{0x8007FFC0};
inline constexpr Block sprite_wrong_way{0x80080030};
inline constexpr Block sprite_mph_low{0x80080098};
inline constexpr Block sprite_other_unit_low{0x80080100};
inline constexpr Block sprite_dial_units{0x80080168};
inline constexpr Block sprite_text{0x800801D0};
inline constexpr Block sprite_narrow_text{0x80080238};
inline constexpr Block sprite_map{0x800802A0};
inline constexpr Block sprite_large_digits{0x80080308};
inline constexpr Global<int32_t> sprite_large_digit_colors{0x80080324};
inline constexpr Block sprite_small_digits{0x80080370};
inline constexpr Block sprite_dial{0x800803D8};
inline constexpr Block sprite_dial_cap{0x80080440};
inline constexpr Block sprite_small_dial{0x800804A8};
inline constexpr Block sprite_small_dial_cap{0x80080510};
inline constexpr Block sprite_needle{0x80080578};
inline constexpr Global<int32_t> unknown_8059C{0x8008059C}; // cleared; no reader known
inline constexpr Block digit_cells{0x800805A0}; // s32 s, t for each
inline constexpr Block hud_digit{0x800805F0};
inline constexpr Global<int32_t> hud_narrow_font_used{0x80080640}; // the other font is in use
inline constexpr Block hud_narrow_font{0x80080644};
inline constexpr Block hud_wide_font{0x800809B4};
inline constexpr Block digit_places{0x80080D24}; // s32[7], the last digit first
inline constexpr Block narrow_digit_places{0x80080D40}; // s32[7], the last digit first
inline constexpr Block needle_left{0x80080D5C};
inline constexpr Block needle_right{0x80080D6C};
inline constexpr Block needle_tip{0x80080D7C};
inline constexpr Global<int32_t> hud_target_frames{0x80080D8C};
inline constexpr Global<int32_t> race_car_count{0x80080D90}; // Race roster length in cars.
inline constexpr Global<int32_t> race_human_count{0x80080D94}; // players in this race

// Car models
inline constexpr Block shadow_flat_polygons{0x80080DA0}; // in the ROM's data
inline constexpr Block shadow_cast_polygons{0x80080E00}; // in the ROM's data
inline constexpr Global<int32_t> car_loading_in_steps{0x80080F00}; // the car that is being loaded in steps, or 0
inline constexpr Block shadow_box_places{0x80080F04}; // float32[12][2][3], parts of the box
inline constexpr Block car_model_records{0x80081030};

// Track
inline constexpr Global<int32_t> track{0x800821B0}; // track data; +0x20 mesh table
inline constexpr Global<int32_t> track_loaded_course{0x800821B8}; // `loaded_course` of the track
inline constexpr Block skid_marks{0x800821C0};
inline constexpr Block car_light_direction{0x80090108};
inline constexpr Block map_texels{0x80090120};
inline constexpr Block map_offsets{0x80090920};
inline constexpr Block map_scales{0x80090928};
inline constexpr Block map_edge_coverage{0x80090940}; // u8[16]
inline constexpr Block track_records{0x80090950}; // 0x44 bytes each

// Car setup and the race's configuration
inline constexpr Block car_handling{0x80090CD0};
inline constexpr Global<int32_t> boost_enabled{0x80092350}; // the EVILROB car is in play
inline constexpr Block next_race{0x80092360}; // the race setup, src/game_career_object.h; first word: s32 human players
inline constexpr Global<int32_t> next_race_drivers{0x80092364};
inline constexpr Block next_race_player_model{0x80092368}; // s32[2], each player's car model
inline constexpr Global<int32_t> next_race_track_number{0x800923D0};
inline constexpr Global<int32_t> next_race_mirrored{0x800923D8};
inline constexpr Global<int32_t> next_race_laps{0x800923E0};
inline constexpr Global<int32_t> next_race_kind{0x800923E4}; // in the race setup
inline constexpr Global<int32_t> next_race_is_replay{0x800923E8}; // `replay` of `next_race`
inline constexpr Global<float> next_race_rival_time{0x800923EC};
inline constexpr Global<float> next_race_best_lap{0x800923F0};
inline constexpr Global<int32_t> next_race_event{0x800923F4}; // 0..19
inline constexpr Global<int32_t> next_race_event_race{0x800923F8}; // 0..5
inline constexpr Global<int32_t> next_race_catch_up{0x800923FC};

// Controller Pak manager
inline constexpr Block pak_ready{0x80092410}; // u8[4], a controller answers
inline constexpr Global<int32_t> pak_port{0x80092414}; // the port in use
inline constexpr Global<int32_t> pak_selected_note{0x80092418}; // 0..15
inline constexpr Global<int32_t> pak_first_note{0x8009241C}; // 0..7, in the list's top row
inline constexpr Block pak_characters{0x80092420}; // char[66]
inline constexpr Global<uint8_t> no_pak_dark{0x80092464};
inline constexpr Global<int32_t> no_pak_choice{0x80092468};
inline constexpr Global<uint8_t> new_pak_dark{0x8009246C};
inline constexpr Global<uint8_t> pak_row_dark{0x80092470}; // see Screen::blink
inline constexpr Global<uint8_t> no_pak_room_dark{0x80092474};
inline constexpr Global<int32_t> no_pak_room_choice{0x80092478};

// Faults and the heap
inline constexpr Global<int32_t> fault_reason{0x80092490}; // text or 0
inline constexpr Global<int32_t> heap_start{0x800924A0}; // guest address
inline constexpr Global<int32_t> heap_end{0x800924A4}; // guest address
inline constexpr Global<int32_t> heap_frame_buffer_bytes{0x800924A8}; // reserved at the start
inline constexpr Global<int32_t> heap_free_end{0x800924AC}; // first byte in use, counted from heap_start

// zlib
inline constexpr Block zlib_border{0x800924B0}; // u32[19], the order in which bit length code lengths are sent
inline constexpr Block zlib_cplens{0x80092530}; // u32[31], copy lengths of codes 257 and up
inline constexpr Block zlib_cplext{0x800925AC}; // u32[31], extra bits for them
inline constexpr Block zlib_cpdist{0x80092628}; // u32[30], copy distances
inline constexpr Block zlib_cpdext{0x800926A0}; // u32[30], extra bits for them
inline constexpr Global<int32_t> zlib_fixed_built{0x80092718};
inline constexpr Block zlib_inflate_mask{0x80092720}; // u32[17], the low 0 to 16 bits

// Music and sound
inline constexpr Global<int32_t> music_enabled{0x800927A0}; // the mixer's channels 0 to 5 are not for effects
inline constexpr Global<int32_t> music_volume{0x800927A4}; // 0 to 64, from the settings
inline constexpr Block music_sine_table{0x800927A8}; // u8[32], half a period
inline constexpr Block music_period_table{0x800927D8}; // u16, 8 per semitone; 8 more precede it for negative finetunes
inline constexpr Global<uint8_t> music_tempo{0x8009289C}; // in BPM: 2/5 of it is the ticks per second
inline constexpr Global<uint8_t> music_global_volume{0x800928A0}; // 0 to 64
inline constexpr Global<uint16_t> music_current_order{0x800928A4};
inline constexpr Global<int32_t> voice_next_request{0x800928B0};
inline constexpr Global<int32_t> mix_plan_index{0x800928B4}; // 0 or 1: the plan being filled
inline constexpr Block mix_plan_blocks{0x800928B8}; // u32[2]
inline constexpr Global<int32_t> mix_write_offset{0x800928C0};
inline constexpr Global<int32_t> mix_previous_offset{0x800928C4};
inline constexpr Block music_song_banks{0x800928E0}; // u32[19]: cartridge addresses
inline constexpr Block music_songs{0x8009292C}; // u32[19]: cartridge addresses
inline constexpr Global<uint8_t> audio_ready{0x80092978}; // only written
inline constexpr Global<int32_t> effects_volume{0x8009297C}; // 0 to 63
inline constexpr Block faders{0x80092980}; // s32* for each fader
inline constexpr Block fader_outputs{0x8009298C}; // s32* for each fader
inline constexpr Global<int32_t> music_last_song{0x80092994}; // -1 before the first
inline constexpr Block sound_effects{0x800929A0}; // {u32 cartridge start, u32 end} for each sound effect

// Pause menu, results and the start
inline constexpr Global<int32_t> pause_next{0x80092C50}; // race_held after this frame
inline constexpr Global<int32_t> pause_blink{0x80092C54};
inline constexpr Global<int32_t> pause_only_player{0x80092C58}; // s32; -1 for no player
inline constexpr Global<int32_t> credits_first{0x80092C60};
inline constexpr Global<int32_t> results_song_frames{0x80092C64}; // how long the song has played
inline constexpr Global<int32_t> results_fade_frames{0x80092C68}; // how long the old song has faded
inline constexpr Global<uint8_t> results_loading{0x80092C6C}; // flag: the new song is being loaded
inline constexpr Global<uint8_t> results_fading{0x80092C70}; // flag: the old song fades
inline constexpr Global<int32_t> results_song{0x80092C74}; // the song wanted next
inline constexpr Global<uint8_t> results_page_shown{0x80092C78}; // 0 for the frame in which a page gets its texts
inline constexpr Global<uint8_t> results_texts_wanted{0x80092C7C}; // results_start_page has to set them
inline constexpr Global<int32_t> race_text_blink{0x80092C80};
inline constexpr Global<int32_t> credits_page{0x80092C84};
inline constexpr Global<int32_t> results_question_updates{0x80092C88};
inline constexpr Global<uint8_t> credits_ready{0x80092C8C}; // race_continue_after_championship_round loaded the first page
inline constexpr Block place_names{0x80092C90}; // char*[8], "first place" to "last place"
inline constexpr Global<int32_t> results_page{0x80092CB0}; // s32 Page
inline constexpr Global<float> countdown_seconds_left{0x80092CC0}; // 0 once the start is over
inline constexpr Global<int32_t> countdown_announced{0x80092CC4}; // words already sounded, 0 to 4
inline constexpr Global<int32_t> cars_held{0x80092CC8}; // cars wait for the start
inline constexpr Block countdown_words{0x80092D10};
inline constexpr Global<int32_t> countdown_word_color{0x80092D2C};
inline constexpr Global<int32_t> countdown_samples{0x80092D34}; // for the blinking
inline constexpr Block countdown_word_sounds{0x80092D38}; // s32[5]: 79 for a number and 7A for "RACE!"; the first is unused
inline constexpr Block countdown_automatic_width{0x80092D94};
inline constexpr Block countdown_three{0x80092DAC};
inline constexpr Block countdown_two{0x80092DB4};
inline constexpr Block countdown_one{0x80092DBC};
inline constexpr Block countdown_race{0x80092DC4};
inline constexpr Block countdown_automatic{0x80092DCC}; // "AT"
inline constexpr Block countdown_manual{0x80092DD4}; // "MT"

// Rumble
inline constexpr Global<uint8_t> rumble_redetect{0x80092DE0};
inline constexpr Global<uint8_t> rumble_enabled{0x80092DE4};
inline constexpr Global<int32_t> rumble_idle_detected{0x80092DEC};
inline constexpr Global<int32_t> rumble_ever_reset{0x80092DF0};
inline constexpr Block rumble_surfaces{0x80092DF4};

// Menu frame
inline constexpr Global<uint8_t> menu_slow_updates{0x80092E14}; // one menu update in 16
inline constexpr Block introduction_race_setup{0x80092E18}; // its race setup
inline constexpr Global<int32_t> menu_fixed_updates{0x80092EB8}; // nonzero: the menu runs two updates a frame and reads no pads
inline constexpr Global<uint8_t> menu_active{0x80092EBC};
inline constexpr Global<uint8_t> menu_demo_starting{0x80092EC0};
inline constexpr Global<int32_t> menu_demo{0x80092EC4};
inline constexpr Global<uint8_t> menu_power_on{0x80092EC8};
inline constexpr Global<int32_t> menu_idle_frames{0x80092ECC}; // since the title page opened
inline constexpr Block race_song_order{0x80092ED0}; // s32[5]: the race songs in the order they play
inline constexpr Global<int32_t> race_next_song{0x80092EE4}; // index into race_song_order
inline constexpr Global<uint8_t> menu_screen{0x80092EE8};
inline constexpr Global<int32_t> menu_screen_page{0x80094810};
inline constexpr Block menu_blank_matrix{0x80094F44}; // all zeros, until the preview aims the camera
inline constexpr Global<int32_t> unknown_94F90{0x80094F90}; // cleared; no reader known
inline constexpr Global<int32_t> menu_update_counter{0x80094F94};
inline constexpr Block menu_pictures{0x80094FA0};

// Fonts and texts
inline constexpr Block baby_glyph_cells{0x80095160};
inline constexpr Block small_glyph_columns{0x80095240};
inline constexpr Block ticker_glyph_columns{0x80095320};
inline constexpr Block number_glyph_columns{0x80095400};
inline constexpr Block game_glyph_cells{0x80095438};
inline constexpr Block small_game_glyph_cells{0x80095528};
inline constexpr Block glyph_symbols{0x80095618}; // 0123456789-#*!@&)(|<>':~_.,?^+/="
inline constexpr Block glyph_digits{0x8009563C}; // 0123456789:.+
inline constexpr Block name_entry_keys{0x80095650}; // u8[7][7]: a to z, 0 to 9, -#*!@&:()|, a space, < and ~
inline constexpr Global<int32_t> message_offset{0x80095684}; // s32 added to the message; nothing sets it
inline constexpr Global<int32_t> screen_skip_update{0x80095688}; // transitions run in every other update

// Career tables
inline constexpr Block team_names{0x80095690}; // char*, one for each team
inline constexpr Block team_owner_names{0x800956CC}; // char*, one for each team
inline constexpr Block team_cities{0x80095708}; // char*, one for each team
inline constexpr Block career_rank_points{0x80095744}; // s32[30]: points for ranks 30 to 1
inline constexpr Block team_pictures{0x800957BC}; // s32 cartridge address, one for each team
inline constexpr Block team_owner_pictures{0x800957F8}; // for each team: the owner calm, angry and happy
inline constexpr Block team_art{0x800958AC}; // for each team: helmet, logo, flag, portrait
inline constexpr Block course_palettes{0x800959A0}; // s32 ROM start and end
inline constexpr Block course_pictures{0x800959F0}; // s32[3], one for each layout
inline constexpr Block event_pictures{0x80095A68}; // s32 cartridge address, one for each event
inline constexpr Block event_names{0x80095AC0};
inline constexpr Block career_race_points{0x80095B10}; // s32[8]: career points for a place, before `prize`
inline constexpr Block event_race_points{0x80095B30}; // s32[8]: standings points for a place
inline constexpr Block event_bonuses{0x80095B50}; // s32[4] for each event: gold, silver, bronze, pole
inline constexpr Block career_events{0x80095C90}; // 0x20 bytes each
inline constexpr Block event_qualifying_seconds{0x80095F10}; // s32[20][6]: the first rival's lap
inline constexpr Block event_needed_cups{0x800960F0}; // s32[20][3]: gold, silver, bronze
inline constexpr Block event_first_rivals{0x800961E0}; // s32[20], a place in `pace_order` for each event
inline constexpr Block car_pace_order{0x80096230}; // s32[35], the models from slow to fast
inline constexpr Block arcade_car_rows{0x800962BC}; // s16[35][9]
inline constexpr Block career_tracks{0x80096534}; // 0x50 bytes each: names, distances and the best results
inline constexpr Block built_in_replay_setup_1{0x80097754};
inline constexpr Block built_in_replay_setup_2{0x800977F4};
inline constexpr Block built_in_replay_setup_3{0x80097894};
inline constexpr Block built_in_replay_setup_4{0x80097934};
inline constexpr Block built_in_replay_setup_5{0x800979D4};
inline constexpr Block built_in_replay_setup_6{0x80097A74};
inline constexpr Block built_in_replay_setup_7{0x80097B14};
inline constexpr Block built_in_replay_setup_8{0x80097BB4};
inline constexpr Block built_in_replay_setup_9{0x80097C54};
inline constexpr Block career{0x80097D00};
inline constexpr Block team_car_names{0x80098E04};
inline constexpr Block menu_label_table{0x80098E40}; // per page: s32 first label, s32 label count
inline constexpr Block menu_page_entries{0x80098FB8};
inline constexpr Global<int32_t> name_entry_next_page{0x800990FC}; // where the end key of the name entry leads
inline constexpr Global<int32_t> menu_page{0x80099828};
inline constexpr Block menu_single_slide{0x8009982C};
inline constexpr Block menu_joint_slide{0x8009988C};
inline constexpr Block menu_preview_change_steps{0x800998F0}; // float32[30], each for two frames, slower and slower
inline constexpr Global<uint8_t> menu_preview_may_load{0x80099968}; // every other call

// Settings and what a Pak note holds
inline constexpr Block options{0x80099970}; // the settings that a Pak note keeps; first word: s32 music volume, 0 to 9
inline constexpr Global<int32_t> option_effects_volume{0x80099974}; // 0 to 9
inline constexpr Global<int32_t> option_gearbox{0x80099978}; // automatic, manual, ask
inline constexpr Global<int32_t> option_view{0x8009997C}; // inside, inside with mirror, outside
inline constexpr Global<uint8_t> option_units{0x80099980}; // 'M' for miles, 'K' for kilometres
inline constexpr Global<uint8_t> option_resolution{0x80099981}; // 'L' for the letterboxed high resolution
inline constexpr Global<uint8_t> gamma_corrected{0x80099982}; // flag, 0 in the ROM; nothing is known to change it
inline constexpr Global<uint8_t> option_laps{0x80099983}; // 0 to 11
inline constexpr Global<uint8_t> option_computer_cars{0x80099984};
inline constexpr Global<uint8_t> option_catch_up{0x80099985};
inline constexpr Block driver_record{0x80099988};
inline constexpr Block track_record{0x800999B8};
inline constexpr Block unlocks{0x800999E4};
inline constexpr Block pak_page_lines{0x800999F4}; // char*[28]
inline constexpr Block pak_replay_name{0x80099A64}; // "worlddriver data"
inline constexpr Block pak_game_name{0x80099A74}; // Pak characters: "worlddriver save"
inline constexpr Block pak_no_extension{0x80099A84};
inline constexpr Block pak_no_name{0x80099A88}; // 13 zero bytes
inline constexpr Block pak_font_characters{0x80099AA8}; // u8[66]
inline constexpr Global<int32_t> career_series{0x80099AF0}; // 1 is GT2, otherwise GT1
inline constexpr Block lap_counts{0x80099AF4}; // s32[12]: 1 to 10, 15, 20
inline constexpr Block saved_race{0x80099B54}; // the copy that replays, ghosts and retries use
inline constexpr Block no_seconds{0x80099C00}; // s32[3], all zero
inline constexpr Block details_text_tops{0x80099C10}; // s32[20]: `text_y` for each scrolled line, 184 less 7 a line
inline constexpr Global<int32_t> high_resolution{0x80099C60}; // the picture has twice the lines

// Library data
inline constexpr Block vi_ntsc_low{0x80099C70}; // osViModeNtscLan1
inline constexpr Block vi_ntsc_high{0x80099CC0}; // osViModeNtscHaf1
inline constexpr Block vi_mpal_low{0x80099D10}; // osViModeMpalLan1
inline constexpr Block vi_mpal_high{0x80099D60}; // osViModeMpalHaf1
inline constexpr Block osPiDevMgr{0x80099DE0}; // OSDevMgr __osPiDevMgr
inline constexpr Global<int32_t> osGlobalIntMask{0x80099E20}; // __OSGlobalIntMask: the interrupts any thread may get
inline constexpr Block osRunQueue{0x80099E58}; // __osRunQueue, the threads ready to run
inline constexpr Global<int32_t> osActiveQueue{0x80099E5C}; // __osActiveQueue, every thread there is
inline constexpr Global<int32_t> osRunningThread{0x80099E60}; // __osRunningThread
inline constexpr Global<int32_t> osFaultedThread{0x80099E64}; // __osFaultedThread
inline constexpr Global<int32_t> osViCurr{0x80099EF0}; // __osViCurr
inline constexpr Block osSiAccessQueueEnabled{0x80099F00};
inline constexpr Global<int32_t> osTimerList{0x80099F10}; // __osTimerList, the ring's head
inline constexpr Block osPiAccessQueueEnabled{0x80099F20};
inline constexpr Block printf_spaces{0x80099F30}; // 32 characters
inline constexpr Block printf_zeros{0x80099F54}; // 32 characters
inline constexpr Block printf_lower_digits{0x80099FD0};
inline constexpr Block printf_upper_digits{0x80099FE4};

// Constants
inline constexpr Global<float> ground_probe_unlimited{0x8009A440}; // float32 1e8
inline constexpr Global<float> race_slow_speed{0x8009A48C};
inline constexpr Global<float> race_slow_speed_minimum{0x8009A490};
inline constexpr Block flight_fade_in_rate{0x8009A564};
inline constexpr Block flight_fade_out_rate{0x8009A568};
inline constexpr Global<float> mirror_view_rise_1{0x8009A5A8}; // 0.3
inline constexpr Global<float> mirror_view_rise_2{0x8009A5AC}; // 0.15
inline constexpr Global<float> bonnet_mirror_angle_scale{0x8009A5B0}; // 2/3
inline constexpr Global<float> view_over_left_side{0x8009A5B4}; // 1.4
inline constexpr Global<float> view_over_right_side{0x8009A5B8}; // -1.4
inline constexpr Global<float> start_view_fade_levels{0x8009A5BC}; // 767
inline constexpr Block chase_camera_key_aim{0x8009A5E4}; // float32, 0.7
inline constexpr Block chase_camera_height{0x8009A5E8}; // float32, 1.85
inline constexpr Block chase_camera_aim{0x8009A5EC}; // float32, 1.35
inline constexpr Block half_angle_to_fov_degrees{0x8009A620};
inline constexpr Global<float> camera_slow_wall_weight{0x8009A62C};
inline constexpr Global<float> camera_wall_weight_per_speed{0x8009A630};
inline constexpr Global<float> catch_up_torque{0x8009A6CC};
inline constexpr Global<float> engine_braking{0x8009A6D0};
inline constexpr Global<float> loud_scrape{0x8009A9D8};
inline constexpr Global<float> nanoseconds_per_second{0x8009AC50}; // 1e9, in a second
inline constexpr Global<float> hud_longest_time{0x8009B150}; // float32 seconds
inline constexpr Global<float> hud_most_hundredths{0x8009B154}; // shown for any longer time
inline constexpr Global<float> one_tenth{0x8009B158};
inline constexpr Global<float> one_sixth{0x8009B15C};
inline constexpr Global<float> kph_per_speed{0x8009B160}; // 3.6: from m/s
inline constexpr Global<float> metric_miles_per_speed{0x8009B164}; // 2.236936: from m/s
inline constexpr Global<float> mph_per_speed{0x8009B168}; // 2.236936: from m/s
inline constexpr Global<float> needle_sweep{0x8009B16C}; // float32 radians
inline constexpr Global<float> rpm_per_revolutions{0x8009B170}; // 30 / pi: from radians per second
inline constexpr Global<float> needle_sweep_per_rpm{0x8009B174}; // 1 / 12000
inline constexpr Global<float> needle_fall_step{0x8009B178}; // radians per sample
inline constexpr Global<float> needle_rise_step{0x8009B17C}; // radians per sample
inline constexpr Global<float> target_speed_kph{0x8009B180}; // 3.6: from m/s
inline constexpr Global<float> target_red_ratio{0x8009B184}; // 1.2
inline constexpr Global<float> target_yellow_ratio{0x8009B188}; // 1.1
inline constexpr Global<float> needle_offset{0x8009B18C}; // float32 radians
inline constexpr Global<float> car_hub_to_ground{0x8009B21C}; // 0.3 m, from the middle of the wheel hubs down to the ground, Car::height
inline constexpr Global<float> car_inner_part{0x8009B220}; // 0.7
inline constexpr Global<float> car_inner_front{0x8009B224}; // 0.33
inline constexpr Global<float> car_ride_height{0x8009C6E8};
inline constexpr Block car_setup_constants{0x8009C6EC}; // float32[]
inline constexpr Block fault_no_reason{0x8009CF7C}; // ""
inline constexpr Global<uint8_t> zlib_version{0x8009D050}; // "1.0.4"
inline constexpr Block name_entry_no_text{0x8009E17C}; // ""
inline constexpr Block menu_no_text{0x8009F03C}; // ""
inline constexpr Block car_preview_label{0x8009F91C};
inline constexpr Block settings_blank_1{0x8009FAB0};
inline constexpr Block settings_blank_2{0x8009FAB4};
inline constexpr Block settings_blank_3{0x8009FAB8};
inline constexpr Block pak_empty_text{0x800A03D0};
inline constexpr Block career_setup_no_name{0x800A0EE8};
inline constexpr Block career_state_no_name{0x800A1068};
inline constexpr Block qualifying_near_gap{0x800A12C4}; // float32[2]: 0.16, 1.07
inline constexpr Block qualifying_far_gap{0x800A12CC}; // float32[2]: 0.17, 0.48
inline constexpr Global<float> rotation_radians_per_degree{0x800A1980}; // 3.1415926 / 180
inline constexpr Block view_radians_per_degree{0x800A1990}; // float64, pi / 180
inline constexpr Block sine_constants{0x800A19A0}; // float64s of sinf, the last float32; see src/sdk_matrix.cpp
inline constexpr Block cosine_constants{0x800A19F0}; // float64s of cosf, the last float32; see src/sdk_matrix.cpp
inline constexpr Global<int32_t> quiet_nan{0x800A1AC0}; // __libm_qnan_f: 7F810000
inline constexpr Block printf_flag_bits{0x800A1ADC}; // s32[6], the last for the terminator: 0
inline constexpr Block printf_powers_of_ten{0x800A1C50}; // float64[9]: 10^1, 10^2, 10^4, ... 10^256
inline constexpr Block printf_digit_group{0x800A1CA8}; // float64: 10^8

// Threads and their stacks
inline constexpr Block boot_thread{0x800A33E0};
inline constexpr Block boot_stack{0x800A3590};
inline constexpr Block game_thread{0x800A3D90};
inline constexpr Block game_stack{0x800A3F40};
inline constexpr Block rsp_event_thread{0x800A5F40};
inline constexpr Block rsp_event_stack{0x800A60F0};
inline constexpr Block rdp_event_thread{0x800A68F0};
inline constexpr Block rdp_event_stack{0x800A6AA0};
inline constexpr Block reset_event_thread{0x800A72A0};
inline constexpr Block reset_event_stack{0x800A7450};
inline constexpr Block retrace_thread{0x800A7C50};
inline constexpr Block retrace_stack{0x800A7E00};
inline constexpr Block cartridge_thread{0x800A8600};
inline constexpr Block cartridge_stack{0x800A87B0};
inline constexpr Block cartridge_queue{0x800A8FB0};
inline constexpr Block cartridge_queue_messages{0x800A8FC8};
inline constexpr Block cartridge_reads_done{0x800A90E8}; // OSMesgQueue
inline constexpr Block cartridge_delayed_reads{0x800A9100};
inline constexpr Block cartridge_reads_done_messages{0x800AA500};
inline constexpr Block cartridge_pi_events{0x800AA580}; // OSMesgQueue
inline constexpr Block cartridge_pi_event_messages{0x800AA598};
inline constexpr Block cartridge_requests{0x800AA618}; // OSIoMesg[32]
inline constexpr Block rsp_done{0x800AA918};
inline constexpr Block sp_events{0x800AA930};
inline constexpr Block sp_event_messages{0x800AA948};
inline constexpr Block rdp_done{0x800AA988};
inline constexpr Block cartridge_file_header{0x800AA9A8};
inline constexpr Block dp_events{0x800AA9B8};
inline constexpr Block dp_event_messages{0x800AA9D0};
inline constexpr Block reset_events{0x800AAA10};
inline constexpr Block retraces{0x800AAA28}; // OSMesgQueue of one message: retraces nobody waits for are lost
inline constexpr Block vi_events{0x800AAA40};
inline constexpr Block cartridge_packed_header{0x800AAA60};
inline constexpr Block vi_event_messages{0x800AAA70};
inline constexpr Block controller_queue{0x800AAAB0}; // OSMesgQueue of the controller bus
inline constexpr Block ignored_message{0x800AAAC8}; // passed where nobody reads the message
inline constexpr Block controller_states{0x800AAAD0}; // OSContStatus[4], 4 bytes each
inline constexpr Block pads{0x800AAAE0}; // OSContPad[4]
inline constexpr Block rumble_handles{0x800AAAF8}; // OSPfs[4]
inline constexpr Block pak_handles{0x800AAC98}; // OSPfs[4]
inline constexpr Block display_descriptors{0x800AAE38};
inline constexpr Block cartridge_unpack_header{0x800AB258}; // the packed file's size, then the length of the block being read

// Drivers, smoke and scenes
inline constexpr Block driver_curve_weights{0x800AB270};
inline constexpr Block driver_plans{0x800AB2C0}; // [8]
inline constexpr Block smoke_texture{0x800AB3E0}; // 32 by 32, 4-bit intensity
inline constexpr Block smoke_mode_table{0x800AB5E0}; // u32[64] each
inline constexpr Block smoke_texture_table{0x800AB6E0}; // u32[64] each
inline constexpr Block smoke_color_table{0x800AB7E0}; // u32[64] each
inline constexpr Block smoke_color_lists{0x800AB8E0}; // [64], two commands each
inline constexpr Block unknown_ABCE0{0x800ABCE0}; // u32[41], cleared at boot; no reader known
inline constexpr Block player_cars{0x800ABE30}; // s32 per player
inline constexpr Block scenes{0x800ABE40}; // one record for each player's view and mirror
inline constexpr Block second_scene{0x800AE670};
inline constexpr Block flight_speed{0x800B0EA0}; // float32[3], per second
inline constexpr Global<int32_t> flight_script_step{0x800B0EAC}; // the camera script's current entry
inline constexpr Global<float> quarter_wave{0x800B0EB0}; // float32[257]

// Workspace of car physics
inline constexpr Block searched_lines{0x800B12C0};
inline constexpr Block searched_segments{0x800B16C0};
inline constexpr Block car_body_velocity{0x800B1AC0}; // [3], car axes
inline constexpr Block wheel_longitudinal_speed{0x800B1AD0}; // float32[4], ground speed at each contact, m/s
inline constexpr Block wheel_lateral_speed{0x800B1AE0}; // float32[4]
inline constexpr Block car_attitude{0x800B1AF0};
inline constexpr Block car_contact_outline{0x800B1B10}; // float32[9][2], closed: the first point is repeated after the last
inline constexpr Block car_contact_clipped{0x800B1B58}; // float32[9][2], closed like car_contact_outline
inline constexpr Block wall_roll_and_pitch{0x800B1BA0}; // float32 sine and cosine of each
inline constexpr Block wall_level_forward{0x800B1BB0}; // float32[3]
inline constexpr Block wall_level_left{0x800B1BC0}; // float32[3]

// Workspace of car sounds
inline constexpr Block sound_request_banks{0x800B1BD0}; // 2 banks of 32 requests, 20 bytes
inline constexpr Block sound_car_sources{0x800B20D0}; // 16 records: u32 in use, s16 sound
inline constexpr Block sound_extra_sources{0x800B2190}; // 4, of ExtraSound requests
inline constexpr Block scrape_forces{0x800B21C0}; // float32, forces already heard this frame
inline constexpr Block sound_waits{0x800B2200};
inline constexpr Block sound_voices{0x800B2280};

// Workspace of drawing
inline constexpr Block joint_stack{0x800B2440};
inline constexpr Block view_volume{0x800B2840}; // float32[4][4]s, the view volume test's matrices
inline constexpr Block scratch_matrix{0x800B2980}; // float32 matrix
inline constexpr Block car_shadow_matrix{0x800B29C0};
inline constexpr Block view_projection_matrix{0x800B2A40}; // float32[4][4], for row vectors
inline constexpr Block projection_matrix{0x800B2A80};
inline constexpr Block view_matrix{0x800B2AC0};
inline constexpr Block car_body_matrix{0x800B2B00};
inline constexpr Block rsp_signals{0x800B2B40}; // OSMesgQueue of 512
inline constexpr Block rsp_signal_messages{0x800B2B58};
inline constexpr Block graphics_tasks{0x800B37B0};
inline constexpr Block packet_arenas{0x800B3830}; // u32[]: the frame being drawn uses `draw_buffer`
inline constexpr Block rdp_output{0x800B3838}; // u32 start, end
inline constexpr Block sun_position{0x800B3840}; // float32[3], from the viewer
inline constexpr Block clipped_triangles{0x800B3850};
inline constexpr Block clipped_vertices{0x800B3B50};
inline constexpr Block car_face_job{0x800B49D0};
inline constexpr Block inverse_viewport{0x800B49FC}; // s32[4]: -centre x, y, then 16.16 1 / scale x, y
inline constexpr Block cars_aside{0x800B4A10}; // u32[8]
inline constexpr Block cars_behind{0x800B4A30}; // u32[8]: bits of the cars behind each, by place in `aside`
inline constexpr Block car_group_members{0x800B4A50}; // u32[8][8]
inline constexpr Block car_group_sizes{0x800B4B50}; // s32[8]
inline constexpr Block car_group_buckets{0x800B4B70}; // s32[8]
inline constexpr Global<float> glow_screen_scale{0x800B4B90}; // float32[2]: quarter pixels for size 1, across and down
inline constexpr Block glow_textures{0x800B4B98}; // u32[6]
inline constexpr Block command_statistics{0x800B4BB0}; // u32[2], packet commands used from the start of the arena, by bank
inline constexpr Block scene_command_statistics{0x800B4BB8}; // s32[2]
inline constexpr Block packet_statistics{0x800B4BC0}; // u32[2], packet data used from the end of the arena, by bank
inline constexpr Block scene_data_statistics{0x800B4BC8}; // s32[2]
inline constexpr Block profiler_spans{0x800B4BD0}; // [2][tracks][spans]
inline constexpr Block profiler_open_spans{0x800B73D0}; // s32[2][tracks]
inline constexpr Global<int32_t> profiler_longest_shown{0x800B73F8}; // u32 ticks: what the full height stands for

// Input samples in memory
inline constexpr Block current_snapshot{0x800B7400}; // the sample the game thread took last
inline constexpr Block sample_worker_wakes{0x800B7600}; // OSMesgQueue; a wake below
inline constexpr Block sample_worker_thread{0x800B7620}; // OSThread
inline constexpr Block sample_snapshots{0x800B97E8}; // the ring; its start is also the worker's stack top

// Cars in memory
inline constexpr Block cars{0x800BA7F0};
inline constexpr Block first_car_body{0x800BA804};
inline constexpr Block car_texture_coordinate{0x800C6CF0};
inline constexpr Global<int32_t> car_load_stage{0x800C6CF4};
inline constexpr Block car_load_stream{0x800C6CF8};
inline constexpr Block car_load_color{0x800C6D18};

// Controller Pak pages in memory
inline constexpr Block pak_listed_state{0x800C6D20};
inline constexpr Block pak_texts{0x800C6D40}; // text objects of 0x38 bytes
inline constexpr Block frame_image{0x800C7600};
inline constexpr Block line_image{0x800C7620}; // 220 by 1, I4, all white
inline constexpr Block backdrop_image{0x800C7640};
inline constexpr Block boot_logo{0x800C7660};
inline constexpr Block pak_image{0x800C7680};
inline constexpr Block controller_image{0x800C76A0};
inline constexpr Block rumble_image{0x800C76C0};
inline constexpr Block arrow_image{0x800C76E0};
inline constexpr Block boot_button_palette{0x800C7700};
inline constexpr Block boot_warning_palette{0x800C7704};
inline constexpr Block boot_logo_palette{0x800C7708}; // image pointers
inline constexpr Block pak_note_absent{0x800C7710}; // u8[16], free or unreadable; only for notes seen in the list
inline constexpr Block pak_ids{0x800C7720}; // u8[4][32], copied from the good Paks; only written
inline constexpr Block pak_good{0x800C77A0}; // u8[4]; only written
inline constexpr Block pak_accessories{0x800C77A8}; // s32[4], Accessory
inline constexpr Block pak_named_state{0x800C77D8};
inline constexpr Block pak_deleted_state{0x800C77F8};

// Faults, loading and zlib in memory
inline constexpr Block fault_thread{0x800C7820};
inline constexpr Block fault_stack{0x800C79D0};
inline constexpr Block unpack_memory{0x800C81D0}; // {start, end}; start 0 when nobody offers any
inline constexpr Global<int32_t> unpack_memory_end{0x800C81D4}; // end of unpack_memory
inline constexpr Block unpack_pool{0x800C81D8}; // {next free byte, end}, handed to zcalloc as `opaque`
inline constexpr Block zlib_fixed_mem{0x800C81E0}; // inflate_huft[530], handed out from its end
inline constexpr Global<int32_t> zlib_fixed_bl{0x800C9270};
inline constexpr Global<int32_t> zlib_fixed_bd{0x800C9274};
inline constexpr Global<int32_t> zlib_fixed_tl{0x800C9278};
inline constexpr Global<int32_t> zlib_fixed_td{0x800C927C};

// Music in memory
inline constexpr Block music_song{0x800C9280};
inline constexpr Block music_row_cells{0x800C9390}; // the current row, unpacked: 5 bytes per channel
inline constexpr Global<uint8_t> music_speed{0x800C93AE}; // ticks per row
inline constexpr Global<uint8_t> music_pattern_delay{0x800C93AF}; // rows to wait before the next one
inline constexpr Global<uint16_t> music_current_row{0x800C93B0};
inline constexpr Global<int32_t> music_next_row{0x800C93B4}; // packed data of the row to play
inline constexpr Block unknown_C93B8{0x800C93B8};
inline constexpr Block music_channel_volume{0x800C93C0}; // s8, 0 to 64
inline constexpr Block music_channel_period{0x800C93C8}; // s16, 0 before the first note
inline constexpr Block music_channel_panning{0x800C93D8}; // u16, 0 left to 255 right
inline constexpr Block music_channel_instrument{0x800C93E4}; // s8
inline constexpr Block music_channel_note{0x800C93EC}; // u8, from 1, as the pattern has it
inline constexpr Block music_channel_real_note{0x800C93F4}; // u8, with the sample's relative note; only written
inline constexpr Block music_channel_note_period{0x800C9400}; // s16, the last note's own period
inline constexpr Block music_channel_triggered{0x800C940C}; // u8, this row starts a sample
inline constexpr Block music_channel_note_sample{0x800C9418}; // s32; only written
inline constexpr Block music_channel_sample_offset{0x800C9430}; // u16, samples: the last offset effect
inline constexpr Block music_channel_offset_given{0x800C943C}; // u8, this note has an offset effect
inline constexpr Block unknown_C9444{0x800C9444};
inline constexpr Block unknown_C944C{0x800C944C};
inline constexpr Block unknown_C9454{0x800C9454};
inline constexpr Block unknown_C945C{0x800C945C};
inline constexpr Block music_channel_slide_target{0x800C9468}; // s16, a period
inline constexpr Block music_channel_slide_speed{0x800C9474}; // u8
inline constexpr Block music_channel_vibrato_position{0x800C947C}; // s8, -32 to 31
inline constexpr Block music_channel_vibrato_speed{0x800C9484}; // u8
inline constexpr Block music_channel_vibrato_depth{0x800C948C}; // u8
inline constexpr Block music_channel_tremolo_position{0x800C9494}; // s8
inline constexpr Block music_channel_tremolo_speed{0x800C949C}; // u8, not used further
inline constexpr Block music_channel_tremolo_depth{0x800C94A4}; // u8, not used further
inline constexpr Block unknown_C94AC{0x800C94AC};
inline constexpr Block unknown_C94B4{0x800C94B4};
inline constexpr Block unknown_C94BC{0x800C94BC}; // purpose unknown, nothing reads it
inline constexpr Block music_channel_waveforms{0x800C94CC}; // u8, vibrato's in the low half, tremolo's in the high
inline constexpr Block unknown_C94D4{0x800C94D4};
inline constexpr Block music_file_header{0x800C94E8};
inline constexpr Block music_instruments{0x800C9980}; // sample number for each of 96 notes
inline constexpr Global<uint16_t> music_tick{0x800CA580}; // within the row
inline constexpr Block music_dma_done{0x800CA588};
inline constexpr Block music_dma_done_message{0x800CA5A0};
inline constexpr Block music_requests{0x800CA5A8};
inline constexpr Block music_request_slot{0x800CA5C0};
inline constexpr Block music_finished{0x800CA5C8};
inline constexpr Block music_finished_slot{0x800CA5E0};
inline constexpr Block music_dma_request{0x800CA5E8};
inline constexpr Block music_thread{0x800CA600};
inline constexpr Block music_samples{0x800CAFB0};

// Sound voices and the mixer
inline constexpr Block voice_halves{0x800D47B0}; // live and pending halves of 10 voices
inline constexpr Block voice_read_requests{0x800D4B78}; // OSIoMesg[32]
inline constexpr Global<int32_t> uncached_output_ring{0x800D4E78}; // uncached address of output_ring; only written
inline constexpr Block voice_reads_done{0x800D4EA0};
inline constexpr Block voice_reads_done_messages{0x800D4EB8};
inline constexpr Global<int32_t> sample_buffers{0x800D5888}; // address of sample_data
inline constexpr Global<int32_t> sample_buffer_free_cursor{0x800D588C};
inline constexpr Block sample_buffers_free{0x800D5890}; // s32[32], a queue; -1 past the end
inline constexpr Block sample_buffer_used{0x800D5910}; // u8[32]: set by the mixer, cleared every frame by src/game_audio_retire.cpp
inline constexpr Block sample_buffer_idle_frames{0x800D5930}; // u32[32], consecutive
inline constexpr Block voice_buffers{0x800D59B0}; // s32[10], buffer indices in use
inline constexpr Block sample_buffer_start{0x800D59D8}; // u32[32], cartridge address of the data in it
inline constexpr Block unknown_D5A58{0x800D5A58}; // u32[32], cleared when a sample buffer is taken; no reader known
inline constexpr Block sample_buffer_filled{0x800D5AD8}; // u32[32], how many bytes have been read
inline constexpr Block mix_plans{0x800D5B58};
inline constexpr Global<int32_t> mix_reads_started{0x800DE618};
inline constexpr Block music_load_request{0x800DE620};

// Pause menu, race texts and results in memory
inline constexpr Block pause_texts{0x800DE630};
inline constexpr Global<int32_t> pause_selected{0x800DE940}; // a line, or 0 "no" and 1 "yes"
inline constexpr Block pause_edge_image{0x800DE948}; // I4 images
inline constexpr Block pause_panel_image{0x800DE968}; // I4 images
inline constexpr Global<int32_t> pause_panel_top{0x800DE988}; // pixels
inline constexpr Global<int32_t> pause_panel_left{0x800DE98C}; // pixels
inline constexpr Global<int32_t> unknown_DE990{0x800DE990}; // cleared and never read
inline constexpr Global<uint8_t> pause_confirming{0x800DE994};
inline constexpr Global<uint8_t> pause_z_pressed{0x800DE995}; // set by pause_menu_handle_input
inline constexpr Global<int32_t> pause_line_count{0x800DE998};
inline constexpr Block race_line_styles{0x800DE9A0}; // u8[10], a Style
inline constexpr Block race_lines{0x800DE9C0}; // char[10][40]
inline constexpr Block race_line_offsets{0x800DEB50}; // u32[10]
inline constexpr Block results_times{0x800DEB88};
inline constexpr Block results_texts{0x800DED48};
inline constexpr Global<int32_t> results_texts_used{0x800DF3D8}; // for the colours
inline constexpr Global<int32_t> results_times_used{0x800DF3DC}; // for the colours
inline constexpr Global<int32_t> results_scroll{0x800DF3E0}; // s32 lines of the picture, for the lists
inline constexpr Global<int32_t> results_wanted_scroll{0x800DF3E4}; // s32 lines of the picture, for the lists
inline constexpr Global<int32_t> results_answer{0x800DF3E8}; // answer 0 or 1 of the question page
inline constexpr Global<int32_t> results_best_lap_row{0x800DF3EC}; // on the times page, -1 for none
inline constexpr Global<int32_t> results_page_updates{0x800DF3F0}; // since the page's texts were set; also the credits'
inline constexpr Global<uint8_t> results_counting{0x800DF3F4};
inline constexpr Block results_points_left{0x800DF3F8}; // s32[3]: for the place, the pole and the cup
inline constexpr Global<int32_t> results_part_counted{0x800DF404};
inline constexpr Global<int32_t> results_rank_before{0x800DF408};
inline constexpr Block record_flags{0x800DF40C}; // u8 total time, best lap, top speed
inline constexpr Global<uint8_t> record_name_wanted{0x800DF40F}; // the player has to enter a name
inline constexpr Global<int32_t> information_page{0x800DF410};
inline constexpr Global<int32_t> last_information_page{0x800DF414};

// The start's words
inline constexpr Block countdown_first_distance{0x800DF420};
inline constexpr Block countdown_first_height{0x800DF428};
inline constexpr Block countdown_first_turn{0x800DF430};
inline constexpr Block countdown_race_distance{0x800DF438};
inline constexpr Block countdown_race_height{0x800DF440};
inline constexpr Block countdown_race_turn{0x800DF448};
inline constexpr Block countdown_gearbox_choices{0x800DF450};

// Rumble in memory
inline constexpr Block rumble_pak_present{0x800DF460}; // u8[2]: a Rumble Pak
inline constexpr Block rumble_pending{0x800DF464}; // s16[2]
inline constexpr Block rumble_motor_on{0x800DF468}; // s16[2]
inline constexpr Block rumble_on_time{0x800DF46C}; // s16[2]
inline constexpr Block rumble_off_time{0x800DF470}; // s16[2]
inline constexpr Block rumble_pulse_left{0x800DF474}; // s16[2]
inline constexpr Block rumble_effect_left{0x800DF478}; // s16[2]
inline constexpr Block rumble_had_pak{0x800DF480}; // s32[2]: any Pak at the query before this one

// Menu art and fonts in memory
inline constexpr Block menu_start_place{0x800DF490}; // nothing reads it
inline constexpr Global<int32_t> ticker_stripe_texels{0x800DF580}; // shared by all tickers
inline constexpr Block ticker_backing{0x800DF588}; // image, a strip of one row
inline constexpr Global<int32_t> band_blue_palette{0x800DF5B0};
inline constexpr Global<int32_t> band_red_palette{0x800DF5B4};
inline constexpr Block band_texels{0x800DF5B8};
inline constexpr Block arrow_sprite{0x800DF5C0}; // image
inline constexpr Global<int32_t> menu_bar_image{0x800DF5E4};
inline constexpr Global<int32_t> menu_gt2_palette{0x800DF5E8};
inline constexpr Global<int32_t> menu_gt1_palette{0x800DF5EC};
inline constexpr Global<int32_t> baby_glyph_sheet{0x800DF5F0}; // address of a 4-bit glyph sheet
inline constexpr Block baby_glyph_images{0x800DF5F8};
inline constexpr Block small_glyph_sheet{0x800DF670}; // sprite: the Small font's sheet
inline constexpr Block small_glyph_images{0x800DF690};
inline constexpr Global<int32_t> ticker_glyph_sheet{0x800DF6E0}; // address of a 4-bit glyph sheet
inline constexpr Global<int32_t> ticker_glyph_image{0x800DF6E4}; // the only slot
inline constexpr Global<int32_t> number_glyph_sheet{0x800DF6E8}; // address of a 4-bit glyph sheet
inline constexpr Block big_number_glyph_images{0x800DF6F0};
inline constexpr Block small_number_glyph_images{0x800DF710};
inline constexpr Global<int32_t> game_glyph_sheet{0x800DF730}; // address of a 4-bit glyph sheet
inline constexpr Block game_glyph_images{0x800DF738};
inline constexpr Global<int32_t> small_game_glyph_sheet{0x800DF7D8}; // address of a 4-bit glyph sheet
inline constexpr Block small_game_glyph_images{0x800DF7E0};
inline constexpr Global<int32_t> small_glyph_image_count{0x800DF808}; // slots allocated for this screen
inline constexpr Global<int32_t> baby_glyph_image_count{0x800DF80C}; // slots allocated for this screen
inline constexpr Global<int32_t> small_number_glyph_image_count{0x800DF810}; // slots allocated for this screen
inline constexpr Global<int32_t> big_number_glyph_image_count{0x800DF814}; // slots allocated for this screen
inline constexpr Global<int32_t> game_glyph_image_count{0x800DF818}; // slots allocated for this screen
inline constexpr Global<int32_t> small_game_glyph_image_count{0x800DF81C}; // slots allocated for this screen
inline constexpr Block message_lines{0x800DF830}; // char[5][40]
inline constexpr Block message_line_offsets{0x800DF8F8}; // u32[5]
inline constexpr Global<int32_t> menu_label_palette{0x800DF920}; // address of a palette
inline constexpr Block menu_selected_palette{0x800DF924}; // address of a palette
inline constexpr Global<int32_t> menu_disabled_palette{0x800DF928}; // address of a palette
inline constexpr Global<int32_t> menu_selected_team{0x800DF92C}; // the team's record
inline constexpr Global<int32_t> menu_selected_car{0x800DF930}; // the car's record

// Controller Pak requests
inline constexpr Block pak_requests{0x800DF940}; // OSMesgQueue of one message
inline constexpr Block pak_answers{0x800DF958}; // OSMesgQueue of one message
inline constexpr Block pak_request_message{0x800DF970}; // memory of pak_requests
inline constexpr Block pak_first_answer{0x800DF974}; // the message of the first answer
inline constexpr Block pak_answer_message{0x800DF978}; // memory of pak_answers
inline constexpr Block pak_request{0x800DF980};
inline constexpr Global<int32_t> pak_request_buffer{0x800DF9B4}; // the request's own buffer field: 0x7000 bytes
inline constexpr Block pak_note_state{0x800DF9C0}; // OSPfsState
inline constexpr Block pak_stored_race{0x800DF9E0}; // a replay note's race configuration
inline constexpr Global<int32_t> pak_stored_race_kind{0x800DFA64}; // in the setup of the race the note holds
inline constexpr Block story_lines{0x800DFA90}; // char[15][40]
inline constexpr Block story_line_offsets{0x800DFCE8}; // u32[15]

// Library state
inline constexpr Block osEventStateTab{0x800DFD40};
inline constexpr Block osContPifRam{0x800DFDC0}; // __osContPifRam
inline constexpr Global<uint8_t> osContLastCmd{0x800DFE00}; // __osContLastCmd
inline constexpr Global<uint8_t> osMaxControllers{0x800DFE01}; // __osMaxControllers
inline constexpr Global<float> guRotateF_radians_per_degree{0x800E2250}; // guRotateF's own
inline constexpr Block osSpTask_copy{0x800E2260}; // tmp_task in sptask.c
inline constexpr Block osPfsPifRam{0x800E24E0}; // __osPfsPifRam
inline constexpr Block osSiAccessMessage{0x800E2520};
inline constexpr Block osSiAccessQueue{0x800E2528};
inline constexpr Block osCurrentTime{0x800E2560}; // u64, __osCurrentTime
inline constexpr Block osBaseCounter{0x800E2568}; // __osBaseCounter
inline constexpr Block osViIntrCount{0x800E256C}; // __osViIntrCount
inline constexpr Global<int32_t> osTimerCounter{0x800E2570}; // __osTimerCounter: the count when the first value was right
inline constexpr Block osPiAccessMessage{0x800E2680};
inline constexpr Block osPiAccessQueue{0x800E2688};

// Fixed places outside the program
inline constexpr Block variables_end{0x800E3880};
inline constexpr Block heap_usable_end{0x803DFFC0};
inline constexpr Block sample_data{0x803E0000};
inline constexpr Block output_ring{0x803F0400};
inline constexpr Block mixer_voice_states{0x803F4400};
inline constexpr Block music_pattern_rows{0x803F4470}; // u32[256], address of each pattern's packed rows
inline constexpr Block music_pattern_lengths{0x803F4870}; // u16[256], rows of each pattern
inline constexpr Block music_loaded_states{0x803F4A70}; // room for ten, up to the patterns
inline constexpr Block music_patterns{0x803F7270}; // the packed rows, 30000 bytes read
inline constexpr Block track_section_list{0x807F2880}; // up to 807F3880
inline constexpr Global<int32_t> osTvType{0x80000300}; // osTvType: 0 PAL, 1 NTSC, 2 MPAL

// Added by the port, above the retail machine's memory
inline constexpr Block long_visibility_lists{0x80600000};
inline constexpr Block large_command_arena{0x80700000};
inline constexpr Block depth_sort_tails{0x807C0000};
inline constexpr Block native_save_buffer{0x807C4000}; // up to 807C4B00: the saved game as src/game_native_saves.cpp packs it
inline constexpr Block native_save_page{0x807C5000};   // up to 807C6000: the state of a Controller Pak page for it

}
