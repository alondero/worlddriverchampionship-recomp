#include "game_text.h"
#include "guest_call.h"
#include "guest_memory.h"

extern "C" {
void image_set_color(uint8_t*, recomp_context*); // sprite, red, green, blue
void image_get_color(uint8_t*, recomp_context*); // sprite, u8 out[3]
void image_draw_in_tiles(uint8_t*, recomp_context*); // sprite, x, y, mode, width, height
}

using wdc::text::Rgb, wdc::text::Text;

// text_draw(text, x, y): places one text object, first its drop shadow.
// text_draw_centered (centred) and text_draw_right_aligned (right-aligned) forward here.
// Game thread; coordinates are signed logical picture pixels.
extern "C" void text_draw(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4;
    const int32_t x = int32_t(ctx->r5);
    const int32_t y = int32_t(ctx->r6);
    wdc_require_guest_range(text, Text::sprite, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0x30);
    const gpr sprite = ADD32(text, Text::sprite);
    const auto draw = [&](int32_t at_x, int32_t at_y) {
        frame.call(image_draw_in_tiles, sprite, at_x, at_y, 1, MEM_W(Text::width, text), MEM_W(Text::height, text));
    };
    if (MEM_BU(Text::shadowed, text)) {
        const gpr color = frame.local(0x2C);
        frame.call(image_get_color, sprite, color);
        frame.call(image_set_color, sprite, 0, 0, 0);
        draw(x + 1, y + 1);
        frame.call(image_set_color, sprite, MEM_BU(Rgb::red, color), MEM_BU(Rgb::green, color), MEM_BU(Rgb::blue, color));
    }
    draw(x, y);
}
