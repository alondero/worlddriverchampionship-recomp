#undef NDEBUG
#include "game_menu_modern.h"
#include "game_screen.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include <cassert>
#include <cstdio>
#include <string>
#include <vector>

// The ROM's own screen_update and its transitions, at each menu speed. Every speed
// makes the same calls in the same order and ends in the same state.
namespace {
using namespace wdc::screen;
std::vector<std::string> calls;
}
extern "C" void wdc_test_called(const char* name, uint8_t* rdram, recomp_context* ctx) {
    const std::string called = name;
    // What moves with each update, whether or not a transition runs.
    if (called == "ticker_move" || called == "menu_update" || called == "title_band_update") return;
    calls.push_back(called + " " + std::to_string(uint32_t(ctx->r4)));
    if (called == "screen_open_page") MEM_W(Screen::page, ctx->r4) = MEM_W(Screen::page, ctx->r4) + 1;
    ctx->r2 = called == "ticker_follows_line" || called == "music_start_when_loaded" ? 1 : 0;
}
extern "C" void screen_update(uint8_t*, recomp_context*);

int main() {
    using namespace wdc::menu_modern;
    // Updates from the first step to rest. A step takes two.
    struct Case { int transition, steps; };
    for (const auto& [transition, steps] : {Case{ChangePage, 22}, Case{MoveLine, 5}, Case{ChangeLines, 0}, Case{MoveCursor, 3},
             Case{LeaveMenu, 0}, Case{EnterMenu, 16}, Case{Reopen, 16}, Case{EnterTitle, 11}}) {
        int samples[3]{};
        std::vector<std::string> expected;
        std::vector<uint8_t> settled;
        for (const auto speed : {Speed::Original, Speed::Fast, Speed::Instant}) {
            std::vector<uint8_t> memory(8 * 1024 * 1024);
            auto* rdram = memory.data();
            const gpr screen = globals::menu_screen;
            MEM_W(Screen::transition, screen) = transition;
            MEM_W(Screen::page, screen) = 3;
            MEM_W(Screen::song, screen) = MenuSong;
            MEM_W(Screen::wanted_song, screen) = Gt1Song;
            MEM_W(Screen::next_column, screen) = 1;
            globals::music_volume(rdram) = 0x7000;
            calls.clear();
            const auto update = [&] {
                recomp_context ctx{};
                ctx.r29 = int32_t(0x807FF000);
                ctx.r4 = screen;
                screen_update(rdram, &ctx);
            };
            const auto moving = [&] { return MEM_W(Screen::transition, screen) != Settled; };
            int& count = samples[int(speed)];
            while (moving()) {
                update();
                const int added = hurry(speed, moving, update);
                assert(speed != Speed::Original || added == 0);
                assert(++count < 100);
            }
            // The scratch stack is not state.
            memory.resize(0x400000);
            if (speed == Speed::Original) {
                expected = calls;
                settled = memory;
                assert(!steps || count == 2 * steps - 1);
            } else {
                assert(calls == expected);
                // Only the alternation of the updates may end differently.
                globals::screen_skip_update(rdram) = globals::screen_skip_update(settled.data());
                assert(memory == settled);
            }
        }
        std::printf("transition %d: %d, %d and %d samples\n", transition, samples[0], samples[1], samples[2]);
        assert(samples[1] < samples[0] && samples[1] == (samples[0] + 1) / 2 && samples[2] == 1);
    }
}
