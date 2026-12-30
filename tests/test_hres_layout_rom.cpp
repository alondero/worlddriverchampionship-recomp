#undef NDEBUG
// The port fills the window with the game's H-RES picture, 240 lines in a buffer
// of 480, so its drawers must emit undistorted sprites themselves. This runs the
// recovered drawers with the real blitters for three pictures:
//   normal   240 lines in 240, layout 0
//   console  240 lines in 481, layout 1: not exactly doubled, so every drawer keeps
//            the ROM's H-RES layout, which wdc_rom_oracle compares with the ROM
//   filled   240 lines in 480, layout 1: the port's own layout
// A console squeezes the picture to half its height, about its centre line. The
// centred drawers must show in `filled` what that gives; the countdown must match
// `normal`. Runs without RT64.
#include "game_hud.h"
#include "guest_memory.h"
#include "recomp.h"
#include <bit>
#include <cassert>
#include <cstring>
#include <fstream>
#include <iostream>
#include <utility>
#include <vector>

extern "C" {
void pause_panel_draw(uint8_t*, recomp_context*); // pause panel: draw
void race_draw_text(uint8_t*, recomp_context*); // race texts: draw
void countdown_draw(uint8_t*, recomp_context*); // countdown: draw
// Loads, scissor and strings do not place anything.
void frame_request_full_clears(uint8_t*, recomp_context*) {}
void frame_set_scissor(uint8_t*, recomp_context*) {}
void text_set_game(uint8_t*, recomp_context*) {}
void text_set_color(uint8_t*, recomp_context*) {}
void race_car_has_finished(uint8_t*, recomp_context* ctx) { ctx->r2 = 1; } // every car has finished
// src/game_text_fonts.cpp without the fonts: centred, and up to a right edge.
void text_draw(uint8_t*, recomp_context*); // text, x, y: draw
void text_draw_centered(uint8_t* rdram, recomp_context* ctx) {
    const int32_t y = ctx->r5, centre = ctx->r6 != 0 ? int32_t(ctx->r6) : 160;
    ctx->r5 = centre - (int32_t(MEM_W(8, ctx->r4)) >> 1);
    ctx->r6 = y;
    text_draw(rdram, ctx);
}
void text_draw_right_aligned(uint8_t* rdram, recomp_context* ctx) {
    ctx->r5 = int32_t(ctx->r5) - int32_t(MEM_W(8, ctx->r4));
    text_draw(rdram, ctx);
}
// The frame arena's lists, src/game_arena.cpp without its other allocators.
void draw_memory_display_list(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t bytes = (uint32_t(ctx->r4) * 8 + 63) & ~63u;
    ctx->r2 = int32_t(MEM_W(0, int32_t(0x8007FE74)) - bytes);
    MEM_W(0, int32_t(0x8007FE74)) = ctx->r2;
}
}

namespace {
constexpr gpr at(uint32_t address) { return int32_t(address); }
constexpr gpr descriptor = at(0x80400000), commands = at(0x80500000), packets = at(0x80600000);
constexpr gpr race_mode = at(0x800923E4), doubled_rows = at(0x80099C60), layout = at(0x8007E578);
constexpr uint32_t pause_texts = 0x800DE630, race_texts = 0x800DED48, scenes = 0x800ABE40;

struct Rect {
    uint32_t w0, w1, st, step;
    bool operator==(const Rect&) const = default;
    int top() const { return int(w1 & 0xFFF); }
    int bottom() const { return int(w0 & 0xFFF); }
};
enum Picture { Normal, Console, Filled };

uint8_t* rdram;

// The texture rectangles of a frame, in order.
std::vector<Rect> draw(Picture picture, recomp_func_t* drawer) {
    MEM_W(0, at(0x8007D75C)) = descriptor;
    MEM_W(0, descriptor) = MEM_W(8, descriptor) = 320;
    MEM_W(4, descriptor) = 240;
    MEM_W(12, descriptor) = picture == Normal ? 240 : picture == Console ? 481 : 480;
    MEM_W(0, layout) = picture != Normal;
    MEM_W(0, at(0x8007ED84)) = commands;
    MEM_W(0, at(0x8007FE74)) = packets;
    MEM_W(0, at(0x8007FE80)) = 0;
    // A drawer before this one may leave the HUD's Y shift behind.
    MEM_W(0, at(0x8007FE84)) = picture != Normal;
    recomp_context ctx{};
    ctx.f_odd = &ctx.f0.u32h;
    ctx.r29 = at(0x807FF000);
    drawer(rdram, &ctx);
    std::vector<Rect> out;
    for (gpr link = commands; link < MEM_W(0, at(0x8007ED84)); link += 8) {
        if (uint32_t(MEM_W(0, link)) != 0x0E000000u) continue;
        const gpr list = at(0x80000000u | uint32_t(MEM_W(4, link)));
        const uint32_t op = uint32_t(MEM_W(0, list)) >> 24;
        if (op != 0xE4 && op != 0xE5) continue;
        out.push_back({uint32_t(MEM_W(0, list)), uint32_t(MEM_W(4, list)),
                       uint32_t(MEM_W(12, list)), uint32_t(MEM_W(20, list))});
    }
    assert(!out.empty());
    return out;
}

// What a console shows of an H-RES rectangle with doubled rows: both edges at
// half their distance from line 120, and one texel a line again.
Rect squeezed(Rect rect) {
    assert(rect.step == 0x02000100u);
    const auto halve = [](uint32_t word) { return (word & ~0xFFFu) | (((word & 0xFFF) + 480) >> 1); };
    return {halve(rect.w0), halve(rect.w1), rect.st, 0x02000200u};
}

void expect(const char* what, const std::vector<Rect>& got, const std::vector<Rect>& want) {
    bool same = got.size() == want.size();
    for (size_t i = 0; same && i < got.size(); ++i) {
        if (got[i] == want[i]) continue;
        std::cerr << what << ", rectangle " << i << ": rows " << got[i].top() / 4.0 << ".." << got[i].bottom() / 4.0
                  << ", expected " << want[i].top() / 4.0 << ".." << want[i].bottom() / 4.0 << '\n';
        same = false;
    }
    if (got.size() != want.size()) std::cerr << what << ": " << got.size() << " rectangles, expected " << want.size() << '\n';
    assert(same);
}
// Returns the port's rectangles once they agree with the console's.
std::vector<Rect> check_centred(const char* what, recomp_func_t* drawer) {
    std::vector<Rect> want = draw(Console, drawer);
    for (Rect& rect : want) rect = squeezed(rect);
    const std::vector<Rect> got = draw(Filled, drawer);
    expect(what, got, want);
    assert(MEM_W(0, doubled_rows) == 1); // the resolution that the pause menu shows
    return got;
}
std::vector<int> rows(const std::vector<Rect>& rects) {
    std::vector<int> out;
    for (const Rect& rect : rects) out.insert(out.end(), {rect.top(), rect.bottom()});
    return out;
}

void text(gpr object, int width, int height) {
    std::memset(rdram + (uint32_t(object) & 0x7FFFFF), 0, 0x38);
    MEM_W(8, object) = width;
    MEM_W(12, object) = height;
    MEM_W(0x18, object) = width;
    MEM_W(0x1C, object) = height;
    MEM_W(0x24, object) = 1; // I4
}
}

