#undef NDEBUG
#include "game_hud.h"
#include "recomp.h"
#include <cassert>
#include <cstdint>
#include <vector>

extern "C" void wdc_race_intro_begin(uint8_t*, recomp_context*);
extern "C" void wdc_race_intro_end(uint8_t*, recomp_context*);
extern "C" void wdc_race_intro_normal_text(uint8_t*, recomp_context*);

namespace {
constexpr gpr scene = int32_t(0x80400000);
constexpr gpr commands = int32_t(0x80401000);
constexpr gpr packets = int32_t(0x80402000);

void arena(uint8_t* rdram) {
    MEM_W(0, int32_t(0x8007E570)) = int32_t(scene);
    MEM_W(0, scene) = 0;
    MEM_W(8, scene) = 320;
    MEM_W(0, int32_t(0x8007ED84)) = int32_t(commands);
    MEM_W(0, int32_t(0x8007FE74)) = int32_t(packets);
}

uint32_t cursor(uint8_t* rdram) { return MEM_W(0, int32_t(0x8007ED84)); }
uint32_t payload_at(uint8_t* rdram, uint32_t command) {
    const gpr packet = int32_t(0x80000000u | uint32_t(MEM_W(4, int32_t(command))));
    assert(uint32_t(MEM_W(0, packet)) == wdc::hud::marker);
    return MEM_W(4, packet);
}
std::pair<uint32_t, uint32_t> rect(int ulx, int lrx) {
    return {uint32_t(lrx * 4) << 12, uint32_t(ulx * 4) << 12};
}
}

int main() {
    std::vector<uint8_t> memory(8 * 1024 * 1024);
    auto* rdram = memory.data();
    recomp_context ctx{};
    arena(rdram);

    // Reference geometry in the original 320-pixel picture: the cup and best
    // time groups sit wholly outside the center, while the cinematic backing
    // crosses it. Only wholly one-sided rectangles choose a screen edge.
    {
        const auto [w0, w1] = rect(9, 70);
        assert(wdc::hud::texrect_anchor(w0, w1, 0, 320) == wdc::hud::RectAnchor::left);
    }
    {
        const auto [w0, w1] = rect(207, 294);
        assert(wdc::hud::texrect_anchor(w0, w1, 0, 320) == wdc::hud::RectAnchor::right);
    }
    for (int ulx : {0, 150}) {
        const auto [w0, w1] = rect(ulx, ulx == 0 ? 320 : 170);
        assert(wdc::hud::texrect_anchor(w0, w1, 0, 320) == wdc::hud::RectAnchor::center);
    }

    // In a 240-line picture backed by a doubled buffer, use native text
    // coordinates. This keeps the small driver/time row with its heading;
    // ordinary menus and normal race buffers keep the ROM flag.
    constexpr gpr descriptor = int32_t(0x80403000);
    auto picture = [&](int logical_h, int buffer_h) {
        MEM_W(0, int32_t(0x8007D75C)) = int32_t(descriptor);
        MEM_W(4, descriptor) = logical_h;
        MEM_W(12, descriptor) = buffer_h;
    };
    ctx.r9 = 1;
    picture(240, 480);
    wdc_race_intro_normal_text(rdram, &ctx);
    assert(ctx.r9 == 0);
    ctx.r9 = 1;
    picture(240, 240);
    wdc_race_intro_normal_text(rdram, &ctx);
    assert(ctx.r9 == 1);
    ctx.r9 = 1;
    picture(480, 480);
    wdc_race_intro_normal_text(rdram, &ctx);
    assert(ctx.r9 == 1);

    // The drawer's own gate is zero outside the race-information overlay, so
    // an unconditional generated entry hook must not pin unrelated drawing.
    MEM_W(0, int32_t(0x8007D794)) = 0;
    wdc_race_intro_begin(rdram, &ctx);
    assert(cursor(rdram) == uint32_t(commands));

    MEM_W(0, int32_t(0x8007D794)) = 1;
    wdc_race_intro_begin(rdram, &ctx);
    assert(cursor(rdram) == uint32_t(commands) + 8);
    assert(payload_at(rdram, uint32_t(commands)) == uint32_t(320));

    // Repeated entry does not nest brackets or consume the small frame arena.
    wdc_race_intro_begin(rdram, &ctx);
    assert(cursor(rdram) == uint32_t(commands) + 8);

    // End emits exactly once, even when the ROM gate has already cleared.
    MEM_W(0, int32_t(0x8007D794)) = 0;
    wdc_race_intro_end(rdram, &ctx);
    assert(cursor(rdram) == uint32_t(commands) + 16);
    assert(payload_at(rdram, uint32_t(commands) + 8) == wdc::hud::end_marker);
    wdc_race_intro_end(rdram, &ctx);
    assert(cursor(rdram) == uint32_t(commands) + 16);

    // Pinning is cosmetic. When the frame arena cannot hold even a reserved
    // begin/end pair, the overlay draws unpinned instead of aborting the game.
    MEM_W(0, int32_t(0x8007ED84)) = int32_t(commands);
    MEM_W(0, int32_t(0x8007FE74)) = int32_t(commands + 64);
    MEM_W(0, int32_t(0x8007D794)) = 1;
    wdc_race_intro_begin(rdram, &ctx);
    assert(cursor(rdram) == uint32_t(commands));
}
