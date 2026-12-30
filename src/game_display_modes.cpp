#include "guest_call.h"

#include <initializer_list>

extern "C" {
void display_select_descriptor(uint8_t*, recomp_context*); // display descriptor: select
void display_descriptor_is_selected(uint8_t*, recomp_context*); // display descriptor: whether it is selected
void display_select_mode(uint8_t*, recomp_context*); // display mode: set
void memory_copy(uint8_t*, recomp_context*); // out, source, bytes: copy
void frame_begin_scene_list(uint8_t*, recomp_context*); // begins the command list
void frame_run_scene_list(uint8_t*, recomp_context*); // display list preamble
void frame_begin_list(uint8_t*, recomp_context*); // depth buffer setup
void frame_submit(uint8_t*, recomp_context*); // submit
void heap_reserve_frame_buffers(uint8_t*, recomp_context*); // width, height, bytes per pixel, pictures: keeps them off the heap; its start
void heap_free_all(uint8_t*, recomp_context*); // empties the heap
void osViBlack_recomp(uint8_t*, recomp_context*);
}

// The nine display modes, and which one is asked for, drawn and shown. A
// descriptor ends in the OSViMode that framebuffer_swap (src/game_swap.cpp) hands
// to the VI. Game thread; fixed USA addresses.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;

constexpr uint32_t descriptors = 0x800AAE38, descriptor_bytes = 0x74;
constexpr int width = 0x00, height = 0x04;           // s32, the picture in pixels
constexpr int full_width = 0x08, full_height = 0x0C; // s32, the screen in such pixels; a letterboxed picture is lower
constexpr int line_pixels = 0x10;                    // s32, from one line to the next in RAM
constexpr int pixel_aspect = 0x14, picture_aspect = 0x18; // float32, width / height
constexpr int shape = 0x1C;                          // bits below
constexpr int doubled_axes = 0x20;                   // s32, axes of the full screen past 320x240; no reader known
constexpr int vi_mode = 0x24, vi_mode_bytes = 0x50;  // OSViMode
constexpr int wide_pixels = 1, narrow_pixels = 2, adapted_vi = 4; // shape

// OSViMode: the common registers, then those of two fields.
constexpr int vi_width = 0x08, vi_x_scale = 0x20, vi_field = 0x28, vi_field_bytes = 0x14;
constexpr int vi_origin = 0x00, vi_y_scale = 0x04, vi_v_start = 0x08; // in a field

// libultra's modes for 16-bit pictures with antialiasing.
constexpr uint32_t ntsc_low = 0x80099C70, ntsc_high = 0x80099CC0; // osViModeNtscLan1 and Haf1
constexpr uint32_t mpal_low = 0x80099D10, mpal_high = 0x80099D60; // osViModeMpalLan1 and Haf1
constexpr gpr television = address(0x80000300);                   // osTvType: 0 PAL, 1 NTSC, 2 MPAL
constexpr float tv = 4.0f / 3.0f;

constexpr gpr frame_buffers = address(0x8007D748), shown_buffer = address(0x8007D74C);
constexpr gpr draw_buffer = address(0x8007D750), next_draw_buffer = address(0x8007D754);
constexpr gpr requested = address(0x8007D758);  // descriptor the next frame selects
constexpr gpr drawn = address(0x8007D75C), queued = address(0x8007D760), shown = address(0x8007D764);
constexpr gpr screen_blanked = address(0x8007D84C);
constexpr gpr clear_frames = address(0x8007EDBC); // frames that still clear the whole picture

gpr descriptor(gpr mode) { return address(descriptors + uint32_t(mode) * descriptor_bytes); }

struct Modes {
    uint8_t* rdram;
    const Frame& frame;

