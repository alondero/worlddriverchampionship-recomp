#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_memory.h"
#include <cmath>
#include <initializer_list>

// The game's hand-written vector and matrix routines. A vector is float32[3],
// a flat vector float32[2], a matrix float32[4][4] of rows that multiply on the
// right of a row vector, with the translation in the last row. Arguments are
// guest pointers, output first; every input is read before the output is
// written, so they may be the same object. Floats after a pointer come in
// general registers. All are leaves, called from any guest thread. A range that
// is misaligned or outside cached RAM stops the game before anything is written.
//
// In the ROM an in-place variant shifts its arguments along and falls into the
// general routine; both are listed under one description here. The square root
// after each squared length belongs to the port's own wdc_length and
// wdc_distance routines (src/guest_math.cpp), whose ROM entries return into it.
// The code after vec2_copy, vec2_add, math_table_cosine and matrix_set_identity
// has no caller, branch or table entry in the ROM and is not recovered.
namespace {
using wdc::guest::load_float, wdc::guest::store_float;
using layout::Vec3, layout::Matrix;

// A matrix in the RSP's form: s16[4][4] integer parts, then the fractions.
constexpr int rsp_position = 0x18, rsp_fractions = 0x20;

float real(gpr bits) { return std::bit_cast<float>(uint32_t(bits)); }

template <int Size> struct Vector {
    float at[Size];
    float operator[](int i) const { return at[i]; }
};
template <int Size> Vector<Size> load(const uint8_t* rdram, gpr from) {
    wdc_require_guest_range(from, Size * 4, 4);
    Vector<Size> v;
    for (int i = 0; i < Size; ++i) v.at[i] = load_float(rdram, from, i * 4);
    return v;
}
// Stores value(i) for each component, all computed first.
template <int Size, typename Value> void store(uint8_t* rdram, gpr to, Value value) {
    wdc_require_guest_range(to, Size * 4, 4);
    Vector<Size> v;
    for (int i = 0; i < Size; ++i) v.at[i] = value(i);
    for (int i = 0; i < Size; ++i) store_float(rdram, to, i * 4, v[i]);
}

template <int Size> void negate(uint8_t* rdram, gpr out, gpr from) {
    const auto a = load<Size>(rdram, from);
    store<Size>(rdram, out, [&](int i) { return -a[i]; });
}
template <int Size> void add(uint8_t* rdram, gpr out, gpr first, gpr second) {
    const auto a = load<Size>(rdram, first), b = load<Size>(rdram, second);
    store<Size>(rdram, out, [&](int i) { return a[i] + b[i]; });
}
template <int Size> void subtract(uint8_t* rdram, gpr out, gpr first, gpr second) {
    const auto a = load<Size>(rdram, first), b = load<Size>(rdram, second);
    store<Size>(rdram, out, [&](int i) { return a[i] - b[i]; });
}
template <int Size> void add_scaled(uint8_t* rdram, gpr out, gpr first, gpr second, float factor) {
    const auto a = load<Size>(rdram, first), b = load<Size>(rdram, second);
    store<Size>(rdram, out, [&](int i) { return a[i] + b[i] * factor; });
}
template <int Size> void scale(uint8_t* rdram, gpr out, gpr from, float factor) {
    const auto a = load<Size>(rdram, from);
    store<Size>(rdram, out, [&](int i) { return a[i] * factor; });
}
// `second` when the factor is 0, `first` when it is 1.
template <int Size> void blend(uint8_t* rdram, gpr out, gpr first, gpr second, float factor) {
    const auto a = load<Size>(rdram, first), b = load<Size>(rdram, second);
    store<Size>(rdram, out, [&](int i) { return (a[i] - b[i]) * factor + b[i]; });
}
template <int Size> float dot(const Vector<Size>& a, const Vector<Size>& b) {
    float sum = a[0] * b[0];
    for (int i = 1; i < Size; ++i) sum = sum + a[i] * b[i];
    return sum;
}
// Unit vector; a zero vector gives the last axis.
template <int Size> void normalize(uint8_t* rdram, gpr out, const Vector<Size>& a) {
    const float squared = dot(a, a);
    if (squared != 0.0f) {
        const float factor = 1.0f / std::sqrt(squared);
        store<Size>(rdram, out, [&](int i) { return a[i] * factor; });
    } else {
        store<Size>(rdram, out, [&](int i) { return i == Size - 1 ? 1.0f : 0.0f; });
    }
}
template <int Size> Vector<Size> between(const uint8_t* rdram, gpr from, gpr to) {
    const auto a = load<Size>(rdram, from), b = load<Size>(rdram, to);
    Vector<Size> v;
    for (int i = 0; i < Size; ++i) v.at[i] = b[i] - a[i];
    return v;
}

void fill(uint8_t* rdram, gpr to, int value, int32_t bytes) {
    // The ROM never ends on a negative size either. An empty range may be anywhere.
    if (bytes != 0) wdc_require_guest_range(to, uint32_t(bytes));
    for (int32_t i = 0; i < bytes; ++i) MEM_B(i, to) = int8_t(value);
}

// Sine from a quarter-wave table of 257 steps. Adding 1.5 * 2^23 leaves the
// angle in 4096ths of a turn in the low bits of the float: bit 11 is the half
// turn, bit 10 the falling quarter, and the rest an index that drops two bits.
// `bias` also carries the phase.
float table_sine(const uint8_t* rdram, float angle, float bias) {
    const uint32_t steps = std::bit_cast<uint32_t>(angle * 651.8986f + bias);
    const uint32_t falling = steps & 0x400, offset = steps & 0x3FC;
    const float value = load_float(rdram, globals::quarter_wave, falling ? falling - offset : offset);
    return steps & 0x800 ? -value : value;
}
}

