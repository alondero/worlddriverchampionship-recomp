#include "game_car.h"
#include "guest_call.h"
#include "guest_memory.h"
#include "scene_commands.h"

#include <initializer_list>

extern "C" {
void func_800093D8(uint8_t*, recomp_context*); // smoke: queues a car's puffs when they are near
void func_80009094(uint8_t*, recomp_context*); // node's draw: smoke puffs
void func_8000DBA0(uint8_t*, recomp_context*); // scene, position, direction: builds its fog table
void func_8000E020(uint8_t*, recomp_context*); // scene, secondary: build
void func_8000E06C(uint8_t*, recomp_context*); // scene, flipped: whether the course is mirrored
void func_8000E148(uint8_t*, recomp_context*); // scene, left, top, width, height
void func_8000E18C(uint8_t*, recomp_context*); // scene, plain: a plain background instead of the sky
void func_8000E1A0(uint8_t*, recomp_context*); // scene, red, green, blue: background
void func_8000E1BC(uint8_t*, recomp_context*); // scene, shown
void func_8000F87C(uint8_t*, recomp_context*); // scene: pixels per unit of width at depth 1
void func_8000F8BC(uint8_t*, recomp_context*); // scene: empties its node list
void func_8000F988(uint8_t*, recomp_context*); // scene, draw range bits
void func_800108B4(uint8_t*, recomp_context*); // submits every simulated car
void func_80010DA0(uint8_t*, recomp_context*); // scene: sets up the depth buckets
void func_80011D54(uint8_t*, recomp_context*); // camera, width bits, height bits, range bits: view and projection
void func_80011E4C(uint8_t*, recomp_context*); // camera: resets it
void func_80012258(uint8_t*, recomp_context*); // chase camera: resets it
void func_80012884(uint8_t*, recomp_context*); // trackside camera: resets it
void func_80014498(uint8_t*, recomp_context*); // f12 x, f14 y: heading angle
void func_8001A090(uint8_t*, recomp_context*); // vector, vector: dot product
void func_8001A0C8(uint8_t*, recomp_context*); // out, vector, vector: difference
void func_8001A97C(uint8_t*, recomp_context*); // to, from: copy matrix
void func_800224F0(uint8_t*, recomp_context*); // object: submits one freestanding course object
void func_80022C90(uint8_t*, recomp_context*); // track: queues the sky
void func_8002343C(uint8_t*, recomp_context*); // queues the visible track sections
void func_80023ABC(uint8_t*, recomp_context*); // tire marks: queues them
void func_80023E40(uint8_t*, recomp_context*); // left, top, width (negative mirrors), height: viewport
void func_800241D4(uint8_t*, recomp_context*); // left, top, width, height, red, green, blue: fill
void func_800245AC(uint8_t*, recomp_context*); // left, top, width, height: scissor
void func_80024734(uint8_t*, recomp_context*); // left, top, width, height: black lines around it
void func_800255E0(uint8_t*, recomp_context*); // node's draw: sky
void func_80025730(uint8_t*, recomp_context*); // node's draw: depth sorted mesh
void func_800257C0(uint8_t*, recomp_context*); // node's draw: freestanding object
void func_80026000(uint8_t*, recomp_context*); // viewport: sets the clipping guard band
void func_80026FB0(uint8_t*, recomp_context*); // bucket, material, display list, extra: adds a command to it
void func_80027800(uint8_t*, recomp_context*); // node's draw: track section
void func_800282F0(uint8_t*, recomp_context*); // node's draw: car part
void func_80029E2C(uint8_t*, recomp_context*); // draws the cars that were put aside
void func_80029E50(uint8_t*, recomp_context*); // forgets the cars that were put aside
void func_8002A3A8(uint8_t*, recomp_context*); // glow: draws it by how much of it shows
void func_8002AA84(uint8_t*, recomp_context*); // scene: resets the glows of the sun and the cars
void func_8002AC60(uint8_t*, recomp_context*); // profiler: track, red, green, blue, label
void func_8002D084(uint8_t*, recomp_context*); // arena reflection vectors, 0x20 bytes
void func_8002D198(uint8_t*, recomp_context*); // command count: arena display list
void func_8002E13C(uint8_t*, recomp_context*); // draws the active scene's race panel
void func_80070920(uint8_t*, recomp_context*); // out matrix, out vectors, eye, target, up: reflection
void wdc_distance3(uint8_t*, recomp_context*); // point, point: f0
void func_8001172C(uint8_t*, recomp_context*);
void func_800118D8(uint8_t*, recomp_context*);
void func_800119E8(uint8_t*, recomp_context*);
void func_800119FC(uint8_t*, recomp_context*);
void func_80010964(uint8_t*, recomp_context*);
void func_80010EA0(uint8_t*, recomp_context*);
void func_80011BA0(uint8_t*, recomp_context*);
void func_80011C3C(uint8_t*, recomp_context*);
}

