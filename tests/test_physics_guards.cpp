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
void race_advance_car_clocks(uint8_t*, recomp_context*);
void memory_clear(uint8_t*, recomp_context*);
void memory_fill(uint8_t*, recomp_context*);
void wall_window_drop_front(uint8_t*, recomp_context*);
void wall_window_drop_back(uint8_t*, recomp_context*);
void wall_window_add_back(uint8_t*, recomp_context*);
// Callees of the sources under test that no case reaches.
#define UNREACHED(name) void name(uint8_t*, recomp_context*) { std::_Exit(75); }
UNREACHED(driver_start) UNREACHED(segments_cross) UNREACHED(sdk_rmonPrintf_empty)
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
    [] { run(vec3_copy, {car, 0}); },                                  // null source
    [] { run(vec3_copy, {address(0xA0100000), car}); },                // uncached
    [] { run(vec3_copy, {address(0x807FFFF8), car}); },                // runs past the end of RAM
    [] { run(vec3_add, {address(0x80100002), car, car}); },           // misaligned output
    [] { run(vec3_rotate, {car, car, address(0x807FFFE0)}); },           // truncated matrix
    [] { run(memory_clear, {car, gpr(-1)}); },                            // negative size
    [] { run(memory_fill, {car, 0xFF, 0x700001}); },                     // past the end of RAM
    [] { run(memory_copy, {car, section, gpr(-16)}); },
    [] { run(memory_copy, {car, address(0x807FFF00), 0x101}); },
    [] { run(race_advance_car_clocks, {address(0x807FF000)}); },                     // truncated car record
    [] { MEM_W(0xA18, car) = 30; before = ram; run(race_advance_car_clocks, {car}); }, // no such lap time
    [] { run(wall_window_drop_front, {car, 0, 0}); },                               // null track section
    [] { walls(1); before = ram; run(wall_window_drop_front, {car, section, gpr(-1)}); },
    [] { walls(1); MEM_W(contact_first, car) = 60; before = ram; run(wall_window_add_back, {car, section, 0}); },
};
// A segment with more walls than the ring holds: one lap of correction is not enough.
const std::function<void()> overfull[] = {
    [] { walls(51); run(wall_window_drop_front, {car, section, 0}); },
    [] { walls(51); MEM_W(contact_first, car) = 49; run(wall_window_drop_back, {car, section, 0}); },
};
}

int main(int argc, char** argv) {
    // Accepted: an empty range anywhere, the last bytes of RAM, and 50 walls.
    run(memory_clear, {0, 0});
    run(memory_copy, {0, 0, 0});
    run(memory_fill, {address(0x807FFFFF), 0x5A, 1});
    assert(MEM_BU(0, address(0x807FFFFF)) == 0x5A);
    walls(50);
    run(wall_window_drop_front, {car, section, 0});
    assert(MEM_W(contact_end, car) == 0);
    walls(3);
    run(wall_window_drop_front, {car, section, 0});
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
