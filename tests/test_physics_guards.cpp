// Recovered physics refuses malformed guest pointers, sizes and ring positions
// before it uses them. Needs no ROM. `count` prints the number of refusals to
// try; a number runs that one, which must abort: exit 73 with guest RAM
// unchanged, 74 when something was written first.
#include "car_dynamics.h"
#include "game_car.h"
#include <cassert>
#include <csignal>
#include <cstring>
#include <functional>
#include <vector>

extern "C" {
void func_80007550(uint8_t*, recomp_context*);
void func_80019E20(uint8_t*, recomp_context*);
void func_80019E28(uint8_t*, recomp_context*);
void func_8001C034(uint8_t*, recomp_context*);
void func_8001C0B8(uint8_t*, recomp_context*);
void func_8001C140(uint8_t*, recomp_context*);
// Callees of the sources under test that no case reaches.
#define UNREACHED(name) void name(uint8_t*, recomp_context*) { std::_Exit(75); }
UNREACHED(func_80005114) UNREACHED(func_80014AA8) UNREACHED(func_8006F63C)
}

namespace {
using namespace wdc::dynamics;
constexpr uint32_t ram_bytes = 0x800000;
constexpr gpr car = address(0x80100000), section = address(0x80200000), lists = address(0x80210000);
std::vector<uint8_t> ram(ram_bytes), before;
uint8_t* rdram = ram.data();

struct Registers { gpr r4, r5 = 0, r6 = 0, r7 = 0; };
void run(recomp_func_t* function, Registers with) {
    recomp_context ctx{};
    ctx.r4 = with.r4; ctx.r5 = with.r5; ctx.r6 = with.r6; ctx.r7 = with.r7;
    ctx.r29 = address(0x80700000);
    function(rdram, &ctx);
}
// One segment with this many walls, all on mesh 0.
void walls(int count) {
    MEM_W(0x08, section) = 1;
    MEM_W(0x24, section) = lists;
    MEM_H(0x28 + 0x14, section) = 0;
    gpr at = lists;
    const auto put = [&](int value) { MEM_H(0, at) = value; at = ADD32(at, 2); };
    put(0);
    for (int i = 0; i < 2 * count; ++i) put(i);
    put(-1);
    put(-1);
}

const std::function<void()> refusals[] = {
    [] { run(func_80019F60, {car, 0}); },                                  // null source
    [] { run(func_80019F60, {address(0xA0100000), car}); },                // uncached
    [] { run(func_80019F60, {address(0x807FFFF8), car}); },                // runs past the end of RAM
    [] { run(func_8001A008, {address(0x80100002), car, car}); },           // misaligned output
    [] { run(func_80019D10, {car, car, address(0x807FFFE0)}); },           // truncated matrix
    [] { run(func_80019E20, {car, gpr(-1)}); },                            // negative size
    [] { run(func_80019E28, {car, 0xFF, 0x700001}); },                     // past the end of RAM
    [] { run(func_80019EC4, {car, section, gpr(-16)}); },
    [] { run(func_80019EC4, {car, address(0x807FFF00), 0x101}); },
    [] { run(func_80007550, {address(0x807FF000)}); },                     // truncated car record
    [] { MEM_W(0xA18, car) = 30; before = ram; run(func_80007550, {car}); }, // no such lap time
    [] { run(func_8001C034, {car, 0, 0}); },                               // null track section
    [] { walls(1); before = ram; run(func_8001C034, {car, section, gpr(-1)}); },
    [] { walls(1); MEM_W(contact_first, car) = 60; before = ram; run(func_8001C140, {car, section, 0}); },
};
// A segment with more walls than the ring holds: one lap of correction is not enough.
const std::function<void()> overfull[] = {
    [] { walls(51); run(func_8001C034, {car, section, 0}); },
    [] { walls(51); MEM_W(contact_first, car) = 49; run(func_8001C0B8, {car, section, 0}); },
};
}

int main(int argc, char** argv) {
    // Accepted: an empty range anywhere, the last bytes of RAM, and 50 walls.
    run(func_80019E20, {0, 0});
    run(func_80019EC4, {0, 0, 0});
    run(func_80019E28, {address(0x807FFFFF), 0x5A, 1});
    assert(MEM_BU(0, address(0x807FFFFF)) == 0x5A);
    walls(50);
    run(func_8001C034, {car, section, 0});
    assert(MEM_W(contact_end, car) == 0);
    walls(3);
    run(func_8001C034, {car, section, 0});
    assert(MEM_W(contact_end, car) == contact_capacity - 3);
    MEM_W(contact_end, car) = 0;

    if (argc < 2) return 0;
    if (!std::strcmp(argv[1], "count")) {
        std::printf("%zu\n", std::size(refusals) + std::size(overfull));
        return 0;
    }
    const size_t which = std::strtoul(argv[1], nullptr, 10);
    before = ram;
    if (which < std::size(refusals)) {
        std::signal(SIGABRT, [](int) { std::_Exit(ram == before ? 73 : 74); });
        refusals[which]();
    } else {
        std::signal(SIGABRT, [](int) { std::_Exit(73); });
        overfull[which - std::size(refusals)]();
    }
    return 0;
}
