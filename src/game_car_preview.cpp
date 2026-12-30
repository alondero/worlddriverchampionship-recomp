#include "game_car.h"
#include "guest_memory.h"
#include "guest_globals.h"
#include "guest_layouts.h"

extern "C" {
void wdc_wait_for_preview_reload(); // src/boss_rsp.cpp
void profiler_start_span(uint8_t*, recomp_context*); // profiler: track, red, green, blue, label
void profiler_open_span_color(uint8_t*, recomp_context*); // profiler: save the track's state
void profiler_return_to_color(uint8_t*, recomp_context*); // profiler: restore it
void car_load_by_model_number(uint8_t*, recomp_context*); // car, model, palette, slot -> loaded
void career_car_paint(uint8_t*, recomp_context*); // car record -> palette
void career_car_model(uint8_t*, recomp_context*); // car record -> model
}

namespace {
using layout::Car;

// The car behind the menus; src/game_menu_preview.cpp has all of it.
struct Preview {
    static constexpr int slot = 0x14C;       // number of the car object that shows it
    static constexpr int car = 0x174;        // u32, career record of the car to show
    static constexpr int load = 0x1E0;       // u8, `car` still has to be loaded
    static constexpr int bytes = 0x1E4;
};
}

// car_preview_load(preview): loads the selected car into the preview's slot.
// Menu thread. The load overwrites texture lists a running BOSS task may still
// read, so it waits for that task first; see "Quick Race car preview reload" in
// docs/reference/runtime.md.
extern "C" void car_preview_load(uint8_t* rdram, recomp_context* ctx) {
    wdc_wait_for_preview_reload();
    const gpr menu_preview = ctx->r4;
    wdc_require_guest_range(menu_preview, Preview::bytes, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0x30);
    const auto shown = [&] { return wdc::car::object(MEM_W(Preview::slot, menu_preview)); };

    const gpr selected_model = frame.call(career_car_model, MEM_W(Preview::car, menu_preview));
    MEM_W(Car::menu_model, shown()) = int32_t(selected_model);
    const gpr profile = frame.call(profiler_open_span_color, 2);
    frame.call(profiler_start_span, 2, 0, 0, 0xFF, globals::car_preview_label);
    const gpr palette = frame.call(career_car_paint, MEM_W(Preview::car, menu_preview));
    const gpr car = shown();
    const bool loaded = frame.call(car_load_by_model_number, car, MEM_W(Car::menu_model, car), palette, 1) != 0;
    frame.call(profiler_return_to_color, 2, profile);
    if (loaded) {
        MEM_B(Preview::load, menu_preview) = 0;
        MEM_W(Car::menu_model, shown()) = -1;
    }
}
