#include "blank_screen.h"
#include "game_car.h"

extern "C" {
void func_800010A0(uint8_t*, recomp_context*); // display descriptor: select
void func_80001D70(uint8_t*, recomp_context*); // render callback: set
void func_800025D8(uint8_t*, recomp_context*); // waits for a video interrupt
void func_80003658(uint8_t*, recomp_context*); // pad, buttons: release them
void func_80004038(uint8_t*, recomp_context*); // recording: finish
void func_800040CC(uint8_t*, recomp_context*); // playback: finish
void func_80007FE4(uint8_t*, recomp_context*); // car: whether it finished
void func_8000A5A0(uint8_t*, recomp_context*); // pads: one simulation sample
void func_8000BA30(uint8_t*, recomp_context*); // pads: replay controls
void func_8000BF40(uint8_t*, recomp_context*); // f12 seconds: animate the track
void func_8000BFC8(uint8_t*, recomp_context*); // f12 seconds: animate textures
void func_8000C050(uint8_t*, recomp_context*); // f12 seconds: animate effects
void func_8000C2AC(uint8_t*, recomp_context*); // pads: whether the race is held
void func_8000C480(uint8_t*, recomp_context*); // whether the race is over
void func_8000F7F0(uint8_t*, recomp_context*); // each view: begin frame
void func_8000FC18(uint8_t*, recomp_context*); // view layout: apply
void func_80019E28(uint8_t*, recomp_context*); // out, value, bytes: fill
void func_8001F714(uint8_t*, recomp_context*); // positional sound update
void func_800216D0(uint8_t*, recomp_context*); // stops every sound
void func_800252D0(uint8_t*, recomp_context*); // waits for the graphics tasks
void func_8002C2D4(uint8_t*, recomp_context*); // pad ring: read a sample
void func_8002CA3C(uint8_t*, recomp_context*); // whether an input sample is waiting
void func_8002CD34(uint8_t*, recomp_context*); // stops rumble
void func_8004580C(uint8_t*, recomp_context*); // HUD update
void func_800461C8(uint8_t*, recomp_context*); // HUD: begin frame
void func_8004815C(uint8_t*, recomp_context*); // race information update
void func_80048508(uint8_t*, recomp_context*); // race information: begin frame
void func_8004912C(uint8_t*, recomp_context*); // publishes the results
void func_8004CCC4(uint8_t*, recomp_context*); // countdown and race clock
// Starts a fade out for a pending warp, on a copy of the context. src/game_warp.cpp.
void wdc_warp_race(uint8_t*, recomp_context*);
// Draws the race, at the display's rate when it can. src/game_render.cpp.
void wdc_render_race_draw(uint8_t*, recomp_context*);
}

