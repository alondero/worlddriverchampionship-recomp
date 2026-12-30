#pragma once
#include "game_hud.h"
#include "guest_memory.h"
#include "recomp.h"
#include "guest_globals.h"
#include "guest_layouts.h"

namespace wdc::hud {
// The lines of a drawer that the game laid out for its H-RES picture, 240 lines
// in a buffer of 480. While the s32 flag high_resolution is set, the 2D images
// (src/game_image.cpp) count y in half the picture's lines and double their rows,
// because a console shows that picture at half height. The port fills the window
// with it (see native_layout), so there these texts keep a normal picture's
// height, around the centre line that the game placed them around:
//     centre + (2 * y - centre) / 2 = y + height / 4.
//
// Holds the flag at 0 for its lifetime and puts it back, because the flag also
// tells the pause menu which resolution is on. Without native_layout, or with
// the flag clear, it changes nothing. Game thread, around synchronous drawing;
// native_layout has checked the descriptor. Remove when this port presents H-RES
// as the console does.
class CentredLines {
public:
    explicit CentredLines(uint8_t* rdram) : rdram(rdram) {
        if (!native_layout(rdram)) return;
        flag = AT_W(doubled);
        if (flag == 0) return;
        down = int32_t(MEM_W(layout::Display::height, AT_W(descriptor))) >> 2;
        AT_W(doubled) = 0;
    }
    ~CentredLines() {
        if (flag != 0) AT_W(doubled) = flag;
    }
    CentredLines(const CentredLines&) = delete;
    CentredLines& operator=(const CentredLines&) = delete;

    int32_t operator()(int32_t y) const { return y + down; }

private:
    static constexpr gpr doubled = int32_t(globals::high_resolution.address), descriptor = int32_t(globals::display.address);
    uint8_t* rdram;
    int32_t flag = 0, down = 0;
};
}
