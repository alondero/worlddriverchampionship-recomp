#pragma once
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"

extern "C" {
void frame_begin_scene_list(uint8_t*, recomp_context*); // begins the command list
void frame_run_scene_list(uint8_t*, recomp_context*); // display list preamble
void frame_fill_picture(uint8_t*, recomp_context*); // red, green, blue: clear
void frame_set_scissor(uint8_t*, recomp_context*); // left, top, width, height: scissor
void frame_begin_list(uint8_t*, recomp_context*); // depth buffer setup
void frame_submit(uint8_t*, recomp_context*); // submit
}

namespace wdc::scene {

// Boot and scene changes show whole frames of one colour. `draw` adds to one
// before it is submitted. Game thread.
template <typename Draw>
void clear_screen(uint8_t* rdram, const wdc::guest::Frame& frame, int32_t red, int32_t green, int32_t blue, Draw draw) {
    frame.call(frame_begin_scene_list);
    frame.call(frame_run_scene_list);
    frame.call(frame_begin_list);
    const gpr size = globals::display(rdram);
    frame.call(frame_set_scissor, 0, 0, int32_t(MEM_W(layout::Display::width, size)), int32_t(MEM_W(layout::Display::height, size)));
    frame.call(frame_fill_picture, red, green, blue);
    draw();
    frame.call(frame_submit);
}
}