// vec3_rotate(out, vector, matrix): rotates by a matrix.
extern "C" void vec3_rotate(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Vec3::bytes, 4);
    wdc_require_guest_range(ctx->r6, Matrix::bytes, 4);
    const gpr out = ctx->r4, matrix = ctx->r6;
    const auto v = load<3>(rdram, ctx->r5);
    for (int i = 0; i < Vec3::bytes; i += 4) // the ROM stores each component before it reads the next column
        store_float(rdram, out, i, v[0] * load_float(rdram, matrix, i) + v[1] * load_float(rdram, matrix, Matrix::left + i)
            + v[2] * load_float(rdram, matrix, Matrix::up + i));
}

// vec3_rotate_back(out, vector, matrix): rotates by a matrix's inverse.
extern "C" void vec3_rotate_back(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Vec3::bytes, 4);
    const gpr out = ctx->r4, matrix = ctx->r6;
    const auto v = load<3>(rdram, ctx->r5);
    for (int i = 0; i < 3; ++i) {
        const auto row = load<3>(rdram, ADD32(matrix, i * Matrix::row_bytes));
        store_float(rdram, out, i * 4, dot(v, row));
    }
}

// memory_clear(to, bytes) clears memory; memory_fill(to, value, bytes)
// fills it and returns `to`.
extern "C" void memory_clear(uint8_t* rdram, recomp_context* ctx) {
    fill(rdram, ctx->r4, 0, ctx->r5);
    ctx->r2 = ctx->r4;
}
extern "C" void memory_fill(uint8_t* rdram, recomp_context* ctx) {
    fill(rdram, ctx->r4, ctx->r5, ctx->r6);
    ctx->r2 = ctx->r4;
}