int main(int argc, char** argv) {
    assert(argc == 2);
    std::vector<uint8_t> memory(8 * 1024 * 1024);
    rdram = memory.data();
    std::ifstream rom(argv[1], std::ios::binary);
    assert(rom);
    rom.seekg(0x1000);
    std::vector<char> data(0x100000);
    rom.read(data.data(), data.size());
    assert(rom);
    for (size_t i = 0; i < data.size(); ++i) MEM_B(i, at(0x80000400)) = data[i];

    // The file goes on where the game has variables, which its entry point clears.
    std::memset(rdram + 0xA2BE0, 0, 0x40C70);

    MEM_W(0, doubled_rows) = 0;

    // Pause panel: the menu of each kind of race, and the question.
    for (uint32_t i = 0; i < 14; ++i) text(at(pause_texts + i * 0x38), 64, 10);
    for (const auto [image, height] : {std::pair{0x800DE968u, 22}, std::pair{0x800DE948u, 1}}) {
        MEM_W(4, at(image)) = height == 1 ? 304 : 192;
        MEM_W(8, at(image)) = height;
        MEM_W(16, at(image)) = 1;
    }
    MEM_W(0, at(0x8007D794)) = 1;
    MEM_B(0x10, at(pause_texts)) = 1; // one shadow
    for (const int replay : {0, 1}) for (const int mode : {0, 3}) for (const int asking : {0, 1}) {
        MEM_W(0, at(0x800923E8)) = replay;
        MEM_W(0, race_mode) = mode;
        MEM_B(0, at(0x800DE994)) = asking;
        const auto shown = check_centred("pause", pause_panel_draw);
        // Apart from the ROM's two columns, that is the normal picture's panel.
        assert(rows(shown) == rows(draw(Normal, pause_panel_draw)));
        assert(MEM_W(0, doubled_rows) == 0);
    }
    MEM_W(0, at(0x8007D794)) = 0;
    MEM_W(0, at(0x800923E8)) = 0;

    // Credits, one of every style.
    for (uint32_t i = 0; i < 34; ++i) text(at(race_texts + i * 0x38), 64, 10);
    MEM_B(0, at(0x80092C78)) = 1;
    MEM_W(0, at(0x8007E0AC)) = 1;
    for (uint32_t i = 0; i < 10; ++i) MEM_B(i, at(0x800DE9A0)) = i % 3;
    MEM_W(0, race_mode) = 0xF;
    check_centred("credits", race_draw_text);

    // Each player's place, in views side by side.
    MEM_W(0, race_mode) = 4;
    MEM_W(0, at(0x8007E574)) = 4;
    for (uint32_t player = 0; player < 2; ++player) {
        const gpr scene = at(scenes + player * 0x2830), car = at(0x800BA7F0 + player * 0x18A0);
        MEM_W(0, scene) = player * 160;
        MEM_W(4, scene) = 0;
        MEM_W(8, scene) = 160;
        MEM_W(12, scene) = 240;
        MEM_W(0x2E0, scene) = car;
        MEM_W(0xA24, car) = player;
    }
    check_centred("places", race_draw_text);

    // Countdown with and without the choice of the gearbox, for a whole view and
    // for the lower one of two.
    MEM_W(0, at(0x8007E570)) = at(scenes);
    MEM_W(0, at(scenes)) = 0;
    MEM_W(8, at(scenes)) = 320;
    for (const auto [top, height] : {std::pair{0, 240}, std::pair{120, 120}}) {
        MEM_W(4, at(scenes)) = top;
        MEM_W(12, at(scenes)) = height;
        for (const int gearbox : {0, 1, 2}) for (const float seconds : {0.5f, 1.5f, 2.5f, 3.5f}) {
            MEM_W(0, at(0x800DF450)) = gearbox;
            MEM_W(0, at(0x80092CC0)) = std::bit_cast<int32_t>(seconds);
            const auto normal = draw(Normal, countdown_draw);
            assert(draw(Console, countdown_draw) != normal);
            expect("countdown", draw(Filled, countdown_draw), normal);
        }
    }
    std::cout << "H-RES layout: pause, credits, places and countdown fill the window undistorted\n";
}