// Drawing one 0x1418-byte scene, in two passes per frame. The first gives the
// geometry to the BOSS microcode and queues a node for each thing it transforms;
// the second waits for each node's vertices and writes the RDP display list.
// Every scene of the frame has its first pass before any has its second. Game thread.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;
using wdc::guest::load_float;
using wdc::guest::store_float;

constexpr gpr active_scene = address(0x8007E570), view_count = address(0x8007E574);
constexpr uint32_t scenes = 0x800ABE40, scene_bytes = 0x1418;
constexpr int scene_count = 4;                    // two players, each with a mirror behind it
constexpr gpr car_count = address(0x80080D90);
constexpr gpr race_mode = address(0x800923E4);
constexpr int information = 0xA;                  // a race mode without cars
constexpr gpr track = address(0x800821B0);        // track data pointer first
constexpr gpr tire_marks = address(0x800821C0);
constexpr gpr weather = address(0x8007FD54);      // its record; s32 flags at +14
constexpr int weather_flags = 0x14, sun_glows = 2, lights_glow = 4;

// State of the scene being drawn.
constexpr gpr camera = address(0x8007ED6C), viewport = address(0x8007ED60);
constexpr gpr perspective_scale = address(0x8007ED64); // u16
constexpr gpr view_matrix = address(0x8007ED68);       // arena copy
constexpr gpr combined_matrix = address(0x800B2A40);   // view and projection
constexpr gpr buckets = address(0x8007ED98);           // depth buckets; 0 before they are set up
constexpr gpr depth_scale = address(0x8007EF44);       // 2^31 / (32 * perspective scale)
constexpr gpr winding = address(0x8007EF58);           // s32: 0, or -1 when mirrored; flips the area test
constexpr gpr hidden_faces = address(0x8007EF4C);      // a face with any of these flags is not drawn
constexpr gpr drawn_detail = address(0x8007F750), least_detail = address(0x8007F74C); // nothing reads the first
constexpr gpr in_target_speed = address(0x8007E92C);
constexpr gpr fog_material = address(0x8007E680);

// Bits of a face's flags. The low 4 hide it on a course, bits 8 to 14 by distance.
constexpr int in_front_view = 0x20, outside_target_speed = 0x80, in_other_views = 0x8000;

// Scene fields.
constexpr int left = 0x0, top = 0x4, width = 0x8, height = 0xC, saved_viewport = 0x18, saved_matrix = 0x1C,
    saved_perspective = 0x5C, draw_range = 0x60, shown = 0x64, first_node = 0x68, look_back = 0x78, secondary = 0x7C,
    mirrored = 0x84, mirror = 0x88, plain = 0x8C, background = 0x90, car_camera = 0x9C, chase = 0x11C, key_camera = 0x224,
    attract_left = 0x2B0, attract_view = 0x2B4, hold = 0x2B8, key_field = 0x2C0, active_camera = 0x2DC,
    car_field = 0x2E0, unknown_2E4 = 0x2E4, hud_shown = 0x2E8, hud_overridden = 0x2EC, sun_glow = 0x2F4, car_glows = 0x370,
    fog_color = 0x13FC, fog_amount = 0x13FF, camera_mode = 0x1400, cut_frames = 0x140C, restart = 0x1410,
    sign_since = 0x1414;

// Glows: 0x7C bytes each, four for a car, head lights first.
constexpr int glow_bytes = 0x7C, car_glow_bytes = 0x1F0;
constexpr int glow_depth = 0x30, glow_brightness = 0x58, glow_size = 0x60;