// memory_copy(to, from, bytes): copies forwards, 16 bytes at a time and
// then the rest, at any alignment. Returns `to`.
extern "C" void memory_copy(uint8_t* rdram, recomp_context* ctx) {
    const gpr to = ctx->r4, from = ctx->r5;
    const int32_t bytes = ctx->r6, blocks = bytes & ~15;
    if (bytes != 0) {
        wdc_require_guest_range(to, uint32_t(bytes));
        wdc_require_guest_range(from, uint32_t(bytes));
    }
    int32_t offset = 0;
    for (; offset != blocks; offset += 16) {
        int32_t words[4];
        for (int i = 0; i < 4; ++i) words[i] = wdc::guest::load_unaligned(rdram, from, offset + 4 * i);
        for (int i = 0; i < 4; ++i) wdc::guest::store_unaligned(rdram, to, offset + 4 * i, words[i]);
    }
    for (; offset != bytes; ++offset) MEM_B(offset, to) = MEM_B(offset, from);
    ctx->r2 = to;
}

// vec3_copy(out, source): copies a vector.
extern "C" void vec3_copy(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Vec3::bytes, 4);
    wdc_require_guest_range(ctx->r5, Vec3::bytes, 4);
    wdc::guest::copy_words(rdram, ctx->r4, ctx->r5, Vec3::bytes);
}
// vec3_set(out, x, y, z)
extern "C" void vec3_set(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Vec3::bytes, 4);
    MEM_W(Vec3::x, ctx->r4) = ctx->r5;
    MEM_W(Vec3::y, ctx->r4) = ctx->r6;
    MEM_W(Vec3::z, ctx->r4) = ctx->r7;
}

// vec3_negate_in_place(vector), vec3_negate(out, vector): negate.
extern "C" void vec3_negate_in_place(uint8_t* rdram, recomp_context* ctx) {
    negate<3>(rdram, ctx->r4, ctx->r4);
}
extern "C" void vec3_negate(uint8_t* rdram, recomp_context* ctx) {
    negate<3>(rdram, ctx->r4, ctx->r5);
}

// vec3_length_squared(vector): length squared, in f0.
extern "C" void vec3_length_squared(uint8_t* rdram, recomp_context* ctx) {
    const auto a = load<3>(rdram, ctx->r4);
    ctx->f0.fl = dot(a, a);
}

// vec3_add_in_place(a, b), vec3_add(out, a, b): a + b.
extern "C" void vec3_add_in_place(uint8_t* rdram, recomp_context* ctx) {
    add<3>(rdram, ctx->r4, ctx->r4, ctx->r5);
}
extern "C" void vec3_add(uint8_t* rdram, recomp_context* ctx) {
    add<3>(rdram, ctx->r4, ctx->r5, ctx->r6);
}

// vec3_add_scaled_in_place(a, b, factor), vec3_add_scaled(out, a, b, factor): a + b * factor.
extern "C" void vec3_add_scaled_in_place(uint8_t* rdram, recomp_context* ctx) {
    add_scaled<3>(rdram, ctx->r4, ctx->r4, ctx->r5, real(ctx->r6));
}
extern "C" void vec3_add_scaled(uint8_t* rdram, recomp_context* ctx) {
    add_scaled<3>(rdram, ctx->r4, ctx->r5, ctx->r6, real(ctx->r7));
}

// vec3_dot(a, b): dot product, in f0.
extern "C" void vec3_dot(uint8_t* rdram, recomp_context* ctx) {
    ctx->f0.fl = dot(load<3>(rdram, ctx->r4), load<3>(rdram, ctx->r5));
}

// vec3_subtract_in_place(a, b), vec3_subtract(out, a, b): a - b.
extern "C" void vec3_subtract_in_place(uint8_t* rdram, recomp_context* ctx) {
    subtract<3>(rdram, ctx->r4, ctx->r4, ctx->r5);
}
extern "C" void vec3_subtract(uint8_t* rdram, recomp_context* ctx) {
    subtract<3>(rdram, ctx->r4, ctx->r5, ctx->r6);
}

// vec3_divide_in_place(vector, divisor), vec3_divide(out, vector, divisor):
// divide, by multiplying with the reciprocal.
extern "C" void vec3_divide_in_place(uint8_t* rdram, recomp_context* ctx) {
    scale<3>(rdram, ctx->r4, ctx->r4, 1.0f / real(ctx->r5));
}
extern "C" void vec3_divide(uint8_t* rdram, recomp_context* ctx) {
    scale<3>(rdram, ctx->r4, ctx->r5, 1.0f / real(ctx->r6));
}

