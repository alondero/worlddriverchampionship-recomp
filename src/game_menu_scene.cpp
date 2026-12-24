#include "game_car.h"
#include "game_career_object.h"
#include "game_screen.h"
#include "race_timebase.h"

#include <initializer_list>

extern "C" {
void func_800011D0(uint8_t*, recomp_context*); // display mode: change, and wait until the VI shows it
void func_80001F1C(uint8_t*, recomp_context*); // starts the cartridge reads that were put off
void func_800021B8(uint8_t*, recomp_context*); // allocates the unpacker's block buffers
void func_800025D8(uint8_t*, recomp_context*); // waits for a retrace
void func_8000D8F8(uint8_t*, recomp_context*); // car: repaints its lamps when they changed
void func_8000E1F4(uint8_t*, recomp_context*); // scene, repeated: moves its camera
void func_8000F9A4(uint8_t*, recomp_context*); // scene, view: choose
void func_8000FAE8(uint8_t*, recomp_context*); // scene, car: follow
void func_8000FBE0(uint8_t*, recomp_context*); // layout, players: ask for a layout of the views
void func_80011870(uint8_t*, recomp_context*); // resets the four scenes
void func_80012080(uint8_t*, recomp_context*); // aimed camera, matrix: what it looks at
void func_800120A0(uint8_t*, recomp_context*); // chase camera, angle bits: turn around the car
void func_800121A8(uint8_t*, recomp_context*); // chase camera, x, y, z bits: offset
void func_800122D4(uint8_t*, recomp_context*); // chase camera, distance bits
void func_80012324(uint8_t*, recomp_context*); // chase camera, height bits
void func_8001620C(uint8_t*, recomp_context*); // out place, line, segment, part bits: place on the driving line
void func_80019E28(uint8_t*, recomp_context*); // address, byte, bytes: fill
void func_80019EC4(uint8_t*, recomp_context*); // to, from, bytes: copy
void func_800216D0(uint8_t*, recomp_context*); // stops all sound and music
void func_80025378(uint8_t*, recomp_context*); // command, packet, shared bytes: allocate the frame arenas
void func_8002ABE4(uint8_t*, recomp_context*); // loads the glow textures
void func_8002BB00(uint8_t*, recomp_context*); // weather number: sets it
void func_8002CB0C(uint8_t*, recomp_context*); // callback, divider: start the input worker
void func_80030124(uint8_t*, recomp_context*); // car: ready to race
void func_800301E4(uint8_t*, recomp_context*); // car, slot: its place on the grid
void func_800301F0(uint8_t*, recomp_context*); // car, on: brake lights
void func_800302B4(uint8_t*, recomp_context*); // car, on: reversing lights
void func_800302E0(uint8_t*, recomp_context*); // car: sets it down on the ground
void func_800303C8(uint8_t*, recomp_context*); // car: how far it moved and how fast that is
void func_800304A8(uint8_t*, recomp_context*); // car: rolls the wheels
void func_80030528(uint8_t*, recomp_context*); // car: poses the wheels
void func_800308A4(uint8_t*, recomp_context*); // car: remembers its pose
void func_800308CC(uint8_t*, recomp_context*); // car: finds the ground under it
void func_800309FC(uint8_t*, recomp_context*); // car: finds its place on the driving line
void func_80030AB0(uint8_t*, recomp_context*); // car: readies its model
void func_80031640(uint8_t*, recomp_context*); // car, model, palette, preview: load
void func_80031A14(uint8_t*, recomp_context*); // track: scenery
void func_800350CC(uint8_t*, recomp_context*); // track, course: select
void func_8003604C(uint8_t*, recomp_context*); // track, number: load
void func_800362EC(uint8_t*, recomp_context*); // track, bytes: reserve
void func_8003C940(uint8_t*, recomp_context*); // free heap bytes
void func_8003C9A4(uint8_t*, recomp_context*); // frees every allocation
void func_8003C9DC(uint8_t*, recomp_context*); // bytes: allocate
void func_8004DD64(uint8_t*, recomp_context*); // loads the front end's screen
void func_8004DE04(uint8_t*, recomp_context*); // loads the track and cars behind the menus
void func_80051E18(uint8_t*, recomp_context*); // screen: allocate everything the menus draw with
void func_80051FA8(uint8_t*, recomp_context*); // screen: load the art and set up the page
void func_8005240C(uint8_t*, recomp_context*); // screen: first start after power on
void func_80052FFC(uint8_t*, recomp_context*); // screen: its menu
void func_800598E8(uint8_t*, recomp_context*); // menu: its car preview
void func_8005BB74(uint8_t*, recomp_context*); // car preview: moves the shown car and the camera
void func_8006F1E0(uint8_t*, recomp_context*); // writes the whole data cache back
void func_8006F63C(uint8_t*, recomp_context*); // format, ...: debug print
}

