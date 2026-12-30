#undef NDEBUG
#include "recomp.h"
#include "game_framerate.h"
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace {
std::vector<unsigned> calls;
unsigned views = 0, prepared = 0, drawn = 0;
void called(unsigned address) { calls.push_back(address); }
}
extern "C" {
void race_draw_frame(uint8_t*, recomp_context*);
void frame_count_race_frame(uint8_t*, recomp_context*);
void sound_requests_reset(uint8_t*, recomp_context*);
void swap_call_once(uint8_t*, recomp_context* ctx) {
    assert(uint32_t(ctx->r4) == 0x8000A240);
    called(0x80001D34);
}
void scene_queue_geometry(uint8_t*, recomp_context* ctx) {
    assert(uint32_t(ctx->r4) == 0x800ABE40 + prepared * 0x1418);
    ++prepared;
    called(0x80010A5C);
}
void scene_draw_nodes(uint8_t*, recomp_context* ctx) {
    assert(prepared == views);
    assert(uint32_t(ctx->r4) == 0x800ABE40 + drawn * 0x1418);
    ++drawn;
    called(0x80010ECC);
}
void frame_submit(uint8_t*, recomp_context*) {
    assert(prepared == views && drawn == views);
    called(0x80024FCC);
}
void sound_requests_sort(uint8_t*, recomp_context*) { std::abort(); } // no requests here
void course_voices_retire_unclaimed(uint8_t*, recomp_context*) { std::abort(); }
void course_voice_move_with_request(uint8_t*, recomp_context*) { std::abort(); }
void sound_request_choose_voice(uint8_t*, recomp_context*) { std::abort(); }
void course_voice_place(uint8_t*, recomp_context*) { std::abort(); }
void course_voice_assign_request(uint8_t*, recomp_context*) { std::abort(); }
// The recovered consumer sound_requests_assign_voices finds no request and silences the pool.
void course_voices_silence(uint8_t* rdram, recomp_context*) {
    assert(calls.back() == 0x80024FCC);
    // The real cleanup runs between submission and this audio consumer.
    assert(MEM_W(0, int32_t(0x8007ED78)) == 0);
    called(0x800214C8);
}
#define OBSERVE(name, address) \
    void name(uint8_t*, recomp_context*) { called(address); }
OBSERVE(frame_begin_scene_list, 0x80024038)
OBSERVE(countdown_play_sounds, 0x8004D020)
OBSERVE(pause_panel_hook_empty, 0x80044FA8)
OBSERVE(results_draw_hook_empty, 0x80046D20)
OBSERVE(frame_run_scene_list, 0x80024094)
OBSERVE(frame_begin_list, 0x80024D38)
OBSERVE(frame_set_scissor, 0x800245AC)
OBSERVE(frame_fill_picture, 0x8002430C)
OBSERVE(countdown_draw, 0x8004D120)
OBSERVE(pause_panel_draw, 0x80044FC8)
OBSERVE(race_draw_text, 0x80046D40)
OBSERVE(frame_blend_rectangle, 0x80024364)
OBSERVE(frame_request_full_clears, 0x800241C0)
#undef OBSERVE
}

