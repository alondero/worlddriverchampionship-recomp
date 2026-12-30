#undef NDEBUG
#include "game_hud.h"
#include "recomp.h"
#include <cassert>
#include <cstring>
#include <fstream>
#include <iostream>
#include <vector>

extern "C" {
void race_draw_text(uint8_t*, recomp_context*);
void draw_memory_display_list(uint8_t*, recomp_context*);
void switch_error(const char*, uint32_t, uint32_t) { std::abort(); }
void do_break(uint32_t) { std::abort(); }
void frame_request_full_clears(uint8_t*, recomp_context*) {}
void frame_set_scissor(uint8_t*, recomp_context*) {}
void image_load_part_to_tmem(uint8_t* rdram, recomp_context* ctx) {
    ctx->r4 = 2;
    draw_memory_display_list(rdram, ctx);
    MEM_W(0, ctx->r2) = 0xDF000000;
}
#define UNREACHED(name) void name(uint8_t*, recomp_context*) { assert(false && #name); }
UNREACHED(race_car_has_finished)
UNREACHED(results_go_to_next_page)
UNREACHED(text_set_game)
UNREACHED(text_set_color)
UNREACHED(career_car_model)
UNREACHED(career_event_is_last_round)
UNREACHED(career_current_event)
UNREACHED(career_standings_car)
UNREACHED(image_set_color)
UNREACHED(image_get_color)
UNREACHED(image_setup_rgba16)
UNREACHED(image_setup_ci4)
UNREACHED(image_setup_ci8)
UNREACHED(image_setup_i4)
UNREACHED(image_setup_ia4)
UNREACHED(sdk_rmonPrintf_empty)
#undef UNREACHED
}

namespace {
struct Texrect { uint32_t w0, w1, w2, w3; };
constexpr gpr scene = int32_t(0x80400000);
constexpr gpr commands = int32_t(0x80500000);
constexpr gpr packets = int32_t(0x80600000);
constexpr gpr objects = int32_t(0x800DED48);
}

int main(int argc, char** argv) {
    assert(argc == 2);
    std::vector<uint8_t> memory(8 * 1024 * 1024);
    auto* rdram = memory.data();
    std::ifstream rom(argv[1], std::ios::binary);
    assert(rom);
    rom.seekg(0x1000);
    std::vector<char> data(0x100000);
    rom.read(data.data(), data.size());
    assert(rom);
    for (size_t i = 0; i < data.size(); ++i) MEM_B(i, int32_t(0x80000400)) = data[i];

    const auto text = [&](gpr object, int width, int height, bool position_only) {
        std::memset(rdram + (uint32_t(object) & 0x7FFFFF), 0, 0x38);
        MEM_W(8, object) = width;
        MEM_W(12, object) = height;
        const gpr sprite = object + 0x14;
        MEM_W(4, sprite) = width;
        MEM_W(8, sprite) = height;
        MEM_W(0x10, sprite) = 5;
        MEM_B(0x1C, sprite) = position_only;
    };
    text(objects, 62, 10, false);          // cup/track heading
    text(objects + 0xA8, 81, 10, false);   // best-lap heading
    text(objects + 0x150, 43, 12, true);   // time width/right-alignment source
    text(objects + 0x1F8, 39, 12, true);   // driver/time row

    MEM_W(0, int32_t(0x8007E570)) = int32_t(scene);
    MEM_W(0, scene) = 0;
    MEM_W(8, scene) = 320;
    MEM_W(0, int32_t(0x800923E4)) = 0xA; // championship race-information scene
    MEM_W(0, int32_t(0x8007E58C)) = 0;
    MEM_W(0, int32_t(0x800DF414)) = 0;   // already synchronized
    MEM_W(0, int32_t(0x800DF410)) = 0;   // first information page

    constexpr gpr descriptor = int32_t(0x80403000);
    auto draw = [&](int logical_h, int buffer_h) {
        MEM_W(0, int32_t(0x8007D75C)) = int32_t(descriptor);
        MEM_W(4, descriptor) = logical_h;
        MEM_W(12, descriptor) = buffer_h;
        MEM_W(0, int32_t(0x8007E578)) = buffer_h > logical_h ? 1 : 0;
        MEM_W(0, int32_t(0x8007ED84)) = int32_t(commands);
        MEM_W(0, int32_t(0x8007FE74)) = int32_t(packets);
        recomp_context ctx{};
        ctx.f_odd = &ctx.f0.u32h;
        ctx.r29 = int32_t(0x807FF000);
        race_draw_text(rdram, &ctx);

        std::vector<Texrect> out;
        std::vector<uint32_t> markers;
        for (gpr link = commands; link < MEM_W(0, int32_t(0x8007ED84)); link += 8) {
            assert(uint32_t(MEM_W(0, link)) == 0x0E000000u);
            const gpr packet = int32_t(0x80000000u | uint32_t(MEM_W(4, link)));
            const uint32_t word0 = uint32_t(MEM_W(0, packet));
            if (word0 == wdc::hud::marker) {
                markers.push_back(uint32_t(MEM_W(4, packet)));
                continue;
            }
            if ((word0 >> 24) != 0xE4) continue;
            out.push_back({word0, uint32_t(MEM_W(4, packet)),
                uint32_t(MEM_W(12, packet)), uint32_t(MEM_W(20, packet))});
        }
        assert(markers.size() == 2);
        assert(markers[0] == 320);
        assert(markers[1] == wdc::hud::end_marker);
        return out;
    };

    const auto normal = draw(240, 240);
    const auto tall = draw(240, 480);
    assert(normal.size() == 4);
    assert(tall.size() == normal.size());
    bool matches = true;
    for (size_t i = 0; i < normal.size(); ++i) {
        if (tall[i].w0 != normal[i].w0 || tall[i].w1 != normal[i].w1 || tall[i].w3 != normal[i].w3) {
            std::cerr << "field " << i << " differs in doubled presentation\n";
            matches = false;
        }
    }
    // Logical rows from the ROM branch: heading at y 100 and driver/time at
    // y 110. They must remain adjacent rather than separating to y 200/220.
    for (const auto& rect : {normal[1], normal[2], normal[3]}) {
        const int top = int(rect.w1 & 0xFFF) / 4;
        if (top != 100 && top != 110) {
            std::cerr << "unexpected right-block row " << top << '\n';
            matches = false;
        }
    }
    if (matches)
        std::cout << "Race intro: scene-0xA bracket and text rows match NORM in a doubled buffer\n";
    return matches ? 0 : 1;
}
