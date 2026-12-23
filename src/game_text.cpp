#include "game_hud.h"
#include "guest_call.h"
#include "guest_memory.h"

extern "C" {
void func_8006C9C4(uint8_t*, recomp_context*); // sprite, red, green, blue
void func_8006C9FC(uint8_t*, recomp_context*); // sprite, u8 out[3]
void func_8006DA18(uint8_t*, recomp_context*); // sprite, x, y, mode, width, height
}

// USA func_80051028(text, x, y): places one text object. +8/+C are the s32
// clip width/height, +0x10 the u8 drop-shadow flag and +0x14 its sprite.
// func_80051114 (centred) and func_80051164 (right-aligned) forward here.
// Game thread; coordinates are signed logical picture pixels.
extern "C" void func_80051028(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4;
    const int32_t x = int32_t(ctx->r5);
    const int32_t y = wdc::hud::results_text_y(int32_t(ctx->r6));
    wdc_require_guest_range(text, 0x14, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0x30);
    const gpr sprite = ADD32(text, 0x14);
    const auto draw = [&](int32_t at_x, int32_t at_y) {
        frame.call(func_8006DA18, sprite, at_x, at_y, 1, MEM_W(0x8, text), MEM_W(0xC, text));
    };
    if (MEM_BU(0x10, text)) {
        const gpr color = frame.local(0x2C);
        frame.call(func_8006C9FC, sprite, color);
        frame.call(func_8006C9C4, sprite, 0, 0, 0);
        draw(x + 1, y + 1);
        frame.call(func_8006C9C4, sprite, MEM_BU(0, color), MEM_BU(1, color), MEM_BU(2, color));
    }
    draw(x, y);
}
