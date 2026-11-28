#undef NDEBUG
#include "game_hud.h"
#include "game_camera.h"
#include "recomp.h"
#include <cassert>
#include <vector>

// Runs the translated menu band (func_800500E0) and separator bar
// (func_8005063C) builders with their generated hooks. Only the art blit
// itself may be bracketed for edge fill; overlays drawn by the same builder
// must keep their original placement.
namespace {
constexpr int32_t cursor_slot = int32_t(0x8007ED84), top_slot = int32_t(0x8007FE74);
constexpr int32_t commands = int32_t(0x80300000), packets = int32_t(0x80310000);
struct Blit { uint32_t fn, image, x, y, payload; bool filled; };
struct Clip { int32_t x, y, width, height; };
std::vector<Blit> blits;
std::vector<Clip> clips;
uint32_t overlay_predicate = 0;

uint32_t last_payload(uint8_t* rdram) {
    const gpr top = MEM_W(0, top_slot);
    return top == packets ? 0 : uint32_t(MEM_W(4, top));
}
void record(uint8_t* rdram, recomp_context* ctx, uint32_t fn) {
    const uint32_t payload = last_payload(rdram);
    blits.push_back({fn, uint32_t(ctx->r4), uint32_t(ctx->r5), uint32_t(ctx->r6), payload,
                     payload == wdc::hud::edge_fill});
}
void reset(uint8_t* rdram, int32_t top) {
    blits.clear();
    clips.clear();
    MEM_W(0, cursor_slot) = commands;
    MEM_W(0, top_slot) = top;
}
}
extern "C" {
void func_800500E0(uint8_t*, recomp_context*);
void func_8005063C(uint8_t*, recomp_context*);
void func_8004F840(uint8_t*, recomp_context*);
void func_8005A9E8(uint8_t*, recomp_context*);
void func_8006DA18(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, 0x8006DA18); }
void func_8006CCD4(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, 0x8006CCD4); }
void func_8006D22C(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, 0x8006D22C); }
void func_80051028(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, 0x80051028); }
void func_80050FC4(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, 0x80050FC4); }
void func_800245AC(uint8_t*, recomp_context* ctx) { clips.push_back({int32_t(ctx->r4), int32_t(ctx->r5), int32_t(ctx->r6), int32_t(ctx->r7)}); }
void wdc_menu_scissor(uint8_t*, recomp_context*);
void func_80050F64(uint8_t* rdram, recomp_context* ctx) { ctx->r2 = MEM_W(8, ctx->r4); }
void func_80050F70(uint8_t*, recomp_context* ctx) { ctx->r2 = 16; }
void func_800664F4(uint8_t*, recomp_context* ctx) { ctx->r2 = overlay_predicate; }
void func_80066558(uint8_t*, recomp_context* ctx) { ctx->r2 = 0; }
}

