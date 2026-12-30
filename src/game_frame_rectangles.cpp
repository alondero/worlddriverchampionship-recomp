#include "game_frame_list.h"
#include "guest_memory.h"

extern "C" void frame_fill_rectangle(uint8_t*, recomp_context*); // left, top, width, height, red, green, blue: fill

// Rectangles drawn straight into the picture: clears, fades, the scissor and
// the edges of a view. Coordinates are pixels of the picture, colors 0 to
// 255. Game thread.
namespace {
using namespace wdc::frame_list;
using wdc::guest::address;
using wdc::guest::Frame;

constexpr gpr display = address(0x8007D75C);          // descriptor of the picture: s32 width, height
constexpr gpr frame_dither = address(0x8007D784);     // u32, the color dither to go back to
constexpr gpr latest_scissor = address(0x8007EDC4);   // u32, its list; no reader known

int32_t picture_width(uint8_t* rdram) { return MEM_W(0, MEM_W(0, display)); }
int32_t picture_height(uint8_t* rdram) { return MEM_W(4, MEM_W(0, display)); }

// Combiner and blender settings.
constexpr uint32_t only_primitive = 0xFFFDF6FB, only_one = 0xFFFF7DBE; // color and alpha
constexpr uint32_t undithered = set_other_modes | 0x082CC0;            // one cycle
constexpr uint32_t translucent = 0x00504344;                           // G_RM_CLD_SURF
constexpr uint32_t times_coverage = 0x0F054044;                        // the new color times the picture's coverage
constexpr uint32_t full_coverage = 0x55004240; // the picture's color by the fog alpha, and full coverage

// The word above the caller's frame that holds argument `index`, from 4 on.
int32_t stack_argument(uint8_t* rdram, const recomp_context* ctx, int index) { return MEM_W(index * 4, ctx->r29); }
}

// frame_fill_rectangle(left, top, width, height, red, green, blue): fills a
// rectangle with an opaque color. Fill mode stores the right and bottom edges too.
extern "C" void frame_fill_rectangle(uint8_t* rdram, recomp_context* ctx) {
    const int32_t left = ctx->r4, top = ctx->r5, width = ctx->r6, height = ctx->r7;
    const int32_t red = stack_argument(rdram, ctx, 4), green = stack_argument(rdram, ctx, 5), blue = stack_argument(rdram, ctx, 6);
    const Frame frame(rdram, ctx, 0x18);
    List list = begin(rdram, frame, 8);
    // Two RGBA5551 pixels.
    const uint32_t pixel = ((red << 8 & 0xF800) | (green << 3 & 0x7C0) | (blue >> 2 & 0x3E) | 1) & 0xFFFF;
    list(pipe_sync);
    list(cycle_type, fill_cycle);
    list(fill_color, pixel << 16 | pixel);
    list.rectangle(left, top, left + width - 1, top + height - 1);
    list(pipe_sync);
    list(cycle_type, one_cycle);
    list(end_list);
}

// frame_fill_picture(red, green, blue): fills the picture.
extern "C" void frame_fill_picture(uint8_t* rdram, recomp_context* ctx) {
    const int32_t red = ctx->r4, green = ctx->r5, blue = ctx->r6;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(frame_fill_rectangle, 0, 0, picture_width(rdram), picture_height(rdram), red, green, blue);
}

// frame_blend_rectangle(left, top, width, height, red, green, blue, alpha): blends a
// color over a rectangle.
extern "C" void frame_blend_rectangle(uint8_t* rdram, recomp_context* ctx) {
    const int32_t left = ctx->r4, top = ctx->r5, width = ctx->r6, height = ctx->r7;
    uint32_t color = 0;
    for (int channel = 0; channel < 4; ++channel) color = color << 8 | (uint32_t(stack_argument(rdram, ctx, 4 + channel)) & 0xFF);
    const Frame frame(rdram, ctx, 0x18);
    List list = begin(rdram, frame, 10);
    list(pipe_sync);
    list(state_changes, 0xFFFFFFFF);
    list(undithered, translucent);
    list(set_combine | 0xFFFFFF, only_primitive);
    list(primitive_color | 0x1700, color);
    list.rectangle(left, top, left + width, top + height);
    list(pipe_sync);
    list(color_dither, MEM_W(0, frame_dither));
    list(end_list);
}

// frame_show_coverage(): shows the coverage of each pixel as grey. The cheat that
// clears the scene draws it, so what stays visible is where polygons end.
extern "C" void frame_show_coverage(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    List list = begin(rdram, frame, 6);
    list(pipe_sync);
    list(state_changes, 0xFFFFFFFF);
    list(undithered, times_coverage);
    list(set_combine | 0xFFFFFF, only_one);
    list.rectangle(0, 0, picture_width(rdram), picture_height(rdram));
    list(end_list);
}

// frame_set_scissor(left, top, width, height): limits what is drawn next to a
// rectangle. A negative width or height counts as 0.
extern "C" void frame_set_scissor(uint8_t* rdram, recomp_context* ctx) {
    const int32_t left = ctx->r4, top = ctx->r5;
    const int32_t width = int32_t(ctx->r6) < 0 ? 0 : int32_t(ctx->r6), height = int32_t(ctx->r7) < 0 ? 0 : int32_t(ctx->r7);
    const Frame frame(rdram, ctx, 0x18);
    List list = begin(rdram, frame, 3);
    MEM_W(0, latest_scissor) = int32_t(list.at);
    const auto quarters = [](int32_t pixels) { return uint32_t(TRUNC_W_S(float(pixels) * 4.0f)) & 0xFFF; };
    list(pipe_sync);
    list(set_scissor | quarters(left) << 12 | quarters(top), quarters(left + width) << 12 | quarters(top + height));
    list(end_list);
}

// frame_keep_view_edges_sharp(left, top, width, height): gives the pixels along the inside
// of a view's edges full coverage and all but leaves their color, so that the
// VI does not smooth the view into what is beside it. The lines are one pixel
// wide. An edge on the picture's own border gets none.
extern "C" void frame_keep_view_edges_sharp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t left = ctx->r4, top = ctx->r5;
    const int32_t right = int32_t(ADD32(ctx->r4, ctx->r6)), bottom = int32_t(ADD32(ctx->r5, ctx->r7));
    const Frame frame(rdram, ctx, 0x20);
    List list = begin(rdram, frame, 10);
    list(pipe_sync);
    list(render_mode, full_coverage);
    list(cycle_type, one_cycle);
    list(fog_color, 0x000000FF);
    if (top != 0) list.rectangle(left, top, right, top + 1);
    if (bottom < picture_height(rdram) - 1) list.rectangle(left, bottom - 1, right, bottom);
    if (left != 0) list.rectangle(left, top, left + 1, bottom);
    if (right < picture_width(rdram) - 1) list.rectangle(right - 1, top, right, bottom);
    list(end_list);
}