// vec3_scale_in_place(vector, factor), vec3_scale(out, vector, factor): multiply.
extern "C" void vec3_scale_in_place(uint8_t* rdram, recomp_context* ctx) {
    scale<3>(rdram, ctx->r4, ctx->r4, real(ctx->r5));
}
extern "C" void vec3_scale(uint8_t* rdram, recomp_context* ctx) {
    scale<3>(rdram, ctx->r4, ctx->r5, real(ctx->r6));
}

// vec3_cross(out, a, b): cross product a x b.
extern "C" void vec3_cross(uint8_t* rdram, recomp_context* ctx) {
    const auto a = load<3>(rdram, ctx->r5), b = load<3>(rdram, ctx->r6);
    store<3>(rdram, ctx->r4, [&](int i) {
        const int j = (i + 1) % 3, k = (i + 2) % 3;
        return a[j] * b[k] - a[k] * b[j];
    });
}

// vec3_midpoint(out, a, b): the middle of a and b. vec3_blend(out, a, b,
// factor): from b at 0 to a at 1.
extern "C" void vec3_midpoint(uint8_t* rdram, recomp_context* ctx) {
    blend<3>(rdram, ctx->r4, ctx->r5, ctx->r6, 0.5f);
}
extern "C" void vec3_blend(uint8_t* rdram, recomp_context* ctx) {
    blend<3>(rdram, ctx->r4, ctx->r5, ctx->r6, real(ctx->r7));
}

// vec3_distance_squared(a, b): distance squared, in f0.
extern "C" void vec3_distance_squared(uint8_t* rdram, recomp_context* ctx) {
    const auto v = between<3>(rdram, ctx->r4, ctx->r5);
    ctx->f0.fl = dot(v, v);
}

// vec3_direction_between(out, from, to): the direction from one point to another.
// vec3_normalize_in_place(vector), vec3_normalize(out, vector): the direction of a vector.
extern "C" void vec3_direction_between(uint8_t* rdram, recomp_context* ctx) {
    normalize(rdram, ctx->r4, between<3>(rdram, ctx->r5, ctx->r6));
}
extern "C" void vec3_normalize_in_place(uint8_t* rdram, recomp_context* ctx) {
    normalize(rdram, ctx->r4, load<3>(rdram, ctx->r4));
}
extern "C" void vec3_normalize(uint8_t* rdram, recomp_context* ctx) {
    normalize(rdram, ctx->r4, load<3>(rdram, ctx->r5));
}

