#pragma once
#include "boss_fixed.h"
#include "boss_native.h"
#include <cstdint>
#include <cstring>

// The parts of the native BOSS (src/boss_native.cpp) that take its time, each
// written once in plain C++ and once with vectors. Graphics worker.
extern uint8_t dmem[]; // librecomp's: the 4 KiB, word-swapped

namespace wdc::boss_kernels {
using namespace wdc::boss_fixed;

// Memory keeps each big-endian word as one host word.
inline uint32_t load32(const uint8_t* at) {
    uint32_t value;
    std::memcpy(&value, at, sizeof(value));
    return value;
}
inline void store32(uint8_t* at, uint32_t value) { std::memcpy(at, &value, sizeof(value)); }

// The RSP's data memory, whose addresses wrap at 4 KiB. Words and halfwords are aligned.
inline uint32_t word(uint32_t at) { return load32(dmem + (at & 0xFFC)); }
inline void set_word(uint32_t at, uint32_t value) { store32(dmem + (at & 0xFFC), value); }
inline int32_t half(uint32_t at) {
    int16_t value;
    std::memcpy(&value, dmem + ((at & 0xFFE) ^ 2), sizeof(value));
    return value;
}
inline void set_half(uint32_t at, int32_t value) {
    const auto stored = int16_t(value);
    std::memcpy(dmem + ((at & 0xFFE) ^ 2), &stored, sizeof(stored));
}
inline uint8_t& byte(uint32_t at) { return dmem[(at & 0xFFF) ^ 3]; }

// A matrix for row vectors in 16.16. In memory the upper halves of all 16
// numbers come first, then the lower halves.
struct Matrix {
    int32_t at[4][4];
};

// What every point of a transform shares.
struct Projection {
    Matrix matrix;
    int32_t scale[2], center[2]; // x and y: 16.16 with the perspective scale, whole quarter pixels
    uint32_t perspective;        // u16 fraction that brings 1/w into range
    int32_t fog_offset;
    uint32_t fog_factor;
};
constexpr uint32_t fog_table_middle = 0x7B0; // u8[256] in the data memory

// Corners of a triangle, as in a packet of src/game_polygons.h.
struct Corner {
    uint32_t position, color, texture, inverse; // s16 x, y; RGBA; s16 s, t; 1/depth
};
// What a carry that an earlier command left does to a bucket list's
// triangles: one added to 0x4000, the factor that turns quarter pixels into
// 16.16, where the edges M and H start.
struct EdgeFactors {
    int32_t middle = 0x4000, long_edge = 0x4000;
};
constexpr uint32_t triangle_bytes = 0xA0;

// A stereo mix of `count` samples of a decoded voice, four at a time. Each of
// the eight halfwords of four stereo samples has its own 16.16 position and step.
struct Mix {
    uint32_t target;            // in the data memory
    int32_t count;
    int32_t volume[2];          // u16, left and right
    int32_t step[8], position[8];
    uint32_t carry;             // a bit for each halfword: one is added to its first sample
};
constexpr uint32_t decoded = 0x030; // s16 samples of the voice, in the data memory

// Four points' normals, a component at a time: s8 * 256, each list twice.
struct Normals {
    int16_t at[3][8];
};

struct Table {
    boss_native::Kernels kind;
    // Writes the RDP's shaded and textured triangle.
    void (*triangle)(uint8_t* out, uint32_t command, const Corner (&corners)[3], const EdgeFactors& factors);
    // Projects points of three s16 from `from` to the points of
    // src/game_polygons.h at `to`, both in the data memory. An odd count brings one more along.
    void (*points)(const Projection& with, uint32_t from, uint32_t to, uint32_t count);
    void (*mix)(const Mix& mix);
    // Eight samples from the sample codes and the two samples before them.
    void (*decode)(const int8_t (&codes)[8], int scale, const int16_t (&factors)[2][8], int32_t before, int32_t last, int16_t (&made)[8]);
    // Two rows of the product of two matrices.
    void (*rows)(const int32_t (&left)[2][4], const Matrix& right, int32_t (&made)[2][4]);
    // Adds a light to four points' colors, s16[4] each. Gives each point's share of its
    // direction in the first four of `shares`. The light is in the data memory, see Processor::turn_lights().
    void (*light)(const Normals& normals, uint32_t light, int16_t (&shares)[8], int16_t (&lit)[16]);
};
extern const Table scalar;
// The vectors of this processor, or null.
const Table* vectors();

// A point before the division by w: x, y, z and w in 16.16.
struct Clip {
    int32_t at[4];
};
Clip to_clip(const Matrix& matrix, int32_t x, int32_t y, int32_t z);
// A point of three s16 in the data memory.
inline Clip clip_at(const Matrix& matrix, uint32_t from) { return to_clip(matrix, half(from), half(from + 2), half(from + 4)); }
}
