#undef NDEBUG
#include "game_cheats.h"
#include "recomp.h"
#include <cassert>
#include <cstdint>
#include <vector>

extern "C" {
void func_800565E0(uint8_t*, recomp_context*);
void func_800565EC(uint8_t*, recomp_context*);
void func_80056974(uint8_t*, recomp_context*);
void func_80056B18(uint8_t*, recomp_context*); // translated: a team earns its place
void func_80056B90(uint8_t*, recomp_context*);
void func_80057000(uint8_t*, recomp_context*);
void func_80057420(uint8_t*, recomp_context*);
void func_8006663C(uint8_t*, recomp_context*);
void func_80066648(uint8_t*, recomp_context*);
void func_800664F4(uint8_t*, recomp_context*);
void func_80066558(uint8_t*, recomp_context*);
void func_8006969C(uint8_t*, recomp_context*);
void func_800696A8(uint8_t*, recomp_context*);
}

// Saving and progression read the career through the accessors, so those must
// never show a session cheat; menus add it themselves (src/game_menu.h). What
// each menu shows is compared with the original code in wdc_recovered_rom.
namespace {
using wdc::cheats::Cheat;
using Function = void (*)(uint8_t*, recomp_context*);
constexpr int32_t career = int32_t(0x80097D00);
constexpr int32_t car = career + 0xB4C, team = career + 0x2C;
constexpr int32_t track = career + 0xE08, event = career + 0x288;

void set_all(bool enabled) {
    for (const auto& entry : wdc::cheats::catalog) wdc::cheats::set_enabled(entry.cheat, enabled);
}
}

int main() {
    std::vector<uint8_t> memory(8 * 1024 * 1024, 0xA5);
    auto* rdram = memory.data();
    const auto call = [&](Function function, int32_t object, int argument = 0) {
        recomp_context ctx{};
        ctx.r2 = 0x12345678;
        ctx.r4 = object;
        ctx.r5 = argument;
        ctx.r29 = int32_t(0x807FF000);
        function(rdram, &ctx);
        return int64_t(ctx.r2);
    };

    set_all(false);
    MEM_W(8, car) = 34; MEM_B(0, car) = 0; MEM_B(1, car) = 0;
    MEM_W(0, team) = 12; MEM_B(16, team) = 0; MEM_W(20, team) = 0;
    MEM_W(0, track) = 0; MEM_B(5, track) = 0;
    MEM_W(0x50, event) = 10; MEM_B(0x4C, event) = 0;
    MEM_W(0x1060, career) = 4;
    for (int flag : {0x10FD, 0x10FE, 0x10FF}) MEM_B(flag, career) = 0;

    const struct { Function function; int32_t record; int stored; } reads[] = {
        {func_800565E0, car, 0}, {func_800565EC, car, 0}, {func_80056974, team, 0}, {func_80056B90, team, 0},
        {func_80057000, track, 0}, {func_80057420, event, 0}, {func_8006663C, career, 4}, {func_800696A8, career, 0},
    };
    for (const bool enabled : {false, true, false}) {
        set_all(enabled);
        const auto before = memory;
        for (const auto& read : reads) assert(call(read.function, read.record) == read.stored);
        // Race select is a flag of its own, outside saving and progression.
        assert(call(func_8006969C, career) == int(enabled));
        assert(memory == before);
        // Reading the ending flag leaves the one-shot request to the menu.
        assert(wdc::cheats::enabled(Cheat::Ending) == enabled);
    }

    // The restart setter ignores ten and more, and the original infinite flag
    // keeps the balance at nine.
    set_all(true);
    for (int credits : {0, 3, 9}) {
        call(func_80066648, career, credits);
        assert(MEM_W(0x1060, career) == credits);
    }
    call(func_80066648, career, 10);
    assert(MEM_W(0x1060, career) == 9);
    MEM_B(0x10FF, career) = 1;
    call(func_80066648, career, 1);
    assert(MEM_W(0x1060, career) == 9);

    // Whether menus offer the GT1 series does follow the cheats.
    for (int i = 0; i < 8; ++i) {
        MEM_W(i * 40, career + 0x144) = i + 7;
        MEM_B(i * 40 + 16, career + 0x144) = 0;
        MEM_W(i * 112 + 0x50, career + 0x6E8) = i + 10;
        MEM_B(i * 112 + 0x4C, career + 0x6E8) = 0;
    }
    set_all(false);
    for (const bool enabled : {false, true, false}) {
        wdc::cheats::set_enabled(Cheat::Gt1Cars, enabled);
        wdc::cheats::set_enabled(Cheat::Gt1Events, enabled);
        assert(call(func_80066558, career) == int(enabled));
        assert(call(func_800664F4, career) == int(enabled));
    }

    // The game's own progression, with every cheat on: a car a cheat offers
    // does not advance its team, and an earned one still does.
    const int32_t progressing = career + 0x144;
    MEM_W(0, progressing) = 7;
    MEM_W(4, progressing) = car;
    MEM_W(20, progressing) = 1;
    MEM_W(8, car) = 17;
    set_all(true);
    for (const int earned : {0, 1}) {
        MEM_B(1, car) = earned;
        call(func_80056B18, progressing);
        assert(MEM_BU(16, progressing) == earned);
    }
    set_all(false);
}
