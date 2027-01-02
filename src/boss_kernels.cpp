#include "boss_kernels.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <utility>

#if defined(__x86_64__)
#define WDC_BOSS_VECTORS 1
#include <immintrin.h>
#elif defined(__aarch64__)
#define WDC_BOSS_VECTORS 1
#include <arm_neon.h>
#endif

// For what the vector functions share with the others: a call would leave code
// for AVX2, and the processor is slow where the two kinds of code alternate.
#if defined(_MSC_VER) && !defined(__clang__)
#define WDC_BOSS_INLINE __forceinline
#else
#define WDC_BOSS_INLINE [[gnu::always_inline]] inline
#endif

namespace wdc::boss_kernels {
Clip to_clip(const Matrix& matrix, int32_t x, int32_t y, int32_t z) {
    const auto& m = matrix.at;
    Clip clip;
    for (int i = 0; i < 4; ++i) {
        // The ROM adds x last, and takes the lower half before x's upper half is in.
        const int64_t sum = m[3][i] + int64_t(m[1][i]) * y + int64_t(m[2][i]) * z + int64_t(m[0][i]) * x;
        clip.at[i] = halves(wrap(sum), wrap(sum - (int64_t(m[0][i] >> 16) * x << 16)));
    }
    return clip;
}

namespace {
// A projected point, as in src/game_polygons.h.
struct Projected {
    uint32_t words[4];
};

inline uint32_t fog_alpha(int32_t index) { return byte(fog_table_middle + uint32_t(std::clamp(index, -128, 127))); }

Projected project(const Projection& with, const Clip& point) {
    const auto& clip = point.at;
    const int32_t w = clip[3], whole_w = w >> 16;
    const int32_t inverse = reciprocal(int32_t(int64_t(w) * with.perspective >> 16));
    // A point behind the viewer divides by the nearest depth there is.
    const int32_t divisor = inverse < 0 ? join(0x7FFF, uint32_t(inverse)) : inverse;
    uint32_t screen[2];
    for (int i = 0; i < 2; ++i)
        screen[i] = uint16_t(clamp16(int32_t(with.center[i] + (int64_t(with.scale[i]) * multiply(clip[i], divisor) >> 32))));
    uint32_t outside = 0;
    for (int i = 0; i < 3; ++i) {
        const bool signs_differ = (clip[i] ^ w) < 0;
        const bool above = signs_differ ? w < 0 : clip[i] >= w, below = signs_differ ? int64_t(clip[i]) + w <= 0 : w < 0;
        outside |= uint32_t(above) << (4 + i) | uint32_t(below) << i;
    }
    const int32_t fog = clamp16(with.fog_offset + int32_t(int64_t(whole_w) * with.fog_factor >> 16));
    return {{screen[0] << 16 | screen[1], uint32_t(inverse), (uint32_t(clip[0]) & 0xFFFF0000) | uint32_t(clip[1]) >> 16,
                outside << 24 | fog_alpha(fog) << 16 | (uint32_t(whole_w) & 0xFFFF)}};
}

// Projects `count` points. The input starts at `from`, the output at `to`, both
// in the RSP's data memory.
void project_points(const Projection& with, uint32_t from, uint32_t to, uint32_t count) {
    // The microcode takes points in pairs, so an odd one brings the next along.
    for (uint32_t done = 0; done < count; done += 2) {
        const Projected pair[2] = {project(with, clip_at(with.matrix, from)), project(with, clip_at(with.matrix, from + 6))};
        for (uint32_t i = 0; i < 8; ++i) set_word(to + i * 4, pair[i / 4].words[i % 4]);
        from += 12;
        to += 32;
    }
}

inline int32_t upper(uint32_t pair) { return int32_t(pair) >> 16; }
inline int32_t lower(uint32_t pair) { return int16_t(pair); }

// The corners from top to bottom. Of two at one height, the later one comes
// first. A table, because no processor can predict the order.
struct Order { uint8_t top, middle, bottom; };
WDC_BOSS_INLINE Order sort_corners(const Corner (&corners)[3]) {
    static constexpr Order orders[8] = {{0, 1, 2}, {1, 0, 2}, {2, 0, 1}, {1, 2, 0}, {0, 2, 1}, {2, 1, 0}, {2, 0, 1}, {2, 1, 0}};
    const int32_t y[3] = {lower(corners[0].position), lower(corners[1].position), lower(corners[2].position)};
    return orders[int(y[0] >= y[1]) | int(y[0] >= y[2]) << 1 | int(y[1] >= y[2]) << 2];
}

// r, g, b, a, s, t, w and w again, in 16.16.
using Attributes = std::array<int32_t, 8>;

// How the attributes change over a triangle.
struct Gradient {
    int32_t middle_height, bottom_to_top; // dy of the middle corner, and minus dy of the bottom one
    int32_t bottom_width, middle_to_top;  // dx of the bottom corner, and minus dx of the middle one
    int32_t inverse_area, inverse_height;
    int32_t above; // from the scan line above the top corner down to it, u16
};

// W is relative to the nearest corner, which has the largest 1/depth.
inline Attributes attributes_of(const Corner& corner, int32_t w) {
    const auto times_w = [&](int32_t value) {
        const int64_t product = int64_t(value) * w;
        return halves(product, product);
    };
    const auto channel = [&](int shift) { return int32_t((corner.color >> shift & 0xFF) << 16 | 0x8000); };
    const int32_t one = times_w(0x7FFF);
    return {channel(24), channel(16), channel(8), channel(0), times_w(upper(corner.texture)), times_w(lower(corner.texture)), one, one};
}

// The attribute blocks of an RDP triangle from the three corners' attributes:
// the start and its changes along x, the long edge and y. 32 words.
void write_attributes(uint8_t* out, const Gradient& by, const Attributes& top, const Attributes& middle, const Attributes& bottom) {
    Attributes start, along_x, along_edge, along_y;
    for (int i = 0; i < 7; ++i) {
        const int32_t to_bottom = subtract(bottom[i], top[i]), to_middle = subtract(middle[i], top[i]);
        along_x[i] = multiply(int32_t((int64_t(to_bottom) * by.middle_height + int64_t(to_middle) * by.bottom_to_top) >> 16), by.inverse_area);
        along_y[i] = multiply(int32_t((int64_t(to_middle) * by.bottom_width + int64_t(to_bottom) * by.middle_to_top) >> 16), by.inverse_area);
        along_edge[i] = multiply(to_bottom, by.inverse_height);
        start[i] = subtract(top[i], int32_t(int64_t(along_edge[i]) * by.above >> 16));
    }
    for (Attributes* all : {&start, &along_x, &along_edge, &along_y}) (*all)[7] = (*all)[6];
    for (int block = 0; block < 2; ++block, out += 0x40) {
        for (int pair = 0; pair < 2; ++pair) {
            const int i = block * 4 + pair * 2;
            const auto put = [&](int at, const Attributes& from) {
                store32(out + at + pair * 4, (uint32_t(from[i]) & 0xFFFF0000) | uint32_t(from[i + 1]) >> 16);
                store32(out + at + 0x10 + pair * 4, uint32_t(from[i]) << 16 | (uint32_t(from[i + 1]) & 0xFFFF));
            };
            put(0x00, start);
            put(0x08, along_x);
            put(0x20, along_edge);
            put(0x28, along_y);
        }
    }
}

// The sizes of a triangle whose corners are in order. Its edges are M from
// top to middle, H from top to bottom and L from middle to bottom.
struct Sizes {
    int32_t middle_width, middle_height, long_width, long_height, low_width, low_height;
    int32_t middle_to_top, bottom_to_top; // across, and down
    int32_t area; // twice, and negative where the middle corner is on the left
    int32_t nearest;
};
WDC_BOSS_INLINE Sizes measure(const Corner& top, const Corner& middle, const Corner& bottom) {
    const int32_t top_x = upper(top.position), top_y = lower(top.position), middle_x = upper(middle.position), middle_y = lower(middle.position),
        bottom_x = upper(bottom.position), bottom_y = lower(bottom.position);
    Sizes of{middle_x - top_x, middle_y - top_y, bottom_x - top_x, bottom_y - top_y, bottom_x - middle_x, bottom_y - middle_y, top_x - middle_x, top_y - bottom_y, 0,
        std::max({int32_t(top.inverse), int32_t(middle.inverse), int32_t(bottom.inverse)})};
    // Differences of numbers in half the range of an s16 need no clamp.
    const auto outside_half = [](uint32_t position) { return position ^ position << 1; };
    if ((outside_half(top.position) | outside_half(middle.position) | outside_half(bottom.position)) & ~0x7FFF7FFFu) [[unlikely]]
        for (int32_t* size : {&of.middle_width, &of.middle_height, &of.long_width, &of.long_height, &of.low_width, &of.low_height, &of.middle_to_top, &of.bottom_to_top})
            *size = clamp16(*size);
    of.area = int32_t(uint32_t(of.middle_height * of.long_width) + uint32_t(of.bottom_to_top * of.middle_width));
    return of;
}
// Slopes of the edges and the inverses that come with them, as the microcode scales them.
struct Slopes {
    int32_t middle, long_edge, low;
    int32_t inverse_height, inverse_area;
};
constexpr int32_t scaled_height(int32_t inverse) { return int32_t(int64_t(inverse) * 8 >> 16); }

// Writes the edges and gives what the attributes need.
WDC_BOSS_INLINE Gradient write_edges(uint8_t* out, uint32_t command, const Corner& top, const Corner& middle, const Corner& bottom, const Sizes& of,
    const Slopes& slopes, const EdgeFactors& factors) {
    // The edges start on the scan line at or above the top corner.
    const int32_t fraction = top.position << 14 & 0xFFFF;
    const auto start_x = [&](int32_t slope, int32_t factor) {
        const int64_t sum = int64_t(upper(top.position)) * factor + (int64_t(slope) * -fraction >> 16);
        return halves(sum, sum - (int64_t(slope >> 16) * (-fraction >> 16) << 16));
    };
    store32(out + 0x00, (command | (uint32_t(of.area) >> 24 & 0x80)) << 16 | (bottom.position & 0xFFFF));
    store32(out + 0x04, middle.position << 16 | (top.position & 0xFFFF));
    store32(out + 0x08, uint32_t(upper(middle.position)) << 14);
    store32(out + 0x0C, uint32_t(slopes.low));
    store32(out + 0x10, uint32_t(start_x(slopes.long_edge, factors.long_edge)));
    store32(out + 0x14, uint32_t(slopes.long_edge));
    store32(out + 0x18, uint32_t(start_x(slopes.middle, factors.middle)));
    store32(out + 0x1C, uint32_t(slopes.middle));
    return {of.middle_height, of.bottom_to_top, of.long_width, of.middle_to_top,
        join(clamp16(int32_t(int64_t(slopes.inverse_area) * 8 >> 16)), uint32_t(slopes.inverse_area) * 8), slopes.inverse_height,
        fraction == 0x8000 ? 0x7FFF : fraction}; // negating twice in 16 bits
}
void write_triangle(uint8_t* out, uint32_t command, const Corner (&corners)[3], const EdgeFactors& factors) {
    const Order order = sort_corners(corners);
    const Corner &top = corners[order.top], &middle = corners[order.middle], &bottom = corners[order.bottom];
    const Sizes of = measure(top, middle, bottom);
    const auto slope = [](int32_t width, int32_t inverse) { return multiply(inverse, int32_t(uint32_t(width) << 14)); };
    const int32_t inverse_height = scaled_height(reciprocal(of.long_height));
    const Slopes slopes{slope(of.middle_width, scaled_height(reciprocal(of.middle_height))), slope(of.long_width, inverse_height),
        slope(of.low_width, scaled_height(reciprocal(of.low_height))), inverse_height, reciprocal(of.area)};
    const Gradient gradient = write_edges(out, command, top, middle, bottom, of, slopes, factors);
    const int32_t depth = reciprocal(of.nearest);
    const auto w = [&](const Corner& corner) { return multiply(int32_t(corner.inverse), depth); };
    write_attributes(out + 0x20, gradient, attributes_of(top, w(top)), attributes_of(middle, w(middle)), attributes_of(bottom, w(bottom)));
}

// Two rows of four columns: each is the sum of four products of a row of
// `left` and a column of `right`.
void multiply_rows(const int32_t (&left)[2][4], const Matrix& right, int32_t (&made)[2][4]) {
    for (int row = 0; row < 2; ++row) {
        for (int column = 0; column < 4; ++column) {
            // Each product is cut to 16.16 on its own, and the last one's
            // upper half comes after the lower half of the result is taken.
            int64_t sum = 0;
            for (int i = 0; i < 4; ++i) sum += int64_t(left[row][i]) * right.at[i][column] >> 16;
            const int64_t last = int64_t(left[row][3] >> 16) * (right.at[3][column] >> 16) << 16;
            made[row][column] = halves(wrap(sum), wrap(sum - last));
        }
    }
}

// The RSP's rounded product of two fractions.
inline int32_t fraction_times(int32_t a, int32_t b) { return clamp16(int32_t((int64_t(a) * b * 2 + 0x8000) >> 16)); }

void add_light(const Normals& normals, uint32_t light, int16_t (&shares)[8], int16_t (&lit)[16]) {
    for (uint32_t n = 0; n < 4; ++n) {
        int32_t share = 0;
        for (uint32_t i = 0; i < 3; ++i) {
            const int32_t part = fraction_times(normals.at[i][n], int8_t(byte(light + 0x18 + (n & 1) * 4 + i)) * 256);
            share = i == 0 ? part : clamp16(share + part);
        }
        shares[n] = int16_t(share);
        for (uint32_t i = 0; i < 4; ++i) {
            int16_t& sum = lit[n * 4 + i];
            sum = int16_t(clamp16(sum + std::max(fraction_times(byte(light + 8 + (n & 1) * 4 + i) << 7, share), 0)));
        }
    }
}

void mix_samples(const Mix& mix) {
    uint32_t target = mix.target, carry = mix.carry;
    int32_t position[8];
    std::copy_n(mix.position, 8, position);
    // A target beyond a multiple of 16 takes only the samples up to the next one.
    const int lanes = int(8 - (target & 15) / 2);
    for (int32_t left = mix.count;;) {
        for (int i = 0; i < lanes; ++i) {
            const uint32_t from = decoded + uint32_t(position[i & ~1] >> 16) * 2;
            const int32_t here = clamp16(half(from) + int32_t(carry >> i & 1)), next = half(from + 2);
            const int32_t sample = clamp16(here + int32_t(int64_t(clamp16(next - here)) * (position[i] & 0xFFFF) >> 16));
            const uint32_t to = target + uint32_t(i) * 2;
            set_half(to, clamp16(half(to) + int32_t(int64_t(sample) * mix.volume[i & 1] >> 16)));
        }
        if ((left -= 4) <= 0) return;
        carry = 0;
        const int32_t last = position[7];
        for (int i = 0; i < 8; ++i) position[i] = add(mix.step[i], last);
        target += 16;
    }
}

void decode_samples(const int8_t (&codes)[8], int scale, const int16_t (&factors)[2][8], int32_t before, int32_t last, int16_t (&made)[8]) {
    for (int i = 0; i < 8; ++i) {
        uint32_t residue = uint32_t(codes[i]) * 0x800;
        for (int j = 0; j < i; ++j) residue += uint32_t(codes[j] * factors[1][i - 1 - j]);
        const int64_t scaled = int64_t(int32_t(residue)) * int16_t(1u << scale);
        const uint32_t predicted = uint32_t(before * factors[0][i]) + uint32_t(last * factors[1][i]);
        made[i] = int16_t(high((int64_t(int32_t(predicted)) + join(high(scaled), uint32_t(scaled))) * 32));
    }
}

#ifdef WDC_BOSS_VECTORS
#include "boss_kernels_simd.h"
#endif
}

const Table scalar{boss_native::Kernels::Scalar, write_triangle, project_points, mix_samples, decode_samples, multiply_rows, add_light};
const Table* vectors() {
#if defined(__x86_64__)
    static const bool usable = (__builtin_cpu_init(), __builtin_cpu_supports("avx2") != 0);
    return usable ? &vector_kernels : nullptr;
#elif defined(WDC_BOSS_VECTORS)
    return &vector_kernels;
#else
    return nullptr;
#endif
}
}
