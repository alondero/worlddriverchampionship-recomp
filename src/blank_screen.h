#pragma once
#include "guest_call.h"

extern "C" {
void func_80024038(uint8_t*, recomp_context*); // begins the command list
void func_80024094(uint8_t*, recomp_context*); // display list preamble
void func_8002430C(uint8_t*, recomp_context*); // red, green, blue: clear
void func_800245AC(uint8_t*, recomp_context*); // left, top, width, height: scissor
void func_80024D38(uint8_t*, recomp_context*); // depth buffer setup
void func_80024FCC(uint8_t*, recomp_context*); // submit
}

namespace wdc::scene {
// Nonzero once the framebuffers of the last display mode are released.
inline constexpr gpr display_settled = wdc::guest::address(0x8007EDC0);

// Boot and scene changes show whole frames of one colour. `draw` adds to one
// before it is submitted. Game thread.
template <typename Draw>
void clear_screen(uint8_t* rdram, const wdc::guest::Frame& frame, int32_t red, int32_t green, int32_t blue, Draw draw) {
    frame.call(func_80024038);
    frame.call(func_80024094);
    frame.call(func_80024D38);
    const gpr size = MEM_W(0, wdc::guest::address(0x8007D75C)); // s32 width, height
    frame.call(func_800245AC, 0, 0, int32_t(MEM_W(0, size)), int32_t(MEM_W(4, size)));
    frame.call(func_8002430C, red, green, blue);
    draw();
    frame.call(func_80024FCC);
}
}
