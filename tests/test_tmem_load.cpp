// Loads into the RDP's texture memory and the texture hash cache, against a
// byte-by-byte model and the hasher itself.
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>

#define XXH_INLINE_ALL
#include "xxHash/xxh3.h"

constexpr uint8_t G_IM_SIZ_4b = 0, G_IM_SIZ_8b = 1, G_IM_SIZ_16b = 2, G_IM_SIZ_32b = 3, G_IM_FMT_RGBA = 0;
struct LoadTile {
    uint16_t line, tmem;
    uint8_t siz, fmt, palette;
};
#include "common/rt64_tmem_hash_cache.h"
#include "common/rt64_tmem_load.h"

namespace {
using Memory = std::array<uint8_t, 4096>;
void require(bool condition, const char* message) {
    if (condition) return;
    std::fprintf(stderr, "%s\n", message);
    std::exit(1);
}

template <bool RGBA32, bool TLUT>
void check_load(const std::vector<uint8_t>& rdram, const Memory& before, uint32_t source) {
    const auto guest = [&](uint32_t offset) { return rdram[(source + (TLUT ? offset & 1 : offset)) ^ 3]; };
    for (uint32_t address : {0u, 4u, 8u, 2040u, 2044u, 4088u}) {
        // 32-bit texels fill half a word in each half of TMEM.
        if (RGBA32 ? address >= 2048 : address % 8 != 0) continue;
        for (uint32_t flip : {0u, 4u}) {
            auto expected = before, actual = before;
            for (uint32_t i = 0; i < 8; ++i) {
                // 32-bit texels keep red and green in the lower half of TMEM, blue and alpha in the upper.
                const uint32_t to = RGBA32 ? ((address + (i >> 2) * 2 + (i & 1)) ^ flip) | (i & 2 ? 2048u : 0u) : (address + i) ^ flip;
                expected[to] = guest(i);
            }
            RT64::loadWord<RGBA32, TLUT>(actual.data(), address, flip, rdram.data(), source);
            require(actual == expected, "a TMEM load differs from the byte model");
        }
    }
}
}

int main() {
    std::minstd_rand random(99);
    std::vector<uint8_t> rdram(256);
    Memory memory;
    for (auto& byte : rdram) byte = uint8_t(random());
    for (auto& byte : memory) byte = uint8_t(random());
    for (uint32_t source = 64; source < 80; ++source) {
        check_load<false, false>(rdram, memory, source);
        check_load<true, false>(rdram, memory, source);
        check_load<false, true>(rdram, memory, source);
        check_load<true, true>(rdram, memory, source);
    }

    // The cache must agree with the hasher after any change of TMEM. One source
    // hint for everything makes different contents meet in one entry.
    RT64::TMEMHashCache cache;
    constexpr std::array<uint16_t, 10> sizes{1, 2, 3, 5, 8, 16, 31, 32, 64, 100};
    for (unsigned round = 0; round < 30000; ++round) {
        LoadTile tile{};
        tile.siz = uint8_t(random() % 4);
        tile.fmt = uint8_t(random() % 2);
        tile.palette = uint8_t(random() % 16);
        tile.line = uint16_t(random() % 21); // 0 repeats one row
        tile.tmem = uint16_t(random() % 4 ? 0 : random() % 512);
        const uint16_t width = sizes[random() % sizes.size()], height = sizes[random() % sizes.size()];
        const uint32_t tlut = random() % 2 * 2;
        if (RT64::TMEMHasher::requiresRawTMEM(tile, width, height)) continue;
        const auto check = [&] {
            const auto expected = RT64::TMEMHasher::hash(memory.data(), tile, width, height, tlut, RT64::TMEMHasher::CurrentHashVersion);
            return cache.hash(memory.data(), tile, width, height, tlut, 1) == expected;
        };
        require(check() && check(), "the cache gave another hash than the hasher");
        // Single bytes find a read that the cache does not compare.
        for (unsigned change = 0; change < 12; ++change) {
            memory[random() % memory.size()] ^= uint8_t(random() % 255 + 1);
            require(check(), "the cache missed a change of TMEM");
        }
    }
    std::puts("TMEM loads and hash cache passed");
}