// The scene behind the menus: a track with three cars on it, which the car
// preview (src/game_car_preview.cpp) moves, repaints and films. Loading it and
// the front end's screen after power on or a race, and moving it once for each
// input sample. src/game_menu_frame.cpp runs the menus themselves. Game thread.
namespace {
using namespace wdc::screen;
namespace records = wdc::career;

constexpr gpr screen = address(0x80092EE8);
constexpr gpr menu_active = address(0x80092EBC), power_on = address(0x80092EC8); // u8
constexpr gpr introduction = address(0x80092E18);   // its race setup
constexpr gpr race_mode = address(0x800923E4);
constexpr int intro = 0x11;                         // race mode, ends on a white picture

constexpr gpr car_count = address(0x80080D90), player_cars = address(0x800ABE30); // s32, s32[2]
constexpr int menu_cars = 3, players = 2;
constexpr int car_bytes = 0xD800;                   // of model and textures; its address is the car's first word
constexpr int lit = 0x9FC;                          // car, s32: a scene of the last frame lit it
constexpr gpr track = address(0x800821B0);          // track data pointer first
constexpr int track_bytes = 600000, menu_track = 10; // the oval
constexpr int driving_line = 0x5C;                  // track data, u32
constexpr gpr start_place = address(0x800DF490);    // nothing reads it

// Every player has a view and a mirror, two scenes. The menus draw only the first.
constexpr uint32_t scenes = 0x800ABE40, player_scenes = 0x2830;
constexpr int chase_camera = 0x11C, chasing = 3;    // scene field, view
constexpr gpr blank_matrix = address(0x80094F44);   // all zeros, until the preview aims the camera
gpr view(int player) { return address(scenes + uint32_t(player) * player_scenes); }
gpr camera(int player) { return ADD32(view(player), chase_camera); }

constexpr gpr simulated = address(0x8007DF40), profiler = address(0x8007D790);
constexpr uint32_t shown_parts[] = {0x8007DF70, 0x8007DF74, 0x8007DF6C, 0x8007D808, 0x8007D7F4, 0x8007DF78}; // s32:
    // the track, its props, the sky, cars, brake lights and reflections
constexpr gpr draw_marks = address(0x8007DF84);     // s32: tire marks
constexpr gpr unknown_8059C = address(0x8008059C), unknown_94F90 = address(0x80094F90); // cleared; no reader known
constexpr gpr high_resolution = address(0x8007E5B4), next_high_resolution = address(0x8007E5B8);
constexpr gpr samples_waiting = address(wdc::timebase::samples_waiting);
constexpr gpr frame_callback = address(0x8007D848), menu_frame = address(0x8004E950);

// Two pictures of 320 by 480, 16 bits a pixel. The menus' display mode is 3.
constexpr gpr pictures = address(0x8007D748), shown_display = address(0x8007D764); // u32
constexpr int row_bytes = 640, picture_bytes = 480 * row_bytes, menu_display = 3;

void each_car(uint8_t* rdram, const Frame& frame, std::initializer_list<recomp_func_t*> steps) {
    for (int32_t i = 0; i < int32_t(MEM_W(0, car_count)); ++i)
        for (recomp_func_t* step : steps) frame.call(step, wdc::car::object(i));
}

// Changes to the menus' display mode, with nothing left of the last scene in
// either picture. After the introduction that is its white picture between
// black bars, which the title page fades from.
void open_display(uint8_t* rdram, const Frame& frame) {
    if (int32_t(MEM_W(4, MEM_W(0, shown_display))) >= 480) return;
    const auto fill = [&](int32_t from, int value, int32_t bytes) {
        frame.call(func_80019E28, ADD32(MEM_W(0, pictures), from), value, bytes);
    };
    if (MEM_W(0, race_mode) != intro) {
        fill(0, 0, 2 * picture_bytes);
        frame.call(func_8006F1E0);
        frame.call(func_800011D0, menu_display);
        return;
    }
    // The first picture is still shown while the second is painted.
    constexpr int bar = 121 * row_bytes, lower_bar = 359 * row_bytes;
    fill(picture_bytes, 0, bar);
    fill(picture_bytes + bar, 0xFF, 239 * row_bytes);
    fill(picture_bytes + lower_bar, 0, bar);
    frame.call(func_8006F1E0);
    frame.call(func_800011D0, menu_display);
    const gpr first = MEM_W(0, pictures);
    frame.call(func_80019EC4, first, ADD32(first, picture_bytes), picture_bytes);
    frame.call(func_8006F1E0);
}
}

// USA func_8004DD40(out address): the camera the car preview works with.
extern "C" void func_8004DD40(uint8_t* rdram, recomp_context* ctx) {
    const gpr out = ctx->r4;
    wdc_require_guest_range(out, 4, 4);
    MEM_W(0, out) = camera(0);
}

// USA func_8004DD54(): leaves the menus after the current frame.
extern "C" void func_8004DD54(uint8_t* rdram, recomp_context*) { MEM_B(0, menu_active) = 0; }