// Camera: float32 forward, right and up at +0, +10 and +20, then its position.
constexpr int right = 0x10, up = 0x20, position = 0x30, travelled = 0x50;

// Car fields.
constexpr int car_position = 0x44, braking = 0x2E8, view_depth = 0x624, view_side = 0x628, range = 0x630,
    light_poses = 0x9F8, light_fixed = 0x9FC, smoke = 0xB78;

// A queued node: next, type, then what its draw takes. Bits of the type say
// what must be set up before the first such node.
enum Node { Sky = 0x102, Car = 0x300, Section = 0x301, Mesh = 0x304, Object = 0x305, Smoke = 0x306, LateCars = 0x307 };
constexpr int needs_buckets = 0x100, needs_fog_color = 0x200;

// Coloured spans of the profiler's third bar. `label` is the text in the ROM.
struct Span { int red, green, blue; uint32_t label; };
constexpr Span calc_sky{0x40, 0xC0, 0xFF, 0x8009A4C0}, calc_boxes{0x60, 0x40, 0x20, 0x8009A4CC},
    calc_skins{0xFF, 0x90, 0, 0x8009A4D8}, calc_cars{0, 0xC0, 0, 0x8009A4E4};
constexpr Span draw_readouts{0xFF, 0, 0x80, 0x8009A554}, other{0xFF, 0xFF, 0, 0};
void profile(const Frame& frame, const Span& span) {
    frame.call(func_8002AC60, 2, span.red, span.green, span.blue, int32_t(span.label));
}

struct Drawing { int type; Span span; recomp_func_t* draw; };
const Drawing drawings[] = {
    {Section, {0x60, 0x40, 0x20, 0x8009A4F0}, func_80027800},  // "Draw boxes"
    {Car, {0, 0xC0, 0, 0x8009A4FC}, func_800282F0},            // "Draw cars"
    {Mesh, {0x30, 0x30, 0x30, 0x8009A508}, func_80025730},     // "Draw bucketed objects"
    {Object, {0xFF, 0x90, 0, 0x8009A520}, func_800257C0},      // "Draw skins"
    {Smoke, {0xC0, 0xC0, 0xC0, 0x8009A52C}, func_80009094},    // "Draw stamps"
    {LateCars, {0x80, 0xFF, 0x80, 0x8009A538}, func_80029E2C}, // "Draw all cars"
    {Sky, {0x40, 0xC0, 0xFF, 0x8009A548}, func_800255E0},      // "Draw sky"
};

// Whether the scene is drawn. A mirror goes when the view before it, its own
// player's, looks back.
bool visible(uint8_t* rdram, gpr scene) {
    if (MEM_W(shown, scene) == 0) return false;
    return MEM_W(secondary, scene) == 0 || MEM_W(look_back, ADD32(scene, -int(scene_bytes))) == 0;
}
bool front_view_of_one_player(uint8_t* rdram, gpr scene) {
    return MEM_W(0, view_count) == 2 && MEM_W(secondary, scene) == 0;
}
bool weather_has(uint8_t* rdram, int flag) { return (MEM_W(weather_flags, MEM_W(0, weather)) & flag) != 0; }
}

// USA func_80010964(): queues the smoke of every car, only in the front view of
// one player.
extern "C" void func_80010964(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr draw_track = address(0x8007DF70);
    const Frame frame(rdram, ctx, 0x20);
    if (MEM_W(secondary, MEM_W(0, active_scene)) != 0 || MEM_W(0, view_count) != 2 || MEM_W(0, draw_track) == 0) return;
    for (int32_t i = 0; i < int32_t(MEM_W(0, car_count)); ++i)
        if (const gpr puffs = MEM_W(smoke, wdc::car::object(i))) frame.call(func_800093D8, puffs);
}

