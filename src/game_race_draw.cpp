#include "game_car.h"
#include "guest_memory.h"
#include "race_display.h"

extern "C" {
void func_80001D34(uint8_t*, recomp_context*); // function to run before the next picture is swapped in: set
void func_80001F1C(uint8_t*, recomp_context*); // starts the cartridge reads that were put off
void func_8000D8F8(uint8_t*, recomp_context*); // car: repaints its lamps
void func_80010A5C(uint8_t*, recomp_context*); // scene: first pass, geometry
void func_80010ECC(uint8_t*, recomp_context*); // scene: second pass, display list
void func_80011BB8(uint8_t*, recomp_context*); // lets every car's lights be placed anew
void func_8001F9CC(uint8_t*, recomp_context*); // sounds: begin frame
void func_800214C8(uint8_t*, recomp_context*); // sounds: give voices to this frame's requests
void func_80024038(uint8_t*, recomp_context*); // begins the BOSS command list
void func_80024094(uint8_t*, recomp_context*); // starts the RSP on it
void func_800241C0(uint8_t*, recomp_context*); // clears the whole picture in the next 3 frames
void func_8002430C(uint8_t*, recomp_context*); // red, green, blue: clears the picture
void func_80024364(uint8_t*, recomp_context*); // left, top, right, bottom, red, green, blue, alpha: blends over it
void func_800245AC(uint8_t*, recomp_context*); // left, top, width, height: scissor
void func_80024D38(uint8_t*, recomp_context*); // picks the picture to draw in; begins the display list
void func_80024FCC(uint8_t*, recomp_context*); // finishes the frame's lists and submits them
void func_80025350(uint8_t*, recomp_context*); // counts down the frames that clear the picture
void func_80025968(uint8_t*, recomp_context*); // course object, seconds: move its parts
void func_8002BDFC(uint8_t*, recomp_context*); // animated texture, seconds: advance
void func_8002BF30(uint8_t*, recomp_context*); // colour cycle, seconds: advance
void func_80044F60(uint8_t*, recomp_context*); // pause panel: update
void func_80044FA8(uint8_t*, recomp_context*); // pause panel: begin drawing
void func_80044FC8(uint8_t*, recomp_context*); // pause panel: draw
void func_80046D00(uint8_t*, recomp_context*); // race texts: update
void func_80046D20(uint8_t*, recomp_context*); // race texts: begin drawing
void func_80046D40(uint8_t*, recomp_context*); // race texts: draw
void func_8004D020(uint8_t*, recomp_context*); // countdown: its sounds
void func_8004D120(uint8_t*, recomp_context*); // countdown: draw on the active scene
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

// USA func_8000A240(): runs while no graphics task reads the last frame's data.
// Repaints the lamps of the cars that were drawn, and starts the texture reads
// that the track's animations asked for.
extern "C" void func_8000A240(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    for (int32_t i = 0; i < int32_t(MEM_W(0, car_count)); ++i)
        if (MEM_W(drawn, wdc::car::object(i)) != 0) frame.call(func_8000D8F8, wdc::car::object(i));
    frame.call(func_80001F1C);
    frame.call(func_80044F60);
    frame.call(func_80046D00);
}

// USA func_8000A30C(): draws a frame of the race and submits it, then gives the
// voices to the sounds that the cars asked for while they were drawn. At a
// display's rate the picture shows the race between two samples.
extern "C" void func_8000A30C(uint8_t* rdram, recomp_context* ctx) {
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

    frame.call(func_80001D34, before_swap);
    frame.call(func_80011BB8);
    frame.call(func_8001F9CC);
    wdc::race_display::begin_drawing(rdram);
    frame.call(func_80024038);
    each_scene(func_80010A5C, func_8004D020);
    frame.call(func_80044FA8);
    frame.call(func_80046D20);
    frame.call(func_80024094);

    frame.call(func_80024D38);
    if (MEM_W(0, clear_frames) != 0) {
        frame.call(func_800245AC, 0, 0, width(), height());
        frame.call(func_8002430C, 0, 0, 0);
    }
    each_scene(func_80010ECC, func_8004D120);
    frame.call(func_80044FC8);
    frame.call(func_80046D40);
    if (MEM_W(0, fade) != 0) {
        frame.call(func_800245AC, 0, 0, width(), height());
        frame.call(func_80024364, 0, 0, width(), height(), color(0), color(1), color(2), int32_t(MEM_W(0, fade)));
        // A coloured fade also covers what no scene draws over again.
        if (color(0) != 0 || color(1) != 0 || color(2) != 0) frame.call(func_800241C0);
    }
    frame.call(func_80024FCC);
    wdc::race_display::finish_drawing(rdram, ctx);
    frame.call(func_80025350);
    frame.call(func_800214C8);
}

// USA func_8000BF40(f12 seconds): advances the track's animated textures.
extern "C" void func_8000BF40(uint8_t* rdram, recomp_context* ctx) {
    const float seconds = ctx->f12.fl;
    advance(rdram, Frame(rdram, ctx, 0x28), animated_textures, func_8002BDFC, seconds);
}

// USA func_8000BFC8(f12 seconds): moves the parts of the course objects.
extern "C" void func_8000BFC8(uint8_t* rdram, recomp_context* ctx) {
    const float seconds = ctx->f12.fl;
    advance(rdram, Frame(rdram, ctx, 0x28), course_objects, func_80025968, seconds);
}

// USA func_8000C050(f12 seconds): turns the track's colour cycles, palettes
// whose colours take each other's place.
extern "C" void func_8000C050(uint8_t* rdram, recomp_context* ctx) {
    const float seconds = ctx->f12.fl;
    advance(rdram, Frame(rdram, ctx, 0x28), color_cycles, func_8002BF30, seconds);
}
