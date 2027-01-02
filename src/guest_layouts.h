#pragma once

// The fields of the structures that many systems share, as byte offsets for
// MEM_W, load_float and ADD32. A structure that one system owns has its fields
// in that system's sources instead: Object, RaceSetup and Result in
// src/game_career_object.h, records of the career in src/game_career_records.h,
// a car's physics in src/car_dynamics.h, the track in src/game_track.h.
//
// Fields are s32 unless a comment says otherwise. float32 values are in metres,
// seconds and radians. [n] is an array. docs/reference/unknowns.md lists the
// fields whose names start with `unknown_`.
namespace layout {

// A u64 as its two u32 words, for code that reads them separately.
struct U64 {
    static constexpr int high = 0x0, low = 0x4;
    static constexpr int bytes = 8;
};

// Three float32s: a point or a direction.
struct Vec3 {
    static constexpr int x = 0x0, y = 0x4, z = 0x8;
    static constexpr int bytes = 0xC;
};

// Four rows of float32[4]: the axes of the thing and its position.
struct Matrix {
    static constexpr int forward = 0x00, left = 0x10, up = 0x20, position = 0x30;
    static constexpr int w = 0xC;                           // in each row, behind Vec3::z: 0, and 1 in the last row
    static constexpr int row_bytes = 0x10, bytes = 0x40;
};

// The room of a buffer for a recording of the pads. A long recording takes two.
inline constexpr int recording_bytes = 0x37B0;

// The settings that a Pak note keeps, globals::options.
struct Options {
    static constexpr int music_volume = 0x0, effects_volume = 0x4; // 0 to 9
    static constexpr int transmission = 0x8;                // automatic, manual, ask
    static constexpr int view = 0xC;                        // inside, inside with mirror, outside
    static constexpr int units = 0x10, screen = 0x11;       // u8: 'M' MPH or 'K' KPH; 'N' normal or 'L' letterbox
    static constexpr int gamma = 0x12;                      // u8
    static constexpr int laps = 0x13, rivals = 0x14, catch_up = 0x15; // u8, for versus races
    static constexpr int bytes = 0x18;
};

// A color's bytes, RGBA or without the alpha.
struct Color {
    static constexpr int red = 0x0, green = 0x1, blue = 0x2, alpha = 0x3; // u8
};

// A display mode, src/game_display_modes.cpp.
struct Display {
    static constexpr int width = 0x00, height = 0x04;           // the picture in pixels
    static constexpr int full_width = 0x08, full_height = 0x0C; // the screen in such pixels; a letterboxed picture is lower
    static constexpr int line_pixels = 0x10;                    // from one line to the next in RAM
    static constexpr int pixel_aspect = 0x14, picture_aspect = 0x18; // float32, width / height
    static constexpr int shape = 0x1C;                          // bits, see src/game_display_modes.cpp
    static constexpr int doubled_axes = 0x20;                   // of the full screen past 320x240; no reader known
    static constexpr int vi_mode = 0x24;                        // OSViMode
    static constexpr int bytes = 0x74;
};

// One command of a display list, for the RDP or the BOSS microcode.
struct Command {
    static constexpr int first = 0x0, second = 0x4; // u32
    static constexpr int bytes = 8;
};

// The RSP's viewport, libultra's Vp: s16[4] each. x and y are quarter pixels.
struct Viewport {
    static constexpr int scale_x = 0x0, scale_y = 0x2, scale_z = 0x4;
    static constexpr int fog_scale = 0x6;                   // with fog_offset: from a depth to an entry of the fog table
    static constexpr int center_x = 0x8, center_y = 0xA, center_z = 0xC;
    static constexpr int fog_offset = 0xE;
    static constexpr int bytes = 0x10;
};

// One of `weathers`, from "Day" to "Morning Fog".
struct Weather {
    static constexpr int name = 0x00;                       // u32
    static constexpr int flags = 0x14;                      // WeatherFlag
    static constexpr int bytes = 0x18;
};
enum WeatherFlag { has_fog = 1, has_sun = 2, has_lamps = 4 };

// A model: u32 addresses of its arrays, each followed by its s32 count.
struct Model {
    static constexpr int points = 0x00, point_count = 0x04; // s16[3] each
    static constexpr int polygons = 0x08;                   // src/game_polygons.h
    static constexpr int texture_places = 0x10;             // s16 s, t
    static constexpr int colors = 0x18;                     // RGBA
    static constexpr int normals = 0x20, normal_count = 0x24; // s8[3] each
    static constexpr int bytes = 0x28;                     // each array: its address, then its length
};
// A model of a set, such as a car's part.
struct PlacedModel {
    static constexpr int model = 0x0;                       // u32
    static constexpr int bytes = 0x10;
};
// What draws a model in one scene of one frame.
struct ModelDraw {
    static constexpr int model = 0x0;                       // u32, the address of a field that holds the model's
    static constexpr int points = 0x4, reflections = 0x8;   // u32, what the RSP made of its points and normals
};
// An entry in the list of what a scene draws. The rest depends on its type.
struct Node {
    static constexpr int next = 0x0, type = 0x4;            // u32 or 0; see src/game_scene_draw.cpp
    static constexpr int content = 0x8;                     // the function that draws it gets the address of this
};
// The content of a node by its type; `drawn_detail` is the bit of hidden_faces
// for its detail level. A car's is in src/game_car_parts.h.
struct MeshContent { // the sky and tire marks
    static constexpr int draw = 0x0, materials = 0x4;       // u32, ModelDraw
    static constexpr int fogged = 0xC, shade = 0x10;
};
struct ObjectContent {
    static constexpr int object = 0x0, draw = 0x4;          // u32, track::CourseObject and ModelDraw
    static constexpr int drawn_detail = 0x8;
};
struct SectionContent {
    static constexpr int section = 0x0, draw = 0x4;         // u32, track::Section and ModelDraw
    static constexpr int prop_draws = 0x8, materials = 0xC; // u32, a ModelDraw for each prop
    static constexpr int drawn_detail = 0x10;
};

// A camera: where it is and its lens, src/game_camera_aim.cpp.
struct Camera {
    static constexpr int forward = 0x00, left = 0x10, up = 0x20, position = 0x30; // float32[4] rows
    static constexpr int old_position = 0x40;               // float32[3]
    static constexpr int cut = 0x4C;                        // 1 when it jumped, so nothing moved smoothly
    static constexpr int travelled = 0x50;                  // sideways, 1/64 units
    static constexpr int lens = 0x60;                       // float32, the view layout's factor on the angle, at first 1
    static constexpr int set_angle = 0x64, half_angle = 0x68; // float32, half the angle of view up and down, before and after it
    static constexpr int sine = 0x6C, cosine = 0x70, tangent = 0x74, cotangent = 0x78; // float32, of half_angle
    static constexpr int horizontal_extent = 0x7C;          // float32, half the picture's width at depth 1
    static constexpr int bytes = 0x80;
};
// One that looks at something.
struct AimedCamera : Camera {
    static constexpr int target = 0x80;                     // u32, the matrix of what it looks at
    static constexpr int target_distance = 0x84, look_height = 0x88; // float32
    static constexpr int bytes = 0x8C;
};
// One that follows it. Scaled fields are a set value times the view layout's scale.
struct ChaseCamera : AimedCamera {
    static constexpr int distance_scale = 0x8C, set_distance = 0x90, distance = 0x94, set_height = 0x98, height = 0x9C; // float32
    static constexpr int offset = 0xA0, layout_offset = 0xAC; // float32[3]
    static constexpr int direction = 0xB8, direction_left = 0xC8, direction_up = 0xD8, eye = 0xE8; // float32[4] rows
    static constexpr int align_once = 0xF8;
    static constexpr int own_turn = 0xFC, look_back_turn = 0x100, turn = 0x104; // float32
    static constexpr int bytes = 0x108;
};

// A scene: a part of the picture, what it shows and the cameras it looks
// through. Each player has two, the view ahead and its mirror.
struct Scene {
    static constexpr int left = 0x0, top = 0x4, width = 0x8, height = 0xC, right = 0x10, bottom = 0x14; // pixels
    static constexpr int saved_viewport = 0x18;             // u32
    static constexpr int saved_matrix = 0x1C;               // the RSP's form
    static constexpr int saved_perspective = 0x5C;
    static constexpr int draw_range = 0x60;                 // float32
    static constexpr int shown = 0x64;
    static constexpr int first_node = 0x68, last_link = 0x6C; // u32, what it draws, src/game_scene_state.cpp
    static constexpr int car_draw_flags = 0x70;             // added to those of a car's detail level
    static constexpr uint32_t plain_shadows = 0x100;        // of car_draw_flags
    static constexpr int view_kind = 0x74, look_back = 0x78;
    static constexpr int secondary = 0x7C;                  // it is a mirror
    static constexpr int flipped = 0x80, mirrored = 0x84;
    static constexpr int mirror = 0x88;                     // u32, the scene of its mirror
    static constexpr int plain = 0x8C, background = 0x90;   // s32, u8[3]
    static constexpr int pixels_per_unit = 0x98;            // float32, at depth 1
    static constexpr int car_camera = 0x9C, chase_camera = 0x11C, key_camera = 0x224; // Camera, ChaseCamera, AimedCamera
    static constexpr int attract_left = 0x2B0;              // pictures until the next view of those that take turns
    static constexpr int attract_view = 0x2B4, hold = 0x2B8;
    static constexpr int key = 0x2C0;                       // u32, the camera key it follows
    static constexpr int hud = 0x2C4;                       // 0x18 bytes, src/game_scene_layout.cpp
    static constexpr int active_camera = 0x2DC;             // u32
    static constexpr int car = 0x2E0;                       // u32
    static constexpr int unknown_2E4 = 0x2E4;               // cleared by scene_reset; no reader known
    static constexpr int hud_level = 0x2E8;                 // how much of the race panel the player wants
    static constexpr int hud_overridden = 0x2EC, override_level = 0x2F0; // a replay or the results take over with their own
    static constexpr int sun_glow = 0x2F4, car_glows = 0x370; // src/game_glow.cpp
    static constexpr int fog_table = 0x12F8, fog_table_length = 0x13F8; // u8[256], 0 clear to 255 all fog; s32
    static constexpr int fog_color = 0x13FC, fog_amount = 0x13FF; // u8[3], u8
    static constexpr int camera_mode = 0x1400;
    static constexpr int key_point = 0x1404, key_time = 0x1408;
    static constexpr int cut_frames = 0x140C;               // 2 in the frame of a cut
    static constexpr int restart = 0x1410;                  // the next camera move ends the cut
    static constexpr int sign_since = 0x1414;               // race_steps when the wrong way sign appeared
    static constexpr int bytes = 0x1418;
};
enum CameraMode { follows_car, flies, trackside, scripted };

// A car's unpacked model file.
struct CarFile {
    static constexpr int eye_forward = 0x4, eye_up = 0xC;   // float32, the driver's eye along the car's axes
    static constexpr int wheel_hubs = 0x14;                 // float32[4][3], metres along the car's axes, in the order of the wheels
    static constexpr int palettes = 0x7C, palette_count = 8, palette_bytes = 0x20; // u32[8]: 16 colors RGBA 5551 each
    static constexpr int materials = 0x9C, blurred_rims = 0xC4; // material sets, src/game_relocation.cpp
    static constexpr int parts = 0xF4, part_count = 41;     // PlacedModel[41], the body first
    static constexpr int first_wheel = 29;                  // of the parts: four rims, then four tires
};
// The kind of track a car is on, which its body reflects.
struct Surroundings {
    static constexpr int picture = 0x0, palette = 0x4;      // u32, texels and colors
};
// A car's smoke: a ring of puffs around an origin that moves with the car.
struct Smoke {
    static constexpr int puffs = 0x00;                      // u32, Puffs
    static constexpr int origin = 0x04;                     // s32[3], 16.16 metres
    static constexpr int velocities = 0x10;                 // u32: s16[3] each, 1/4 position units per sample
    static constexpr int next_puff = 0x14, puff_count = 0x18;
    static constexpr int bytes = 0x1C;
};
struct Puffs {
    static constexpr int points = 0x00, capacity = 0x04;    // u32: s16[3] each, 1/128 metre from the origin; s32
    static constexpr int looks = 0x10;                      // u32, PuffLook each
    static constexpr int bytes = 0x14;
};
struct PuffLook {
    static constexpr int size = 0x0;                        // s16, 0 no puff
    static constexpr int unknown_2 = 0x2;                   // u8, cleared for a new puff; no reader known
    static constexpr int age = 0x3;                         // u8, samples, plus 32 for dirt
    static constexpr int red = 0x4, green = 0x5, blue = 0x6; // u8, then room for the alpha
    static constexpr int bytes = 8;
};

// What the game makes of one controller, src/game_pads.cpp. Four of them are at
// the start of a snapshot, whose other fields are in src/race_timebase.h.
struct PadRecord {
    static constexpr int actions = 0x00;                    // u32 bits, held and not hidden
    static constexpr int hidden = 0x04;                     // u32 bits, hidden until they are released
    static constexpr int up_timer = 0x08, down_timer = 0x0C, left_timer = 0x10, right_timer = 0x14; // float32, the stick as a D-Pad
    static constexpr int stick_x = 0x18, stick_y = 0x1C, steering = 0x20; // float32, -1 to 1
    static constexpr int raw_x = 0x24, raw_y = 0x25, raw_steering = 0x26; // s8, the pad's units
    static constexpr int menu_only = 0x27;                  // u8, not 0: no driving actions
    static constexpr int no_controller = 0x28;
    static constexpr int history = 0x2C, history_length = 32; // u16[32], a ring of the low half of the actions after each change
    static constexpr int newest = 0x6C;                     // index in the history
    static constexpr int pad = 0x74;                        // u32, the ContPad it is filled from
    static constexpr int snapshot = 0x78;                   // u32, the one it is part of
    static constexpr int bytes = 0x7C;
};
// libultra's OSContPad.
struct ContPad {
    static constexpr int buttons = 0x0;                     // u16
    static constexpr int stick_x = 0x2, stick_y = 0x3;      // s8
    static constexpr int error = 0x4;                       // u8
    static constexpr int bytes = 6;
};

// libultra's OSContStatus.
struct ContStatus {
    static constexpr int type = 0x0;                        // u16
    static constexpr int status = 0x2, error = 0x3;         // u8; `errno`, a macro in C
    static constexpr int bytes = 4;
};

// What records or plays back the players' controls, src/game_input_recording.cpp.
struct Recorder {
    static constexpr int players = 0x00;                    // two, 0x30 bytes each
    static constexpr int stream = 0x60;                     // 0x10 bytes
    static constexpr int samples = 0x70;                    // taken or played
    static constexpr int recorded = 0x74, active = 0x78;    // a bit for each player: in the recording; still driving
    static constexpr int unknown_7C = 0x7C;                 // always 0, no reader known
    static constexpr int bytes = 0x80;
};
// A recorded race: what race_recording and ghost_recording point at, then the stream itself.
struct Recording {
    static constexpr int bytes_used = 0x0;                  // the whole recording's size
};

// A car's wheel as it is drawn, four in each car.
struct Wheel {
    static constexpr int forward = 0x00, left = 0x10, up = 0x20, position = 0x30; // float32[4] rows
    static constexpr int old_edges = 0x40;                  // float32[2][3]
    static constexpr int right_edge = 0x58, left_edge = 0x64; // float32[3], of its tire mark
    static constexpr int slide_strength = 0x70, mark_strength = 0x74; // 0 none
    static constexpr int lengthen_left = 0x78;              // samples until the mark needs a new piece
    static constexpr int car = 0x7C, mark_strip = 0x80;     // u32
    static constexpr int bytes = 0x84;
};

// A triangle of the ground's mesh, whose fields are in src/game_track.h. What lies
// across an edge is so many triangles further in the mesh, or for the border of a
// section, in a GroundLink.
struct GroundTriangle {
    static constexpr int vertices = 0x0;                    // u16[3], counterclockwise from above
    static constexpr int neighbours = 0x6;                  // s8[3], for the edge from each vertex, 0 for none
    static constexpr int link_number = 0x6, link_mark = 0x8; // s16; s8, -0x80 where that takes the place of the neighbours
    static constexpr int surface = 0x9;                     // u8, 0 grass
    static constexpr int bytes = 10;
};
// s16[2] for each edge, -1 for none.
struct GroundLink {
    static constexpr int section = 0x0, triangle = 0x2, edge_bytes = 4;
    static constexpr int bytes = 12;
};

// The ground under a moving point, src/game_ground_probe.cpp.
struct GroundProbe {
    static constexpr int triangle = 0x00, section = 0x04;   // u32, both 0 without ground
    static constexpr int next_triangle = 0x08, next_section = 0x0C; // where a search in parts goes on
    static constexpr int search_at_once = 0x10;             // 0 spreads a search over several calls
    static constexpr int corners = 0x14;                    // float32[3][3]
    static constexpr int edges = 0x38, inward = 0x50;       // float32[3][2]: unit edge from each corner, and its left
    static constexpr int height = 0x68;                     // float32, the point's over the ground, plus 1.5
    static constexpr int normal = 0x6C, ground = 0x78;      // float32[3]: the ground's normal, and the place under the point
    static constexpr int bytes = 0x84;
};

// A car of the race or the menus.
struct Car {
    static constexpr int model = 0x0;                       // u32, its unpacked file, src/game_car_model.cpp
    static constexpr int record = 0x4;                      // u32, of car_model_records
    static constexpr int paint = 0x8;
    static constexpr int menu_model = 0xC;                  // of the car that a menu loads into it, -1 once loaded
    static constexpr int unknown_10 = 0x10;                 // set to 0 by car_reset; no reader known
    static constexpr int forward = 0x14, left = 0x24, up = 0x34, position = 0x44; // float32[4] rows of the body's matrix
    static constexpr int old_body = 0x54, old_position = 0x84; // the same before the last sample
    static constexpr int wheels = 0x94;                     // Wheel[4]
    static constexpr int box_low = 0x2A4, box_high = 0x2B0; // float32[3]
    static constexpr int inner_low = 0x2BC, inner_high = 0x2C8; // float32[3], part of the box, for the order of its faces
    static constexpr int hub_middle = 0x2D4;                // float32[3], between the wheel hubs, lowered to the ground: its z is height
    static constexpr int height = 0x2DC;                    // float32, of the ground above the body's origin
    static constexpr int grid_slot = 0x2E0;
    static constexpr int brake_light_timer = 0x2E4;         // samples that the brake lights stay on after the button
    static constexpr int braking = 0x2E8, brake_glow = 0x2EC, reversing = 0x2F0; // what its lights show; the glow 0..255
    static constexpr int ground = 0x2F4;                    // 0x84 bytes: the ground under it, first the u32 polygon or 0
    static constexpr int ground_section = 0x2F8;            // u32
    static constexpr int searches_all_ground = 0x304;       // not 0 searches the whole track at once
    static constexpr int ground_distance = 0x35C;           // float32, how far down it is; when simulated
    static constexpr int ground_normal = 0x360, ground_point = 0x36C; // float32[3]
    static constexpr int wheel_turn = 0x378, front_steer = 0x37C, drawn_wheel_radius = 0x380; // float32
    static constexpr int moved_length = 0x384;              // float32
    static constexpr int moved = 0x388, moved_in_car = 0x394, wheel_turned = 0x3A0; // float32, this sample, world and car axes
    static constexpr int speed = 0x3A4;                     // float32
    static constexpr int world_velocity = 0x3A8, car_velocity = 0x3B4, wheel_rate = 0x3C0; // float32
    static constexpr int road_piece = 0x3C4, road_segment = 0x3C8, along_segment = 0x3CC; // u32, s32, float32
    static constexpr int road_point = 0x3D0;                // float32[3], nearest point of the racing line
    static constexpr int top_speed = 0x3DC;                 // float32
    static constexpr int palettes = 0x400;                  // u16 RGBA 5551 [6][16], src/game_car_paint.cpp
    static constexpr int painted = 0x5E0;                   // repainted when it differs from paint_version
    static constexpr int shadow_pose = 0x5E4, shadow_position = 0x614; // float32 matrix, on the ground
    static constexpr int view_depth = 0x624, view_side = 0x628, view_range = 0x630; // float32, from the camera: ahead, to its left and away
    static constexpr int flat_shadow = 0x634, cast_shadow = 0x66C; // models; 0x28 bytes on, a reference to each
    static constexpr int flat_shadow_reference = 0x65C, cast_shadow_reference = 0x694; // u32, the address of each model
    static constexpr int outline = 0x6A4;                   // float32[24][2][3]: a low and a high point, 1/256 metre
    static constexpr int flat_points = 0x8F0, cast_points = 0x920; // s16[8][3] and [24][3]
    static constexpr int apparent_size = 0x9B0;             // float32, how large it looks
    static constexpr int detail = 0x9B4;                    // row of car_detail_levels, -1 when it is not drawn
    static constexpr int track_color = 0x9B8, brightness = 0x9BC; // u8[3], the ground's color under it; s32, its largest channel up to 0xC0
    static constexpr int light = 0x9C0, painted_light = 0x9C4; // u32 RGBA
    static constexpr int light_places = 0x9C8;              // float32[4][3], world: two head lights, two tail lights
    static constexpr int shadow_done = 0x9F8;               // for this frame: 1 its pose, 2 its shape
    static constexpr int drawn_this_frame = 0x9FC;          // a scene drew it: its light and the places of its lamps stand
    static constexpr int bucket = 0xA00;                    // of the depth buckets, 0 the farthest
    static constexpr int playing_sources = 0xA04;           // s16[2]: the engine's source, then the event's; -1 none
    static constexpr int sound_revolutions = 0xA08;         // float32, rpm
    static constexpr int last_gear = 0xA0C;                 // s16, the last one whose change was heard
    static constexpr int skid_level = 0xA0E;                // s16, 0 to 255
    static constexpr int echo_sound = 0xA10, echo_volume = 0xA12, echo_pitch = 0xA14; // s16, -1 none; u16; s32
    static constexpr int lap = 0xA18;                       // laps completed
    static constexpr int timed_laps = 0xA1C;                // laps whose time is settled
    static constexpr int line_lap = 0xA20;                  // lap at this side of the line; -1 before the first crossing
    static constexpr int place = 0xA24;                     // 0 first
    static constexpr int distance = 0xA28, moved_on_road = 0xA2C; // float32
    static constexpr int gap = 0xA30;                       // float32, to the first car on the road, within half a lap either way
    static constexpr int road_order = 0xA34;
    static constexpr int gate_behind = 0xA38, gate_ahead = 0xA3C, due_gate = 0xA40; // u32; the first gate it has not passed yet
    static constexpr int lap_times = 0xA44;                 // float32[30]
    static constexpr int best_lap = 0xABC, race_time = 0xAC0; // float32
    static constexpr int computer_drives = 0xAC8;           // first field of the driver, src/game_drivers.cpp
    static constexpr int driver_path = 0xB14;               // 0x54 bytes, src/game_driver_path.cpp
    static constexpr int hidden = 0xB68, paint_version = 0xB6C;
    static constexpr int opacity = 0xB70;                   // 0 to 0xFF; a ghost's is 0x88
    static constexpr int next_spread = 0xB74;               // into tire_mark_puff_spread
    static constexpr int smoke = 0xB78;                     // u32, src/game_tire_marks.cpp
    static constexpr int surroundings = 0xB7C;              // u32, the kind of track it is on
    static constexpr int left_x = 0xB80, left_depth = 0xB84, right_x = 0xB88, right_depth = 0xB8C; // its ends on screen, quarter pixels and 1/32 metre
    static constexpr int body_chain = 0xB90, body_end = 0xB94, shadow_chain = 0xB98, shadow_end = 0xB9C; // u32, first link and last packet, src/game_car_parts.cpp
    static constexpr int random = 0xBA0;                    // u32
    static constexpr int physics = 0xBA4;                   // src/car_dynamics.h
    static constexpr int wheel_contacts = 0xC6C;            // float32[4][3], world; of the physics
    static constexpr int gear = 0xDE4;                      // of the physics: -1 neutral, 0 first
    static constexpr int wall_impact = 0xF10, scrape = 0xF14; // float32: closing speed at a wall; contact with a car
    static constexpr int engine_revolutions = 0x1898;       // float32, radians per second
    static constexpr int gearbox_flags = 0x189C;            // u8: 1 manual
    static constexpr int bytes = 0x18A0;
};

}