// Flat vectors: the same operations in the same order.
// vec2_copy(out, source): copies.
extern "C" void vec2_copy(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, 8, 4);
    wdc_require_guest_range(ctx->r5, 8, 4);
    const int32_t x = MEM_W(Vec3::x, ctx->r5), y = MEM_W(Vec3::y, ctx->r5);
    MEM_W(Vec3::x, ctx->r4) = x;
    MEM_W(Vec3::y, ctx->r4) = y;
}
// vec2_negate(vector): negates.
extern "C" void vec2_negate(uint8_t* rdram, recomp_context* ctx) {
    negate<2>(rdram, ctx->r4, ctx->r4);
}
// vec2_add_in_place(a, b), vec2_add(out, a, b): a + b.
extern "C" void vec2_add_in_place(uint8_t* rdram, recomp_context* ctx) {
    add<2>(rdram, ctx->r4, ctx->r4, ctx->r5);
}
extern "C" void vec2_add(uint8_t* rdram, recomp_context* ctx) {
    add<2>(rdram, ctx->r4, ctx->r5, ctx->r6);
}
// vec2_add_scaled(out, a, b, factor): a + b * factor.
extern "C" void vec2_add_scaled(uint8_t* rdram, recomp_context* ctx) {
    add_scaled<2>(rdram, ctx->r4, ctx->r5, ctx->r6, real(ctx->r7));
}
// vec2_subtract_in_place(a, b), vec2_subtract(out, a, b): a - b.
extern "C" void vec2_subtract_in_place(uint8_t* rdram, recomp_context* ctx) {
    subtract<2>(rdram, ctx->r4, ctx->r4, ctx->r5);
}
extern "C" void vec2_subtract(uint8_t* rdram, recomp_context* ctx) {
    subtract<2>(rdram, ctx->r4, ctx->r5, ctx->r6);
}
// vec2_divide(vector, divisor): divides.
extern "C" void vec2_divide(uint8_t* rdram, recomp_context* ctx) {
    scale<2>(rdram, ctx->r4, ctx->r4, 1.0f / real(ctx->r5));
}
// vec2_scale_in_place(vector, factor), vec2_scale(out, vector, factor): multiply.
extern "C" void vec2_scale_in_place(uint8_t* rdram, recomp_context* ctx) {
    scale<2>(rdram, ctx->r4, ctx->r4, real(ctx->r5));
}
extern "C" void vec2_scale(uint8_t* rdram, recomp_context* ctx) {
    scale<2>(rdram, ctx->r4, ctx->r5, real(ctx->r6));
}
// vec2_dot(a, b): dot product, in f0.
extern "C" void vec2_dot(uint8_t* rdram, recomp_context* ctx) {
    ctx->f0.fl = dot(load<2>(rdram, ctx->r4), load<2>(rdram, ctx->r5));
}
// vec2_cross(a, b): cross product, in f0. Positive when b is to the left of a.
extern "C" void vec2_cross(uint8_t* rdram, recomp_context* ctx) {
    const auto a = load<2>(rdram, ctx->r4), b = load<2>(rdram, ctx->r5);
    ctx->f0.fl = a[0] * b[1] - a[1] * b[0];
}
// vec2_midpoint(out, a, b): the middle. vec2_blend(out, a, b, factor):
// from b at 0 to a at 1.
extern "C" void vec2_midpoint(uint8_t* rdram, recomp_context* ctx) {
    blend<2>(rdram, ctx->r4, ctx->r5, ctx->r6, 0.5f);
}
extern "C" void vec2_blend(uint8_t* rdram, recomp_context* ctx) {
    blend<2>(rdram, ctx->r4, ctx->r5, ctx->r6, real(ctx->r7));
}
// vec2_direction_between(out, from, to), vec2_normalize_in_place(vector), vec2_normalize(out,
// vector): directions.
extern "C" void vec2_direction_between(uint8_t* rdram, recomp_context* ctx) {
    normalize(rdram, ctx->r4, between<2>(rdram, ctx->r5, ctx->r6));
}
extern "C" void vec2_normalize_in_place(uint8_t* rdram, recomp_context* ctx) {
    normalize(rdram, ctx->r4, load<2>(rdram, ctx->r4));
}
extern "C" void vec2_normalize(uint8_t* rdram, recomp_context* ctx) {
    normalize(rdram, ctx->r4, load<2>(rdram, ctx->r5));
}
// vec2_length_squared(vector): length squared, in f0.
extern "C" void vec2_length_squared(uint8_t* rdram, recomp_context* ctx) {
    const auto a = load<2>(rdram, ctx->r4);
    ctx->f0.fl = dot(a, a);
}
// vec2_turn_left(out, vector): turns 90 degrees left. vec2_turn_right: right.
extern "C" void vec2_turn_left(uint8_t* rdram, recomp_context* ctx) {
    const auto a = load<2>(rdram, ctx->r5);
    store<2>(rdram, ctx->r4, [&](int i) { return i == 0 ? -a[1] : a[0]; });
}
extern "C" void vec2_turn_right(uint8_t* rdram, recomp_context* ctx) {
    const auto a = load<2>(rdram, ctx->r5);
    store<2>(rdram, ctx->r4, [&](int i) { return i == 0 ? a[1] : -a[0]; });
}