int main() {
    // Synthetic 8 MiB word-swapped RDRAM, owned by this single-threaded test.
    // MEM_W/H/B supply the guest's big-endian word/halfword/byte accesses.
    // All records and the guest stack below are fixed, aligned and in bounds.
    for (views = 0; views <= 2; ++views) {
        std::vector<uint8_t> memory(8 * 1024 * 1024);
        auto* rdram = memory.data();
        recomp_context ctx{};
        ctx.r29 = int32_t(0x807FF000);
        ctx.r31 = int32_t(0x8000C878);
        ctx.r16 = 123;
        const auto original_sp = ctx.r29, original_ra = ctx.r31;
        MEM_W(0, int32_t(0x8007E574)) = views;
        MEM_W(0, int32_t(0x80080D90)) = 2; // Two cars, independently of views.
        MEM_H(0, int32_t(0x8007E868)) = -1; // No pending sound to enqueue.
        MEM_W(0, int32_t(0x8007EDBC)) = 0; // No clear rectangle this frame.
        MEM_W(0, int32_t(0x8007ED78)) = 17;
        MEM_B(0, int32_t(0x8007E834)) = 7;
        MEM_W(0, int32_t(0x8007E860)) = 0x800B3000;
        for (unsigned car = 0; car < 2; ++car) {
            MEM_W(0, int32_t(0x800BA7F0 + car * 0x18A0 + 0x9F8)) = 42;
            MEM_W(0, int32_t(0x800BA7F0 + car * 0x18A0 + 0x9FC)) = 43;
        }
        // Exercise the recovered sound-list rollover with an owned bank.
        // It must leave the byte selector and pending-list pointer untouched.
        {
            auto owned = memory;
            // A picture between two samples asks for no sounds.
            wdc::framerate::set_picture(false, 0.25);
            sound_requests_reset(owned.data(), &ctx);
            assert(owned == memory);
            wdc::framerate::set_picture(true, 1);
        }
        // Simulation clock/sample count sentinels. No callee in this fixture
        // consumes input or advances physics; that is not a full-graph proof.
        MEM_W(0, int32_t(0x8007E530)) = 99;
        MEM_W(0, int32_t(0x8007FE14)) = 3;
        calls.clear();
        prepared = drawn = 0;
        race_draw_frame(rdram, &ctx);
        assert(ctx.r29 == original_sp && ctx.r31 == original_ra);
        assert(ctx.r16 == 123);
        assert(MEM_W(0, int32_t(0x8007E530)) == 99);
        assert(MEM_W(0, int32_t(0x8007FE14)) == 3);
        for (unsigned car = 0; car < 2; ++car) {
            assert(MEM_W(0, int32_t(0x800BA7F0 + car * 0x18A0 + 0x9F8)) == 0);
            assert(MEM_W(0, int32_t(0x800BA7F0 + car * 0x18A0 + 0x9FC)) == 0);
        }
        // Actual sound-list rollover: rendering twice is observably different,
        // even with unchanged simulation and all drawing helpers stubbed.
        assert(MEM_BU(0, int32_t(0x8007E84C)) == 7);
        assert(MEM_W(0, int32_t(0x8007E864)) == int32_t(0x800B3000));
        assert(MEM_BU(0, int32_t(0x8007E844)) == 1);
        assert(MEM_W(0, int32_t(0x8007E85C)) == int32_t(0x800B1BD0));
        std::vector<unsigned> expected{0x80001D34, 0x80024038};
        for (unsigned i = 0; i < views; ++i)
            expected.insert(expected.end(), {0x80010A5C, 0x8004D020});
        expected.insert(expected.end(), {0x80044FA8, 0x80046D20, 0x80024094, 0x80024D38});
        for (unsigned i = 0; i < views; ++i)
            expected.insert(expected.end(), {0x80010ECC, 0x8004D120});
        expected.insert(expected.end(), {0x80044FC8, 0x80046D40, 0x80024FCC, 0x800214C8});
        assert(calls == expected);
        prepared = drawn = 0;
        race_draw_frame(rdram, &ctx);
        assert(MEM_BU(0, int32_t(0x8007E84C)) == 0);
        assert(MEM_W(0, int32_t(0x8007E864)) == 0);
        assert(MEM_BU(0, int32_t(0x8007E844)) == 0);
        assert(MEM_W(0, int32_t(0x8007E85C)) == int32_t(0x800B1E50));
        MEM_W(0, int32_t(0x8007EDBC)) = 3;
        for (int remaining : {2, 1, 0, 0}) {
            MEM_W(0, int32_t(0x8007ED78)) = 17;
            frame_count_race_frame(rdram, &ctx);
            assert(MEM_W(0, int32_t(0x8007EDBC)) == remaining);
            assert(MEM_W(0, int32_t(0x8007ED78)) == 0);
        }
    }
}
