#include "game_car.h"
#include "guest_memory.h"

extern "C" {
void wdc_wait_for_preview_reload(); // src/boss_rsp.cpp
void func_8002AC60(uint8_t*, recomp_context*); // profiler: track, red, green, blue, label
void func_8002AD30(uint8_t*, recomp_context*); // profiler: save the track's state
void func_8002AD88(uint8_t*, recomp_context*); // profiler: restore it
void func_80031640(uint8_t*, recomp_context*); // car, model, palette, slot -> loaded
void func_800563D8(uint8_t*, recomp_context*); // car record -> palette
void func_800563F0(uint8_t*, recomp_context*); // car record -> model
}

// USA func_8005C198(menu): loads the selected car into the menu's preview
// slot. +0x14C is the s32 car slot, +0x174 the selected car record and +0x1E0
// the u8 preview-valid flag. Menu thread. The load overwrites texture lists a
// running BOSS task may still read, so it waits for that task first; see
// "Quick Race car preview reload" in docs/reference/runtime.md.
extern "C" void func_8005C198(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr label = wdc::guest::address(0x8009F91C);
    constexpr int model = 0xC;
    wdc_wait_for_preview_reload();
    const gpr menu = ctx->r4;
    wdc_require_guest_range(menu, 0x1E4, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0x30);
    const auto preview = [&] { return wdc::car::object(MEM_W(0x14C, menu)); };

    const gpr selected_model = frame.call(func_800563F0, MEM_W(0x174, menu));
    MEM_W(model, preview()) = int32_t(selected_model);
    const gpr profile = frame.call(func_8002AD30, 2);
    frame.call(func_8002AC60, 2, 0, 0, 0xFF, label);
    const gpr palette = frame.call(func_800563D8, MEM_W(0x174, menu));
    const gpr car = preview();
    const bool loaded = frame.call(func_80031640, car, MEM_W(model, car), palette, 1) != 0;
    frame.call(func_8002AD88, 2, profile);
    if (loaded) {
        MEM_B(0x1E0, menu) = 0;
        MEM_W(model, preview()) = -1;
    }
}
