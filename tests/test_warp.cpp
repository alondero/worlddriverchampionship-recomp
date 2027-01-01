#undef NDEBUG
#include "game_warp.h"
#include "game_career_object.h"
#include "recomp.h"
#include <cassert>
#include <cstdlib>
#include <vector>

extern "C" void wdc_warp_race(uint8_t*, recomp_context*);
extern "C" void wdc_warp_load(uint8_t*, recomp_context*);
extern char wdc_test_recorded_setup;
static unsigned setup_calls, race_calls;
extern "C" void career_setup_quick_race(uint8_t*, recomp_context* ctx) {
    assert(ctx->f_odd == &ctx->f0.u32h);
    *ctx->f_odd = 12;
    ++setup_calls;
}
static int32_t versus_cars[4];
extern "C" void career_setup_versus_race(uint8_t* rdram, recomp_context* ctx) {
    for (int i = 0; i < 4; ++i) versus_cars[i] = MEM_W(wdc::career::Object::versus_cars + i * 4, ctx->r4);
}
extern "C" void race_exit_scene(uint8_t*, recomp_context* ctx) {
    assert(ctx->f_odd == &ctx->f1.u32l);
    *ctx->f_odd = 34;
}
extern "C" void race_leave(uint8_t*, recomp_context* ctx) {
    assert(*ctx->f_odd == 34);
    ++race_calls;
}