    static gpr vi(int mode) { return ADD32(descriptor(mode), vi_mode); }
    static gpr field(int mode, int number) { return ADD32(vi(mode), vi_field + number * vi_field_bytes); }
    void copy_vi(int mode, gpr from) const { frame.call(memory_copy, vi(mode), from, vi_mode_bytes); }
    void copy_template(int mode, uint32_t ntsc, uint32_t mpal) const {
        copy_vi(mode, address(MEM_W(0, television) == 2 ? mpal : ntsc));
    }
    // Bytes from one line to the next, by field.
    void set_origins(int mode, int first, int second) const {
        MEM_W(vi_origin, field(mode, 0)) = first;
        MEM_W(vi_origin, field(mode, 1)) = second;
    }
    // Shows fewer lines: `top` and `bottom` count half lines.
    void letterbox(int mode, int number, int top, int bottom) const {
        MEM_W(vi_v_start, field(mode, number)) = MEM_W(vi_v_start, field(mode, number)) + (top << 16) - bottom;
    }
    void describe(int mode, int wide, int tall, int full_tall, float pixel, float picture, int bits, int doubled) const {
        const gpr out = descriptor(mode);
        MEM_W(width, out) = wide;
        MEM_W(line_pixels, out) = wide;
        MEM_W(height, out) = tall;
        MEM_W(full_width, out) = wide;
        MEM_W(full_height, out) = full_tall;
        wdc::guest::store_float(rdram, out, pixel_aspect, pixel);
        wdc::guest::store_float(rdram, out, picture_aspect, picture);
        MEM_W(shape, out) = bits;
        MEM_W(doubled_axes, out) = doubled;
    }
};

void reserve_buffers(uint8_t* rdram, const Frame& frame) {
    const gpr mode = MEM_W(0, drawn);
    frame.call(heap_reserve_frame_buffers, int32_t(MEM_W(width, mode)), int32_t(MEM_W(height, mode)), 2, 2);
}
}

// display_descriptor_address(mode): the address of its descriptor. Mode 0 to 8.
extern "C" void display_descriptor_address(uint8_t*, recomp_context* ctx) {
    ctx->r2 = descriptor(ctx->r4);
}

// display_describe_modes(): describes every mode, selects mode 0 and gives it two
// 16-bit framebuffers at the start of the heap. Runs once, on the boot thread.
// A PAL console gets the NTSC timing. The game keeps modes 1, 3, 5, 6 and 8 in use.
extern "C" void display_describe_modes(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const Modes modes{rdram, frame};

    modes.copy_template(0, ntsc_low, mpal_low);
    modes.describe(0, 320, 240, 240, 1.0f, tv, 0, 0);

    // Its second field starts a line later.
    modes.copy_template(1, ntsc_low, mpal_low);
    MEM_W(vi_v_start, modes.field(1, 1)) = MEM_W(vi_v_start, modes.field(1, 0)) + (2 << 16);
    modes.describe(1, 320, 240, 240, 1.0f, tv, 0, 0);

    modes.copy_template(5, ntsc_high, mpal_high);
    modes.describe(5, 640, 480, 480, 1.0f, tv, 0, 2);

    modes.copy_vi(4, modes.vi(1));
    MEM_W(vi_width, modes.vi(4)) = 640;
    MEM_W(vi_x_scale, modes.vi(4)) = 0x400;
    modes.set_origins(4, 640 * 2, 640 * 2);
    modes.describe(4, 640, 240, 240, 0.5f, tv, adapted_vi | narrow_pixels, 1);

    modes.copy_vi(3, modes.vi(5));
    MEM_W(vi_width, modes.vi(3)) = 320;
    MEM_W(vi_x_scale, modes.vi(3)) = 0x200;
    modes.set_origins(3, 320 * 2, 320 * 4);
    modes.describe(3, 320, 480, 480, 2.0f, tv, adapted_vi | wide_pixels, 1);

    modes.copy_vi(2, modes.vi(5));
    MEM_W(vi_width, modes.vi(2)) = 256;
    MEM_W(vi_x_scale, modes.vi(2)) = 0x199;
    modes.set_origins(2, 256 * 2, 256 * 4);
    for (int number : {0, 1}) MEM_W(vi_y_scale, modes.field(2, number)) = 0x666;
    modes.describe(2, 256, 384, 384, 1.0f, tv, adapted_vi | wide_pixels, 1);

    // The letterboxed modes: half of the full height.
    modes.copy_vi(6, modes.vi(3));
    for (int number : {0, 1}) modes.letterbox(6, number, 0x77, 0x75);
    modes.describe(6, 320, 240, 480, 2.0f, 2 * tv, adapted_vi | wide_pixels, 1);

    modes.copy_vi(8, modes.vi(5));
    for (int number : {0, 1}) modes.letterbox(8, number, 0x77, 0x75);
    // Here the ROM also moves mode 6, not 8, two pixels sideways.
    MEM_W(vi_x_scale, modes.vi(6)) = MEM_W(vi_x_scale, modes.vi(6)) + 0x08000000;
    modes.describe(8, 640, 240, 480, 1.0f, 2 * tv, adapted_vi, 2);

    modes.copy_vi(7, modes.vi(4));
    modes.letterbox(7, 0, 0x76, 0x7A);
    modes.letterbox(7, 1, 0x77, 0x78);
    modes.describe(7, 640, 120, 240, 0.5f, 2 * tv, adapted_vi | narrow_pixels, 1);

    for (gpr current : {drawn, queued, shown}) MEM_W(0, current) = descriptor(0);
    frame.call(heap_free_all);
    reserve_buffers(rdram, frame);
    MEM_W(0, frame_buffers) = ctx->r2;
    MEM_W(0, next_draw_buffer) = MEM_W(0, frame_buffers);
    const gpr mode = MEM_W(0, queued);
    MEM_W(0, draw_buffer) = MEM_W(line_pixels, mode) * MEM_W(height, mode) * 2 + MEM_W(0, frame_buffers);
    MEM_W(0, shown_buffer) = MEM_W(0, frame_buffers);
}