int main() {
    std::vector<uint8_t> storage(8 * 1024 * 1024);
    auto* rdram = storage.data();
    auto call = [&](void (*fn)(uint8_t*, recomp_context*), int32_t object) {
        recomp_context ctx{};
        ctx.r29 = int32_t(0x807FF000);
        ctx.r4 = object;
        fn(rdram, &ctx);
    };
    constexpr int32_t band = int32_t(0x80094B24), bar = int32_t(0x80094AC4);
    MEM_W(0x58, band) = 5;

    // Band art without overlays: exactly the blit is bracketed, then closed.
    reset(rdram, packets);
    call(func_800500E0, band);
    assert(blits.size() == 1);
    assert(blits[0].fn == 0x8006DA18 && blits[0].image == uint32_t(band));
    assert(blits[0].x == 8 && blits[0].y == 5 && blits[0].filled);
    assert(last_payload(rdram) == wdc::hud::end_marker);
    assert(MEM_W(0, cursor_slot) == commands + 16);
    assert(MEM_W(0, commands) == 0x0E000000 && MEM_W(8, commands) == 0x0E000000);

    // The builder's title overlays follow the art and stay unbracketed.
    overlay_predicate = 1;
    MEM_W(0x74, band) = 0;
    MEM_W(0x78, band) = 1;
    MEM_W(0, int32_t(0x80099AF0)) = 1;
    MEM_W(0, int32_t(0x80099828)) = 0x11;
    reset(rdram, packets);
    call(func_800500E0, band);
    assert(blits.size() == 3);
    assert(blits[0].fn == 0x8006DA18 && blits[0].filled);
    assert(blits[1].fn == 0x8006CCD4 && !blits[1].filled);
    assert(blits[2].fn == 0x80051028 && !blits[2].filled);
    overlay_predicate = 0;

    // Separator bar: its single blit is bracketed.
    MEM_W(4, bar) = 60;
    reset(rdram, packets);
    call(func_8005063C, bar);
    assert(blits.size() == 1);
    assert(blits[0].fn == 0x8006CCD4 && blits[0].image == uint32_t(bar + 0x10));
    assert(blits[0].x == 8 && blits[0].y == 60 && blits[0].filled);
    assert(last_payload(rdram) == wdc::hud::end_marker);

    // A full frame arena skips the cosmetic bracket instead of aborting.
    reset(rdram, commands + 64);
    call(func_8005063C, bar);
    assert(blits.size() == 1 && !blits[0].filled);
    assert(MEM_W(0, cursor_slot) == commands && MEM_W(0, top_slot) == commands + 64);

    // Wide output sizes the ticker repetition for the expanded edge-to-edge
    // clip and brackets the draw as separate left and right strips. At 16:9 a
    // 100-pixel ticker needs int(320*(4/3)/100)+2 == 6 repetitions.
    constexpr int32_t ticker = int32_t(0x80200000);
    MEM_W(4, ticker) = 5;
    MEM_W(8, ticker) = 5;
    MEM_W(0xC, ticker) = 0;
    MEM_W(0x10, ticker) = 1;
    MEM_W(0x14, ticker) = 20;
    MEM_W(0x1C, ticker) = 1;
    MEM_W(0x20, ticker) = 0;
    MEM_W(0x2C, ticker) = 100;
    wdc::camera::set_output_size(1920, 1080);
    reset(rdram, packets);
    {
        recomp_context clip{};
        clip.r4 = 124;
        clip.r5 = 50;
        clip.r6 = 188;
        clip.r7 = 70;
        wdc_menu_scissor(rdram, &clip);
    }
    call(func_8004F840, ticker);
    assert(MEM_W(4, ticker) == 6 && MEM_W(8, ticker) == 6);
    assert(blits.size() == 12);
    for (unsigned i = 0; i < 6; ++i) assert(blits[i].payload == wdc::hud::menu_left);
    for (unsigned i = 6; i < 12; ++i) assert(blits[i].payload == wdc::hud::menu_right);
    assert(clips.size() == 2);
    assert(clips[0].x == 0 && clips[0].width == 20);
    assert(clips[1].x == 124 && clips[1].width == 188);
    assert(last_payload(rdram) == wdc::hud::end_marker);

    // A ticker whose authentic clip already begins at x=0 has no separate
    // left strip, but its only pass is still explicitly right-extending.
    reset(rdram, packets);
    {
        recomp_context clip{};
        clip.r4 = 0;
        clip.r5 = 50;
        clip.r6 = 312;
        clip.r7 = 70;
        wdc_menu_scissor(rdram, &clip);
    }
    call(func_8004F840, ticker);
    assert(blits.size() == 6);
    for (const Blit& blit : blits) assert(blit.payload == wdc::hud::menu_right);
    assert(clips.empty());

    // Original output restores the ROM's 312-pixel repetition rule.
    wdc::camera::set_output_size(640, 480);
    reset(rdram, packets);
    call(func_8004F840, ticker);
    assert(MEM_W(4, ticker) == 5 && MEM_W(8, ticker) == 5);
    assert(blits.size() == 5);
    for (const Blit& blit : blits) {
        assert(blit.payload != wdc::hud::menu_left);
        assert(blit.payload != wdc::hud::menu_right);
    }

    // Only the vertical button-bar sprites are bracketed. Row text starts after
    // the bracket so it keeps its authentic alignment with the menu title.
    constexpr int32_t buttons = int32_t(0x80210000);
    MEM_W(0x17A8, buttons) = 1;
    MEM_W(0x17A0, buttons) = 0;
    MEM_W(0x17B0, buttons) = 0;
    MEM_W(0x17B4, buttons) = 0;
    wdc::camera::set_output_size(1920, 1080);
    reset(rdram, packets);
    call(func_8005A9E8, buttons);
    assert(!blits.empty());
    bool saw_bar = false, saw_text = false;
    for (const Blit& blit : blits) {
        if (blit.fn == 0x8006D22C || blit.fn == 0x8006CCD4) {
            saw_bar = true;
            assert(blit.payload == wdc::hud::menu_bars);
        }
        if (blit.fn == 0x80051028) {
            saw_text = true;
            assert(blit.payload == wdc::hud::end_marker);
        }
    }
    assert(saw_bar && saw_text);
    assert(last_payload(rdram) == wdc::hud::end_marker);
    wdc::camera::set_output_size(0, 0);
}