// USA func_80010A5C(scene): the first pass. Makes the scene active, loads its
// camera and queues sky, track, tire marks, course objects, cars and smoke.
extern "C" void func_80010A5C(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    wdc_require_guest_range(scene, scene_bytes, 4);
    const Frame frame(rdram, ctx, 0x38);
    if (!visible(rdram, scene)) return;
    const auto get = [&](int field) { return int32_t(MEM_W(field, scene)); };
    frame.call(func_8000F8BC, scene);
    MEM_W(0, active_scene) = int32_t(scene);
    MEM_W(0, camera) = get(active_camera);
    frame.call(func_80011D54, get(active_camera), float(get(width)), float(get(height)), load_float(rdram, scene, draw_range));
    frame.call(func_8000F87C, scene);
    frame.call(func_800118D8);
    frame.call(func_80023E40, get(left), get(top), get(mirrored) != 0 ? -get(width) : get(width), get(height));
    const gpr eye = get(active_camera);
    frame.call(func_8000DBA0, scene, ADD32(eye, position), eye);

    // The second pass restores these.
    frame.call(func_8001A97C, ADD32(scene, saved_matrix), combined_matrix);
    MEM_H(saved_perspective, scene) = MEM_HU(0, perspective_scale);
    MEM_W(saved_viewport, scene) = MEM_W(0, viewport);
    wdc::scene::command(rdram, 0x06000010, MEM_HU(0, perspective_scale));
    wdc::scene::command(rdram, 0x0403F870, uint32_t(MEM_W(0, view_matrix)) & 0xFFFFFF);

    if (get(plain) != 1) {
        profile(frame, calc_sky);
        frame.call(func_80022C90, track);
    }
    profile(frame, calc_boxes);
    frame.call(func_8002343C);
    frame.call(func_80023ABC, tire_marks);
    if (get(secondary) == 0) {
        constexpr int objects = 0x2FC, object_count = 0x300, object_bytes = 0x28;
        const auto data = [&] { return gpr(MEM_W(0, track)); };
        profile(frame, calc_skins);
        for (int32_t i = 0; i < int32_t(MEM_W(object_count, data())); ++i)
            frame.call(func_800224F0, ADD32(MEM_W(objects, data()), i * object_bytes));
    }
    profile(frame, calc_cars);
    if (MEM_W(0, race_mode) == information) return;
    frame.call(func_800108B4);
    if (front_view_of_one_player(rdram, scene)) frame.call(func_80010964);
}

// USA func_80010EA0(scene): sets up the depth buckets.
extern "C" void func_80010EA0(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80010DA0, gpr(ctx->r4));
}