// display_select_descriptor(descriptor): draws in this mode from now on. The VI follows at
// the second swap, when the pictures drawn before it have been shown.
extern "C" void display_select_descriptor(uint8_t* rdram, recomp_context* ctx) {
    const int32_t wanted = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0, drawn) == wanted) return;
    MEM_W(0, drawn) = wanted;
    reserve_buffers(rdram, frame);
    MEM_W(0, clear_frames) = 2;
}

// display_select_mode(mode): the same by number.
extern "C" void display_select_mode(uint8_t* rdram, recomp_context* ctx) {
    const gpr mode = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(display_select_descriptor, descriptor(mode));
}

// display_descriptor_is_selected(descriptor): whether pictures are drawn in this mode.
extern "C" void display_descriptor_is_selected(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(0, drawn) == int32_t(ctx->r4);
}

// display_mode_is_selected(mode): the same by number. Nothing calls it.
extern "C" void display_mode_is_selected(uint8_t* rdram, recomp_context* ctx) {
    const gpr mode = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = frame.call(display_descriptor_is_selected, descriptor(mode));
}

// display_change_mode_and_wait(mode): changes the mode and submits frames that draw
// nothing until the VI shows it.
extern "C" void display_change_mode_and_wait(uint8_t* rdram, recomp_context* ctx) {
    const gpr mode = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(display_select_mode, mode);
    MEM_W(0, queued) = MEM_W(0, drawn);
    while (MEM_W(0, shown) != MEM_W(0, queued)) {
        frame.call(frame_begin_scene_list);
        frame.call(frame_run_scene_list);
        frame.call(frame_begin_list);
        frame.call(frame_submit);
    }
}

// display_request_mode(mode): asks the frame loop to select it.
extern "C" void display_request_mode(uint8_t* rdram, recomp_context* ctx) {
    const int32_t wanted = descriptor(ctx->r4);
    if (MEM_W(0, requested) == wanted) return;
    MEM_W(0, requested) = wanted;
    MEM_W(0, clear_frames) = 2;
}

// display_blank(): blanks the screen.
extern "C" void display_blank(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(osViBlack_recomp, 1);
    MEM_W(0, screen_blanked) = 1;
}

// display_unblank(): shows the picture again.
extern "C" void display_unblank(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(osViBlack_recomp, 0);
    MEM_W(0, screen_blanked) = 0;
}