// USA func_8004DD64(): loads the front end's screen. After power on it opens
// the title page and leaves it for the introduction at once.
extern "C" void func_8004DD64(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr double_height = address(0x80099C60); // s32: menu art covers two lines a row
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_800216D0);
    MEM_W(0, double_height) = 1;
    frame.call(func_80051E18, screen);
    frame.call(func_8006F63C, address(0x8009DD80)); // "hey\n"
    if (MEM_BU(0, power_on) != 0) {
        frame.call(func_8006F63C, address(0x8009DD88)); // "there\n"
        frame.call(func_8005240C, screen);
        MEM_B(0, power_on) = 0;
        frame.call(func_80019EC4, records::next_race, introduction, int(records::RaceSetup::bytes));
        MEM_B(0, menu_active) = 0;
    }
    frame.call(func_80051FA8, screen);
}

// USA func_8004DE04(): loads the scene behind the menus: the track, three cars
// of the first model, and cameras 4 units behind two of them. Waits for the
// first input sample.
extern "C" void func_8004DE04(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    const auto cars = [&]() -> int32_t { return MEM_W(0, car_count); };
    MEM_W(0, car_count) = menu_cars;
    frame.call(func_800362EC, track, track_bytes);
    for (int32_t i = 0; i < cars(); ++i) {
        const gpr car = wdc::car::object(i);
        MEM_W(0, car) = frame.call(func_8003C9DC, car_bytes);
        frame.call(func_80031640, car, 0, 0, 0);
        frame.call(func_80030AB0, car);
    }
    frame.call(func_8003604C, track, menu_track);
    frame.call(func_800350CC, track, 0);
    frame.call(func_8002BB00, 0);
    frame.call(func_80031A14, track);
    for (int32_t i = 0; i < cars(); ++i) {
        const gpr car = wdc::car::object(i);
        frame.call(func_800301E4, car, cars() - i - 1);
        frame.call(func_80030124, car);
    }

    MEM_W(0, unknown_8059C) = 0;
    for (uint32_t part : shown_parts) MEM_W(0, address(part)) = 1;
    MEM_W(0, draw_marks) = 0;
    frame.call(func_80011870);
    open_display(rdram, frame);
    MEM_W(0, high_resolution) = 0;
    MEM_W(0, next_high_resolution) = 1;
    frame.call(func_8000FBE0, 3, 1); // letterboxed, one player

    for (int player = 0; player < players; ++player) {
        MEM_W(player * 4, player_cars) = player;
        frame.call(func_8000FAE8, view(player), wdc::car::object(player));
        frame.call(func_8000F9A4, view(player), chasing);
        frame.call(func_800120A0, camera(player), 1.55f);
        frame.call(func_800121A8, camera(player), 0.0f, 1.8f, 0.0f);
        frame.call(func_800122D4, camera(player), 4.0f);
        frame.call(func_80012324, camera(player), 2.0f);
    }
    frame.call(func_80012080, camera(0), blank_matrix);
    frame.call(func_8002ABE4);
    frame.call(func_8002CB0C, 0, 0);
    while (MEM_W(0, samples_waiting) == 0) frame.call(func_800025D8);
    frame.call(func_8001620C, start_place, int32_t(MEM_W(driving_line, MEM_W(0, track))), 0, 0.0f);
}

// USA func_8004E6E8(): runs while no graphics task reads the last frame's
// data, like func_8000A240 in a race. Repaints the lamps of the cars that were
// drawn and starts the cartridge reads that were put off.
extern "C" void func_8004E6E8(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    for (int32_t i = 0; i < int32_t(MEM_W(0, car_count)); ++i)
        if (const gpr car = wdc::car::object(i); MEM_W(lit, car) != 0) frame.call(func_8000D8F8, car);
    frame.call(func_80001F1C);
}

// USA func_8004E758(): moves the cars, by way of the car preview, and the
// camera for one input sample. Nothing is simulated.
extern "C" void func_8004E758(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    each_car(rdram, frame, {func_800308A4});
    for (int player = 0; player < players; ++player)
        for (recomp_func_t* lights : {func_800301F0, func_800302B4})
            frame.call(lights, wdc::car::object(MEM_W(player * 4, player_cars)), 0);
    frame.call(func_8005BB74, frame.call(func_800598E8, frame.call(func_80052FFC, screen)));
    each_car(rdram, frame, {func_800308CC, func_800302E0, func_800303C8, func_800304A8, func_80030528, func_800309FC});
    frame.call(func_8000E1F4, view(0), 0);
}

// USA func_8004E8BC(): the scene callback that opens the menus: frees what the
// last scene held, loads the menus' own and hands the frames to func_8004E950.
extern "C" void func_8004E8BC(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_8003C9A4);
    frame.call(func_80025378, 0x38000, 0x38000, 0x8000);
    frame.call(func_800021B8);
    frame.call(func_8004DE04);
    MEM_W(0, profiler) = 0;
    frame.call(func_8004DD64);
    const gpr hexadecimal = frame.call(func_8003C940), decimal = frame.call(func_8003C940);
    frame.call(func_8006F63C, address(0x8009DD90), hexadecimal, decimal); // "Free: 0x%08x or %d bytes\n"
    MEM_W(0, simulated) = 0;
    MEM_W(0, unknown_94F90) = 0;
    MEM_W(0, frame_callback) = menu_frame;
}