int main() {
    using namespace wdc::warp;
    Request result{58, 34, Mode::Arcade, 5};
    for (auto bad : {"", "0", "59", "1:", "1:-1", "1:35", "1:0:unknown", "1:0:arcade:1",
                     "1:0:practice:2", "1:0:arcade:6", "1:0:arcade:2:3", "1:0:versus:21", "1x", " 1", "+1",
                     "99999999999999999", "1:0:arcade:2junk"}) {
        assert(!parse(bad, result));
        assert(result.track == 58 && result.car == 34 && result.laps == 5);
    }
    assert(parse("1", result) && result.track == 1 && result.car == 0 && result.mode == Mode::Practice);
    assert(parse("58:34:arcade:5", result) && result.track == 58 && result.car == 34 && result.laps == 5);
    assert(parse("47:16:time-attack", result) && result.mode == Mode::TimeAttack);
    assert(parse("3:2:time-attack:20", result) && result.laps == 20 && !request({3, 2, Mode::TimeAttack, 21}));
    assert(parse("7:12:versus:3", result) && result.mode == Mode::Versus && result.laps == 3);
    assert(!request({0}) && !request({59}) && !request({1, 35}));
    assert(!request({1, 0, Mode(7)}) && !request({1, 0, Mode::Practice, 2}));
    auto environment = [](const char* name, const char* value) {
#ifdef _WIN32
        _putenv_s(name, value);
#else
        if (*value) setenv(name, value, 1); else unsetenv(name);
#endif
    };
    environment("WDC_WARP", "");
    for (auto bad : {"0:1", "-1:1", "1:", "1:59", "1:1:35", "2147483648:1", "1junk:1"}) {
        environment("WDC_WARP_AT", bad);
        assert(!configure_from_environment());
    }
    environment("WDC_WARP_AT", "9:58:34:arcade:3");
    assert(configure_from_environment());
    environment("WDC_WARP_AT", "");
    environment("WDC_WARP", "59");
    assert(!configure_from_environment());
    environment("WDC_WARP", "");
    std::vector<uint8_t> memory(8 * 1024 * 1024, 0xA5);
    auto* rdram = memory.data();
    // Give the volatile selection publisher one valid model/class path; the
    // poisoned rest of memory still detects unintended writes.
    MEM_W(0x106C, int32_t(0x80097D00)) = 0;
    for (int i = 0; i < 35; ++i) {
        MEM_W(0xB4C + i * 20 + 8, int32_t(0x80097D00)) = i;
        MEM_W(0x10A8 + i * 0x80, int32_t(0x80080000)) = 0;
    }
    auto before = memory;
    recomp_context ctx{};
    assert(request({58, 34}));
    wdc::warp::leave_menu(nullptr); wdc_warp_race(rdram, nullptr); wdc_warp_load(nullptr, nullptr);
    wdc::warp::leave_menu(rdram); wdc_warp_race(rdram, &ctx);
    assert(memory == before); // Boot/unrecognised callback keeps request pending.
    MEM_W(0, int32_t(0x8007D848)) = int32_t(0x8000C560);
    MEM_W(0, int32_t(0x8007DF44)) = 1;
    before = memory;
    wdc_warp_race(rdram, &ctx);
    assert(memory == before); // Existing fade is never overwritten.
    // A scheduled request is only published at its specified VI. Observe its
    // mode at the menu handoff; the ROM fixture verifies the complete setup.
    MEM_W(0, int32_t(0x8007D848)) = int32_t(0x8004E950);
    vi_tick(8); vi_tick(9);
    wdc::warp::leave_menu(rdram);
    assert(MEM_W(0, int32_t(0x800923E4)) == int(Mode::Arcade));
    ctx.f_odd = &ctx.f0.u32h;
    wdc_warp_load(rdram, &ctx);
    assert(setup_calls == 1 && *ctx.f_odd == 0);

    assert(request({2, 0}));
    ctx.mips3_float_mode = 1;
    ctx.f_odd = &ctx.f1.u32l;
    MEM_W(0, int32_t(0x8007D848)) = int32_t(0x8000C560);
    MEM_W(0, int32_t(0x8007DF44)) = 0;
    wdc_warp_race(rdram, &ctx);
    assert(race_calls == 1 && *ctx.f_odd == 0);
    ctx.mips3_float_mode = 0;
    ctx.f_odd = &ctx.f0.u32h;
    wdc_warp_load(rdram, &ctx);
    wdc_warp_load(rdram, &ctx);

    // Two players: the same car in two paints, for this race only.
    assert(request({5, 12, Mode::Versus, 3}));
    MEM_W(0, int32_t(0x8007D848)) = int32_t(0x8004E950);
    wdc::warp::leave_menu(rdram);
    const auto chosen = [&](int i) -> int32_t& { return MEM_W(wdc::career::Object::versus_cars + i * 4, int32_t(0x80097D00)); };
    for (int i = 0; i < 4; ++i) chosen(i) = 20 + i;
    wdc_warp_load(rdram, &ctx);
    assert(versus_cars[0] == 12 && versus_cars[1] == 0 && versus_cars[2] == 12 && versus_cars[3] == 1);
    for (int i = 0; i < 4; ++i) assert(chosen(i) == 20 + i);
    assert(MEM_W(wdc::career::RaceSetup::laps, int32_t(0x80092360)) == 3);

    // A recorded race goes the same way, in the ghost's car, and gives the player's own choice back.
    constexpr gpr career = int32_t(0x80097D00);
    static int placed = 0;
    place_recording = [](uint8_t*, const wdc::ghosts::Recording& one) { return ++placed, one.player == "GHOST"; };
    const auto load = [&](wdc::ghosts::Kind kind, bool watch, const char* player) {
        RecordingRequest wanted;
        wanted.watch = watch;
        wanted.recording.kind = kind;
        wanted.recording.player = player;
        wanted.recording.setup[wdc::career::RaceSetup::mode + 3] = uint8_t(Mode::TimeAttack);
        wanted.recording.setup[wdc::career::RaceSetup::models + 3] = 21;
        wdc::warp::request(wanted);
        MEM_W(0, int32_t(0x8007D848)) = int32_t(0x8004E950);
        wdc_test_recorded_setup = 0;
        wdc::warp::leave_menu(rdram);
        assert(MEM_W(0, int32_t(0x800923E4)) == int(Mode::TimeAttack));
        wdc_warp_load(rdram, &ctx);
        assert(MEM_W(0x106C, career) == 0);
        return wdc_test_recorded_setup;
    };
    using wdc::ghosts::Kind;
    assert(load(Kind::Ghost, false, "GHOST") == 'r' && load(Kind::Ghost, true, "GHOST") == 'w' && load(Kind::Replay, true, "GHOST") == 'p');
    assert(load(Kind::Ghost, false, "DAMAGED") == 0 && placed == 4);
}