// math_table_sine(angle in f12): sine, in f0. math_table_cosine: cosine. Radians,
// to 1/1024 of a turn.
extern "C" void math_table_sine(uint8_t* rdram, recomp_context* ctx) {
    ctx->f0.fl = table_sine(rdram, ctx->f12.fl, 12582912.0f);
}
extern "C" void math_table_cosine(uint8_t* rdram, recomp_context* ctx) {
    ctx->f0.fl = table_sine(rdram, ctx->f12.fl, 12582912.0f + 1024.0f);
}

// matrix_to_rsp(matrix, out): the RSP's form of a matrix, 16.16 fixed
// point: 16 integer halves, then 16 fractional halves.
extern "C" void matrix_to_rsp(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Matrix::bytes, 4);
    wdc_require_guest_range(ctx->r5, Matrix::bytes, 4);
    const gpr matrix = ctx->r4, out = ctx->r5;
    const auto fixed = [&](int i) { return int32_t(int64_t(std::nearbyint(load_float(rdram, matrix, 4 * i) * 65536.0f))); };
    for (int i = 0; i < 16; i += 2) {
        const int32_t first = fixed(i), second = fixed(i + 1);
        MEM_H(rsp_fractions + i * 2, out) = first;
        MEM_H(rsp_fractions + (i + 1) * 2, out) = second;
        MEM_H(i * 2, out) = first >> 16;
        MEM_H((i + 1) * 2, out) = second >> 16;
    }
}

// vec3_from_fixed_point(out, s32[3]): a vector from 16.16 fixed point.
extern "C" void vec3_from_fixed_point(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r5, Vec3::bytes, 4);
    int32_t fixed[3];
    for (int i = 0; i < 3; ++i) fixed[i] = MEM_W(i * 4, ctx->r5);
    store<3>(rdram, ctx->r4, [&](int i) { return float(fixed[i]) * (1.0f / 65536); });
}

// rotation_scale(matrix, factor): scales the rotation part in place.
extern "C" void rotation_scale(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Matrix::bytes, 4);
    for (int row = 0; row < 3; ++row) {
        const gpr at = ADD32(ctx->r4, row * Matrix::row_bytes);
        scale<3>(rdram, at, at, real(ctx->r5));
    }
}

// rotation_transpose(out, matrix): transposes the rotation part, which inverts
// it, and copies the rest. The diagonal needs no work in place.
extern "C" void rotation_transpose(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Matrix::bytes, 4);
    wdc_require_guest_range(ctx->r5, Matrix::bytes, 4);
    const gpr out = ctx->r4, matrix = ctx->r5;
    constexpr int pairs[3][2] = {{Matrix::forward + Vec3::y, Matrix::left + Vec3::x},
        {Matrix::forward + Vec3::z, Matrix::up + Vec3::x}, {Matrix::left + Vec3::z, Matrix::up + Vec3::y}};
    for (const auto& [upper, lower] : pairs) {
        const int32_t word = MEM_W(lower, matrix);
        MEM_W(lower, out) = MEM_W(upper, matrix);
        MEM_W(upper, out) = word;
    }
    if (out == matrix) return;
    for (const int offset : {Matrix::forward + Vec3::x, Matrix::left + Vec3::y, Matrix::up + Vec3::z, Matrix::position + Matrix::w,
                             Matrix::forward + Matrix::w, Matrix::left + Matrix::w, Matrix::up + Matrix::w,
                             Matrix::position + Vec3::x, Matrix::position + Vec3::y, Matrix::position + Vec3::z})
        MEM_W(offset, out) = MEM_W(offset, matrix);
}

