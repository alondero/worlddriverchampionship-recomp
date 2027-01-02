#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>

// The RSP's fixed point arithmetic, for src/boss_native.cpp. A 16.16 number is
// an int32_t here; the RSP keeps its halves in two vectors and works on each
// half with its own saturation, which only shows when a result is out of range.
namespace wdc::boss_fixed {
constexpr int32_t clamp16(int32_t value) { return std::clamp(value, -0x8000, 0x7FFF); }
constexpr int32_t join(int32_t upper, uint32_t lower) { return int32_t(uint32_t(upper) << 16 | (lower & 0xFFFF)); }
constexpr bool fits(int64_t value) { return value == int32_t(value); }

// The accumulator has 48 bits. Its upper 32 give a result's upper half, clamped
// to 16 bits. The lower half is the lowest 16 bits, or the end of the range
// when the accumulator does not fit in 32.
constexpr int64_t wrap(int64_t accumulator) { return int64_t(uint64_t(accumulator) << 16) >> 16; }
constexpr int32_t high(int64_t accumulator) { return int32_t(std::clamp<int64_t>(accumulator >> 16, -0x8000, 0x7FFF)); }
constexpr uint32_t low(int64_t accumulator) {
    return fits(accumulator) ? uint32_t(accumulator) & 0xFFFF : accumulator < 0 ? 0 : 0xFFFF;
}
// A result whose halves are taken at two moments.
constexpr int32_t halves(int64_t for_upper, int64_t for_lower) {
    if (fits(for_upper) && fits(for_lower)) [[likely]] return join(int32_t(for_upper) >> 16, uint32_t(for_lower));
    return join(high(for_upper), low(for_lower));
}

// a * b. The microcode takes the lower half before it adds the product of the upper halves.
constexpr int32_t multiply(int32_t a, int32_t b) {
    const int64_t product = int64_t(a) * b >> 16;
    return halves(product, product - (int64_t(a >> 16) * (b >> 16) << 16));
}
// a + b and a - b: the lower half wraps, the upper half takes its carry and is clamped.
constexpr int32_t add(int32_t a, int32_t b) {
    const int64_t sum = int64_t(a) + b;
    return fits(sum) ? int32_t(sum) : join(high(sum), uint32_t(sum));
}
constexpr int32_t subtract(int32_t a, int32_t b) {
    const int64_t difference = int64_t(a) - b;
    return fits(difference) ? int32_t(difference) : join(high(difference), uint32_t(difference));
}

// The RSP's estimates of 1/x and 1/sqrt(x), from tables of 512 entries. The
// tables are those of the runtime (lib/N64ModernRuntime/librecomp/src/rsp.cpp),
// with the leading one in place.
using Estimates = std::array<uint32_t, 512>;
constexpr Estimates reciprocals = [] {
    Estimates table{};
    table[0] = 0x1FFFFu << 14;
    for (uint64_t i = 1; i < 512; ++i) table[i] = (0x10000u | (((uint64_t(1) << 34) / (i + 512) + 1) >> 8 & 0xFFFF)) << 14;
    return table;
}();
constexpr Estimates inverse_square_roots = [] {
    Estimates table{};
    for (uint64_t i = 0; i < 512; ++i) {
        const uint64_t value = (i + 512) >> (i & 1);
        uint64_t root = 1 << 17; // the largest below 2^22 / sqrt(value)
        for (uint64_t step = 1 << 16; step != 0; step >>= 1)
            if (value * (root + step) * (root + step) < uint64_t(1) << 44) root += step;
        table[i] = (0x10000u | (root >> 1 & 0xFFFF)) << 14;
    }
    return table;
}();

template <bool root>
inline int32_t estimate(int32_t input) {
    if (input == -0x8000) [[unlikely]] return int32_t(0xFFFF0000);
    // No branch for 0, which gives the largest number: level edges come at random.
    const int32_t of_zero = -int32_t(input == 0) & 0x7FFFFFFF;
    const int32_t sign = input >> 31;
    const uint32_t magnitude = uint32_t(input ^ sign) + (input > -0x8000 ? uint32_t(sign) & 1 : 0);
    const int shift = std::countl_zero(magnitude | 1);
    const uint32_t index = magnitude << shift >> 22 & 0x1FF;
    if constexpr (root) return (int32_t(inverse_square_roots[(index & 0x1FE) | uint32_t(shift & 1)] >> ((31 - shift) >> 1)) ^ sign) | of_zero;
    else return (int32_t(reciprocals[index] >> (31 - shift)) ^ sign) | of_zero;
}
inline int32_t reciprocal(int32_t input) { return estimate<false>(input); }
inline int32_t inverse_square_root(int32_t input) { return estimate<true>(input); }
}