// USA func_80010ECC(scene): the second pass. Draws the queued nodes in their
// order, then glows, the frame around the view and the race panel.
extern "C" void func_80010ECC(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    wdc_require_guest_range(scene, scene_bytes, 4);
    const Frame frame(rdram, ctx, 0x70);
    if (!visible(rdram, scene)) return;
    const auto get = [&](int field) { return int32_t(MEM_W(field, scene)); };
    const auto on_view = [&](recomp_func_t* function, int grow = 0) {
        frame.call(function, get(left) - grow, get(top) - grow, get(width) + 2 * grow, get(height) + 2 * grow);
    };

    MEM_W(0, winding) = get(mirrored) != 0 ? -1 : 0;
    MEM_W(0, drawn_detail) = get(secondary) != 0;
    if (int32_t(MEM_W(0, drawn_detail)) < int32_t(MEM_W(0, least_detail))) MEM_W(0, drawn_detail) = MEM_W(0, least_detail);
    MEM_W(0, active_scene) = int32_t(scene);
    MEM_W(0, camera) = get(active_camera);
    MEM_W(0, viewport) = get(saved_viewport);
    MEM_H(0, perspective_scale) = MEM_HU(saved_perspective, scene);
    frame.call(func_8001A97C, combined_matrix, ADD32(scene, saved_matrix));
    const auto hide = [&](int choices, int hidden) { MEM_W(0, hidden_faces) = (MEM_W(0, hidden_faces) & 0xFFFF & ~choices) | hidden; };
    hide(outside_target_speed, MEM_W(0, in_target_speed) != 0 ? 0 : outside_target_speed);
    hide(in_front_view | in_other_views, front_view_of_one_player(rdram, scene) ? in_front_view : in_other_views);

    frame.call(func_800119FC);
    MEM_W(0, buckets) = 0;
    on_view(func_800245AC);
    // Without a sky, or when the camera looks steeply down, the background is
    // plain, with as much fog as there is at the end of the view.
    if (get(plain) == 1 || load_float(rdram, get(active_camera), 8) < -0.5f) {
        const auto channel = [&](int i) {
            const int32_t base = MEM_BU(background + i, scene);
            return int32_t(((MEM_BU(fog_color + i, scene) - base) * int32_t(MEM_BU(fog_amount, scene))) >> 8) + base;
        };
        frame.call(func_800241D4, get(left), get(top), get(width), get(height), channel(0), channel(1), channel(2));
    }
    frame.call(func_80026000, int32_t(MEM_W(0, viewport)));
    MEM_W(0, depth_scale) = int32_t(0x80000000u / (uint32_t(MEM_HU(0, perspective_scale)) << 5));

    bool fog_color_set = false;
    for (gpr node = get(first_node); node != 0; node = MEM_W(0, node)) {
        if (MEM_W(0, buckets) == 0 && (MEM_W(4, node) & needs_buckets)) frame.call(func_80010EA0, scene);
        if (!fog_color_set && (MEM_W(4, node) & needs_fog_color)) {
            // SetFogColor with half alpha, in the farthest bucket.
            const gpr list = frame.call(func_8002D198, 2);
            frame.call(func_80026FB0, 0, fog_material, list, 0);
            const auto channel = [&](int i) { return uint32_t(MEM_BU(fog_color + i, MEM_W(0, active_scene))); };
            MEM_W(0, list) = 0xF8000000;
            MEM_W(4, list) = channel(0) << 24 | channel(1) << 16 | channel(2) << 8 | 0x80;
            MEM_W(8, list) = 0xDF000000;
            MEM_W(12, list) = 0;
            fog_color_set = true;
        }
        const int32_t type = MEM_W(4, node);
        for (const Drawing& drawing : drawings) {
            if (drawing.type != type) continue;
            profile(frame, drawing.span);
            if (type == LateCars) frame.call(drawing.draw);
            else frame.call(drawing.draw, ADD32(node, 8));
            break;
        }
    }

    if (get(secondary) == 0 && weather_has(rdram, lights_glow)) {
        for (int32_t i = 0; i < int32_t(MEM_W(0, car_count)); ++i) {
            const int lights = MEM_W(braking, wdc::car::object(i)) != 0 ? 4 : 2;
            for (int j = 0; j < lights; ++j) {
                const gpr glow = ADD32(scene, car_glows + i * car_glow_bytes + j * glow_bytes);
                const float depth = load_float(rdram, glow, glow_depth);
                const float scale = depth < 16.0f ? 6.25f : 100.0f / depth;
                store_float(rdram, glow, glow_size, load_float(rdram, glow, glow_brightness) * scale);
                frame.call(func_8002A3A8, glow);
            }
        }
    }
    if (get(secondary) == 0 && MEM_W(0, view_count) == 2 && weather_has(rdram, sun_glows))
        frame.call(func_8002A3A8, ADD32(scene, sun_glow));

    on_view(func_80024734);
    if (get(secondary) != 0) {
        // A mirror's frame is two lines thick.
        on_view(func_800245AC, 1);
        on_view(func_80024734, 1);
        on_view(func_800245AC);
    }
    profile(frame, draw_readouts);
    frame.call(func_8002E13C);
    profile(frame, other);
}