// rotation_view(out, matrix): the view rotation of a camera whose axes are
// forward, left and up: the inverse, with x right, y up and z backwards. The
// camera's position is left out.
extern "C" void rotation_view(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Matrix::bytes, 4);
    wdc_require_guest_range(ctx->r5, Matrix::bytes, 4);
    const gpr out = ctx->r4, matrix = ctx->r5;
    for (int axis = 0; axis < 3; ++axis) {
        const float forward = load_float(rdram, matrix, axis * 4);
        const float left = load_float(rdram, matrix, Matrix::left + axis * 4), up = load_float(rdram, matrix, Matrix::up + axis * 4);
        const gpr row = ADD32(out, axis * Matrix::row_bytes);
        store<3>(rdram, row, [&](int i) { return i == 0 ? -left : i == 1 ? up : -forward; });
        MEM_W(Matrix::w, row) = 0;
    }
    store<3>(rdram, ADD32(out, Matrix::position), [](int) { return 0.0f; });
    store_float(rdram, out, Matrix::position + Matrix::w, 1.0f);
}

// matrix_level(out, matrix, size): a level matrix facing back along the
// first row of another, scaled by `size`, with its translation negated. A first
// row that points straight up counts as facing along x.
extern "C" void matrix_level(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Matrix::bytes, 8);
    wdc_require_guest_range(ctx->r5, Matrix::bytes, 4);
    const gpr out = ctx->r4, matrix = ctx->r5;
    const float size = real(ctx->r6);
    float x = load_float(rdram, matrix, Vec3::x);
    const float y = load_float(rdram, matrix, Vec3::y);
    SD(0, Matrix::forward + Vec3::z, out);
    SD(0, Matrix::left + Vec3::z, out);
    float length = std::sqrt(x * x + y * y);
    if (length == 0.0f) x = length = -size;
    const float factor = -size / length;
    SD(0, Matrix::up, out);
    store_float(rdram, out, Matrix::up + Vec3::z, size);
    MEM_W(Matrix::up + Matrix::w, out) = 0;
    store_float(rdram, out, Matrix::forward + Vec3::x, x * factor);
    store_float(rdram, out, Matrix::forward + Vec3::y, y * factor);
    store_float(rdram, out, Matrix::left + Vec3::y, x * factor);
    store_float(rdram, out, Matrix::left + Vec3::x, -(y * factor));
    negate<3>(rdram, ADD32(out, Matrix::position), ADD32(matrix, Matrix::position));
    store_float(rdram, out, Matrix::position + Matrix::w, 1.0f);
}

// matrix_copy(out, matrix): copies a matrix.
extern "C" void matrix_copy(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Matrix::bytes, 4);
    wdc_require_guest_range(ctx->r5, Matrix::bytes, 4);
    wdc::guest::copy_words(rdram, ctx->r4, ctx->r5, Matrix::bytes);
}

// rsp_matrix_move(out, RSP matrix, s32[3]): copies a matrix in the RSP's form
// and moves it by a 16.16 fixed point offset.
extern "C" void rsp_matrix_move(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Matrix::bytes, 8);
    wdc_require_guest_range(ctx->r5, Matrix::bytes, 8);
    wdc_require_guest_range(ctx->r6, Vec3::bytes, 4);
    const gpr out = ctx->r4, matrix = ctx->r5, offset = ctx->r6;
    int64_t words[8];
    for (int i = 0; i < 8; ++i) words[i] = LD(i * 8, matrix);
    for (int i = 0; i < 8; ++i) SD(words[i], i * 8, out);
    uint32_t moved[3];
    for (int i = 0; i < 3; ++i)
        moved[i] = (uint32_t(MEM_HU(rsp_position + i * 2, out)) << 16 | MEM_HU(rsp_position + rsp_fractions + i * 2, out)) + uint32_t(MEM_W(i * 4, offset));
    for (int i = 0; i < 3; ++i) {
        MEM_H(rsp_position + i * 2, out) = int16_t(moved[i] >> 16);
        MEM_H(rsp_position + rsp_fractions + i * 2, out) = int16_t(moved[i]);
    }
}

// matrix_set_identity(out): the identity matrix.
extern "C" void matrix_set_identity(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Matrix::bytes, 4);
    for (int i = 0; i < 16; ++i) store_float(rdram, ctx->r4, i * 4, i % 5 == 0 ? 1.0f : 0.0f);
}
