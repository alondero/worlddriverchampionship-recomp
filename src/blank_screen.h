#pragma once
#include "guest_call.h"

extern "C" {
void frame_begin_scene_list(uint8_t*, recomp_context*); // begins the command list
void frame_run_scene_list(uint8_t*, recomp_context*); // display list preamble
void frame_fill_picture(uint8_t*, recomp_context*); // red, green, blue: clear
void frame_set_scissor(uint8_t*, recomp_context*); // left, top, width, height: scissor
void frame_begin_list(uint8_t*, recomp_context*); // depth buffer setup
void frame_submit(uint8_t*, recomp_context*); // submit
}

namespace wdc::scene {
// Nonzero once the framebuffers of the last display mode are released.
inline constexpr gpr display_settled = wdc::guest::address(0x8007EDC0);

// Boot and scene changes show whole frames of one colour. `draw` adds to one
// before it is submitted. Game thread.
template <typename Draw>
void clear_screen(uint8_t* rdram, const wdc::guest::Frame& frame, int32_t red, int32_t green, int32_t blue, Draw draw) {
    frame.call(frame_begin_scene_list);
    frame.call(frame_run_scene_list);
    frame.call(frame_begin_list);
    const gpr size = MEM_W(0, wdc::guest::address(0x8007D75C)); // s32 width, height
    frame.call(frame_set_scissor, 0, 0, int32_t(MEM_W(0, size)), int32_t(MEM_W(4, size)));
    frame.call(frame_fill_picture, red, green, blue);
    draw();
    frame.call(frame_submit);
}
}