// USA func_8001172C(scene): the state a scene has before a race sets it up.
extern "C" void func_8001172C(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    wdc_require_guest_range(scene, scene_bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const auto set = [&](int field, int32_t value) { MEM_W(field, scene) = value; };
    frame.call(func_8000E148, scene, 80, 60, 160, 120);
    frame.call(func_8000F988, scene, 384.0f);
    frame.call(func_8000E020, scene, 0);
    frame.call(func_8000E06C, scene, 0);
    set(mirror, 0);
    frame.call(func_8000E18C, scene, 0);
    frame.call(func_8000E1A0, scene, 0x50, 0x70, 0xB0);
    frame.call(func_8000E1BC, scene, 0);
    for (int field : {active_camera, car_field, unknown_2E4, key_field, attract_left}) set(field, 0);
    set(attract_view, 5);
    set(hold, -1);
    set(cut_frames, 1);
    set(restart, 1);
    for (int field : {sign_since, hud_shown, hud_overridden}) set(field, 0);
    frame.call(func_80011E4C, ADD32(scene, car_camera));
    frame.call(func_80012884, ADD32(scene, key_camera));
    frame.call(func_80012258, ADD32(scene, chase));
    set(look_back, 0);
    set(camera_mode, 0);
    frame.call(func_8002AA84, scene);
}

// USA func_80011870(): resets the four scenes.
extern "C" void func_80011870(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    for (int i = 0; i < scene_count; ++i) frame.call(func_8001172C, address(scenes + uint32_t(i) * scene_bytes));
}

// USA func_800118D8(): what the cars need of the active camera: the vectors
// their reflections use, and where each car is in the view.
extern "C" void func_800118D8(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr reflections = address(0x8007DF78), reflection_vectors = address(0x8007E8D4), scratch = address(0x800B2980);
    const Frame frame(rdram, ctx, 0x48);
    if (MEM_W(0, reflections) != 0) {
        const gpr vectors = frame.call(func_8002D084);
        MEM_W(0, reflection_vectors) = int32_t(vectors);
        const auto axis = [&](int offset) { return load_float(rdram, MEM_W(0, camera), offset); };
        frame.call(func_80070920, scratch, vectors, 0.0f, 0.0f, 0.0f, axis(0), axis(4), axis(8),
                   axis(up), axis(up + 4), axis(up + 8));
        // Takes out the green the library gives the second vector's light.
        MEM_B(0x15, vectors) = 0;
        MEM_B(0x11, vectors) = MEM_BU(0x15, vectors);
    }
    for (int32_t i = 0; i < int32_t(MEM_W(0, car_count)); ++i) frame.call(func_80011C3C, wdc::car::object(i));
}

// USA func_800119E8(): does nothing, once for each car.
extern "C" void func_800119E8(uint8_t*, recomp_context*) {
}

// USA func_800119FC(): prepares the second pass of the active scene. Nothing
// reads the sky column or the viewport's inverse; only the last call matters.
extern "C" void func_800119FC(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr sky_column = address(0x8007F998);   // s32, 0 to 511 around the horizon
    constexpr gpr inverse_view = address(0x800B49FC); // s32[4]: -centre x, y, then 16.16 1 / scale x, y
    constexpr float columns_per_radian = 81.4873276f; // 512 for a turn
    const Frame frame(rdram, ctx, 0x28);
    const auto eye = [&] { return gpr(MEM_W(0, camera)); };
    const float heading = frame.call_float(func_80014498, load_float(rdram, eye()), load_float(rdram, eye(), 4));
    MEM_W(0, sky_column) = ((int32_t(MEM_W(travelled, eye())) >> 6) - TRUNC_W_S(heading * columns_per_radian) + 511) & 511;
    const auto view = [&](int field) { return int32_t(MEM_H(field, MEM_W(0, viewport))); };
    MEM_W(8, inverse_view) = 0x10000 / view(0);
    MEM_W(0xC, inverse_view) = 0x10000 / view(2);
    MEM_W(0, inverse_view) = -view(8);
    MEM_W(4, inverse_view) = -view(0xA);
    frame.call(func_80029E50);
    for (int32_t i = 0; i < int32_t(MEM_W(0, car_count)); ++i) frame.call(func_800119E8);
}

// USA func_80011BA0(car): lets its lights be placed anew this frame.
extern "C" void func_80011BA0(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    wdc_require_guest_range(car, wdc::car::car_bytes, 4);
    MEM_W(light_fixed, car) = 0;
    MEM_W(light_poses, car) = 0;
}

// USA func_80011BB8(): the same for every car, once per frame.
extern "C" void func_80011BB8(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    for (int32_t i = 0; i < int32_t(MEM_W(0, car_count)); ++i) frame.call(func_80011BA0, wdc::car::object(i));
}

// USA func_80011C3C(car): its distance from the active camera, and how far it
// is along the camera's forward and right axes. World units.
extern "C" void func_80011C3C(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    wdc_require_guest_range(car, wdc::car::car_bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    const gpr offset = frame.local(0x1C), place = ADD32(car, car_position);
    const auto eye = [&](int field) { return ADD32(MEM_W(0, camera), field); };
    store_float(rdram, car, range, frame.call_float(wdc_distance3, eye(position), place));
    frame.call(func_8001A0C8, offset, place, eye(position));
    store_float(rdram, car, view_depth, frame.call_float(func_8001A090, eye(0), offset));
    store_float(rdram, car, view_side, frame.call_float(func_8001A090, eye(right), offset));
}