// USA func_8000C560(): one race frame, called by the dispatcher through
// 8007D848 on the game thread. Runs the simulation once for each waiting input
// sample, draws, files the results when the race ends and leaves when the
// screen has faded out.
namespace {
using wdc::guest::address;
using wdc::guest::load_float;
using wdc::guest::store_float;

constexpr gpr pads = address(0x800B7400); // two pads of 0x7C bytes; +0x1F0 float32 seconds in this sample
constexpr gpr input_ready = address(0x8007FE14), samples = address(0x8007E530);
constexpr gpr held = address(0x8007D794);        // nonzero: the simulation is frozen
constexpr gpr recording = address(0x8007DF94);   // 0 none, 1 recording, 2 playing back
constexpr gpr recorder = address(0x8007DFA8), ghost = address(0x8007E028);
constexpr gpr race_mode = address(0x800923E4);
constexpr gpr fading = address(0x8007DF44), fade = address(0x8007DF48), fade_step = address(0x8007DF4C);
constexpr gpr fade_color = address(0x8007DF50);  // s32 red, green, blue
constexpr gpr next_callback = address(0x8007E0A8), brightness = address(0x8007E0AC);
constexpr gpr music_volume = address(0x8009297C), sound_volume = address(0x800927A4);
constexpr gpr volume_settings = address(0x80099970); // s32 sound, s32 music
constexpr gpr next_display = address(0x8007D758);
constexpr gpr results_page = address(0x80092CB0), results_ready = address(0x8007DF88);
constexpr gpr car_count = address(0x80080D90), laps = address(0x8007DDF4), track = address(0x800821B0);
constexpr gpr slow_speed = address(0x8009A48C), slow_speed_minimum = address(0x8009A490);
constexpr uint32_t standings = 0x8007DDB0;       // car pointers in finishing order
constexpr uint32_t results = 0x8007E0B0, result_bytes = 0x8C;
constexpr uint32_t finishing_cars = 0x8007E510;  // s32 car index per place
constexpr uint32_t output_ring = 0x803F0400;

// Car record fields.
constexpr int speed = 0x3A4, best_lap = 0x3DC, distance = 0xA28, lap_times = 0xA44, penalty = 0xABC, race_time = 0xAC0;

int32_t get(uint8_t* rdram, gpr global) { return MEM_W(0, global); }
void with_seconds(recomp_context* ctx, const wdc::guest::Frame& frame, recomp_func_t* function, float seconds) {
    ctx->f12.fl = seconds;
    frame.call(function);
}

// Runs the simulation for the input since the last frame. Returns its seconds.
float simulate(uint8_t* rdram, const wdc::guest::Frame& frame) {
    float elapsed = 0.0f;
    while (frame.call(func_8002CA3C) != 0) {
        frame.call(func_8002C2D4, pads);
        if (get(rdram, fading) != 0)
            for (int pad = 0; pad < 2; ++pad) frame.call(func_80003658, ADD32(pads, pad * 0x7C), 0xC030);
        const bool paused = get(rdram, held) == 0 && frame.call(func_8000C2AC, pads) != 0;
        const auto running = [&] { return get(rdram, held) == 0 && !paused; };
        frame.call(func_8000FC18);
        if (get(rdram, held) == 0 && get(rdram, recording) == 2) frame.call(func_8000BA30, pads);
        if (running()) frame.call(func_8004CCC4);
        frame.call(func_8004580C);
        frame.call(func_8004815C);
        if (running()) {
            MEM_W(0, samples) = get(rdram, samples) + 1;
            frame.call(func_8000A5A0, pads);
            elapsed += load_float(rdram, pads, 0x1F0);
        }
        const int32_t level = int32_t(uint32_t(get(rdram, fade)) + uint32_t(get(rdram, fade_step)));
        MEM_W(0, fade) = level >= 0x100 ? 0xFF : level < 0 ? 0 : level;
    }
    return elapsed;
}

// Fades sound over the first quarter of the screen's fade.
void fade_out(uint8_t* rdram) {
    const int32_t level = get(rdram, fade), left = level < 63 ? 63 - level : 0;
    const auto faded = [&](int32_t setting) { return int32_t(uint32_t(setting) * 7 * uint32_t(left)) >> 6; };
    MEM_W(0, music_volume) = faded(MEM_W(4, volume_settings));
    MEM_W(0, sound_volume) = faded(MEM_W(0, volume_settings));
    if (0xFF - level < get(rdram, brightness)) MEM_W(0, brightness) = 0xFF - level;
}

// A result for every car: finishers' times, and an estimate for the rest from
// the distance left at the fastest of their speeds.
void file_results(uint8_t* rdram, const wdc::guest::Frame& frame) {
    if (get(rdram, recording) == 1) frame.call(func_80004038, recorder);
    const auto finished = [&](gpr car) { return frame.call(func_80007FE4, car) != 0; };
    float pace = 0.0f;
    for (int i = 0; i < get(rdram, car_count); ++i) {
        const gpr car = wdc::car::object(i);
        if (!finished(car) && pace < load_float(rdram, car, speed)) pace = load_float(rdram, car, speed);
    }
    if (pace < load_float(rdram, slow_speed)) pace = load_float(rdram, slow_speed_minimum);
    const float race_length = load_float(rdram, MEM_W(0, track), 0x60) * float(get(rdram, laps));

    for (int i = 0; i < get(rdram, car_count); ++i) {
        const gpr car = wdc::car::object(i), result = address(results + uint32_t(i) * result_bytes);
        if (finished(car)) {
            MEM_W(0x78, result) = MEM_W(race_time, car);
            MEM_W(0x7C, result) = MEM_W(penalty, car);
            for (int lap = 0; lap < get(rdram, laps); ++lap) MEM_W(lap * 4, result) = MEM_W(lap_times + lap * 4, car);
            MEM_W(0x88, result) = MEM_W(best_lap, car);
            const float seconds = load_float(rdram, car, race_time);
            store_float(rdram, result, 0x84, race_length / (seconds == 0.0f ? 1.0f : seconds));
        } else if (race_length < load_float(rdram, car, distance)) {
            MEM_W(0x78, result) = MEM_W(race_time, car);
        } else {
            store_float(rdram, result, 0x78,
                (race_length - load_float(rdram, car, distance)) / pace + load_float(rdram, car, race_time));
        }
        const int32_t place = int32_t(uint32_t(MEM_W(0, address(standings + uint32_t(i) * 4))) - wdc::car::cars) /
            int32_t(wdc::car::car_bytes);
        MEM_W(0, address(finishing_cars + uint32_t(i) * 4)) = place;
        MEM_W(0x80, address(results + uint32_t(place) * result_bytes)) = i;
    }
    frame.call(func_8004912C);
    MEM_W(0, results_ready) = 1;
}

// The screen is covered: end the recordings, silence everything, wait for the
// graphics and hand over to the next scene.
void leave(uint8_t* rdram, const wdc::guest::Frame& frame) {
    if (get(rdram, recording) == 1) frame.call(func_80004038, recorder);
    else if (get(rdram, recording) == 2) frame.call(func_800040CC, recorder);
    if (get(rdram, race_mode) == 5) frame.call(func_800040CC, ghost);
    MEM_W(0, music_volume) = 0;
    MEM_W(0, sound_volume) = 0;
    frame.call(func_800216D0);
    // At least three frames, so every framebuffer holds the fade's colour.
    for (int shown = 0;; ++shown) {
        wdc::scene::clear_screen(rdram, frame, MEM_W(0, fade_color), MEM_W(4, fade_color), MEM_W(8, fade_color), [] {});
        if (shown >= 2 && get(rdram, wdc::scene::display_settled) == 1) break;
    }
    frame.call(func_800252D0);
    frame.call(func_80019E28, address(output_ring), 0, 0x4000);
    frame.call(func_8002CD34);
    frame.call(func_80001D70, get(rdram, next_callback));
}
}

extern "C" void func_8000C560(uint8_t* rdram, recomp_context* ctx) {
    wdc_warp_race(rdram, ctx);
    const wdc::guest::Frame frame(rdram, ctx, 0x40);
    frame.call(func_8000F7F0);
    frame.call(func_800461C8);
    frame.call(func_80048508);
    while (get(rdram, input_ready) == 0) frame.call(func_800025D8);
    if (const float elapsed = simulate(rdram, frame); elapsed != 0.0f) {
        with_seconds(ctx, frame, func_8000BF40, elapsed);
        with_seconds(ctx, frame, func_8000BFC8, elapsed);
        with_seconds(ctx, frame, func_8000C050, elapsed);
    }
    frame.call(func_800010A0, get(rdram, next_display));
    if (get(rdram, fading) != 0) fade_out(rdram);
    frame.call(wdc_render_race_draw);
    frame.call(func_8001F714);
    if (get(rdram, results_page) == 0 && frame.call(func_8000C480) != 0) file_results(rdram, frame);
    if (get(rdram, fading) != 0 && get(rdram, fade) == 0xFF) leave(rdram, frame);
}
