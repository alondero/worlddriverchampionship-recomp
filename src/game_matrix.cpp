#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_texts.h"
#include "guest_memory.h"

#include <initializer_list>

extern "C" {
void matrix4_multiply_in_place(uint8_t*, recomp_context*); // matrix, matrix: a = a * b
void rotation_from_angles(uint8_t*, recomp_context*); // out matrix, x, y, z angle bits: turns about the axes
void matrix_scale_pivot_turn_move(uint8_t*, recomp_context*); // out matrix, scale bits, pivot, angles, offset
void vec3_subtract(uint8_t*, recomp_context*); // out, vector, vector: difference
void vec3_scale(uint8_t*, recomp_context*); // out, vector, factor bits: multiply
void vec3_cross(uint8_t*, recomp_context*); // out, vector, vector: cross product
void vec3_normalize_in_place(uint8_t*, recomp_context*); // vector: normalize
void math_table_sine(uint8_t*, recomp_context*); // radians in f12: sine from the table
void fault_note_failed_check(uint8_t*, recomp_context*); // text: keeps it for a crash report
void sdk_sinf(uint8_t*, recomp_context*); // radians in f12: sine
void sdk_cosf(uint8_t*, recomp_context*); // radians in f12: cosine
}

// The compiled part of the game's vector and matrix routines; those written by
// hand are in src/game_vector.cpp. A matrix is float32[4][4] of rows that
// multiply on the right of a row vector, with the translation in the last row.
// Arguments are guest pointers, output first. Called from any guest thread.
namespace {
using wdc::guest::argument;
using wdc::guest::address;
using wdc::guest::Frame;
using wdc::guest::load_float;
using wdc::guest::store_float;

using layout::Vec3;

constexpr int sine_steps = 256; // a quarter turn

float real(gpr bits) { return std::bit_cast<float>(uint32_t(bits)); }

struct Matrix {
    uint8_t* rdram;
    gpr base;
    Matrix(uint8_t* ram, gpr at) : rdram(ram), base(at) { wdc_require_guest_range(at, layout::Matrix::bytes, 4); }
    float get(int row, int column) const { return load_float(rdram, base, row * layout::Matrix::row_bytes + column * 4); }
    void set(int row, int column, float value) const { store_float(rdram, base, row * layout::Matrix::row_bytes + column * 4, value); }
};

// One element of a * b, over the first `size` columns of a.
float element(const Matrix& a, const Matrix& b, int row, int column, int size) {
    float sum = a.get(row, 0) * b.get(0, column);
    for (int i = 1; i < size; ++i) sum = sum + a.get(row, i) * b.get(i, column);
    return sum;
}
// Writes a * b after the whole product is known, so the output may be an input.
// A size of 3 leaves the last row and column alone.
void multiply(uint8_t* rdram, recomp_context* ctx, int size) {
    const Matrix out(rdram, ctx->r4), a(rdram, ctx->r5), b(rdram, ctx->r6);
    float product[4][4];
    for (int row = 0; row < size; ++row)
        for (int column = 0; column < size; ++column) product[row][column] = element(a, b, row, column, size);
    for (int row = 0; row < size; ++row)
        for (int column = 0; column < size; ++column) out.set(row, column, product[row][column]);
}

// The cross product of two edges, from `corner` to each of the other points.
gpr cross_edges(uint8_t* rdram, recomp_context* ctx, const Frame& frame) {
    const gpr out = ctx->r4, corner = ctx->r5, second = ctx->r6, third = ctx->r7;
    const gpr first_edge = frame.local(0x24), second_edge = frame.local(0x18);
    frame.call(vec3_subtract, first_edge, second, corner);
    frame.call(vec3_subtract, second_edge, third, corner);
    frame.call(vec3_cross, out, first_edge, second_edge);
    return out;
}
}

// math_fill_sine_table(): fills the table math_table_sine looks sines up in: a
// quarter turn in 256 steps, with exact ends. Ends with an unused lookup.
extern "C" void math_fill_sine_table(uint8_t* rdram, recomp_context* ctx) {
    constexpr float step = 0.0061359233f;             // pi / 512
    const Frame frame(rdram, ctx, 0x30);
    for (int i = 0; i < sine_steps; ++i)
        store_float(rdram, globals::quarter_wave, i * 4, frame.call_float(sdk_sinf, float(i) * step));
    globals::quarter_wave(rdram) = 0.0f;
    store_float(rdram, globals::quarter_wave, sine_steps * 4, 1.0f);
    frame.call(math_table_sine, 0.0f);
}

// math_binomial_power(base in f12, exponent in f14): the power, in f0. Whole parts
// of the exponent multiply; the rest is 30 terms of the binomial series, which
// needs a base from 0 to 2. Has no caller.
extern "C" void math_binomial_power(uint8_t*, recomp_context* ctx) {
    const float base = ctx->f12.fl;
    float exponent = ctx->f14.fl, whole = 1.0f;
    for (; exponent >= 1.0f; exponent -= 1.0f) whole *= base;
    if (exponent == 0.0f) {
        ctx->f0.fl = whole;
        return;
    }
    const float x = base - 1.0f;
    float term = exponent * x, sum = 1.0f + term;
    for (float n = 1.0f; n < 30.0f; n += 1.0f) {
        term *= (exponent - n) * x;
        term /= n + 1.0f;
        sum += term;
    }
    ctx->f0.fl = whole * sum;
}

// triangle_normal(out, a, b, c): (b - a) x (c - a), the normal of a triangle
// with twice its area as the length. Has no caller.
extern "C" void triangle_normal(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    cross_edges(rdram, ctx, frame);
}

// triangle_unit_normal(out, a, b, c): the unit normal of a triangle.
extern "C" void triangle_unit_normal(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    frame.call(vec3_normalize_in_place, cross_edges(rdram, ctx, frame));
}

// vec3_rotate_around_axis(vector, angle, axis): turns a vector in place around a unit
// axis, clockwise when the axis points at the viewer.
extern "C" void vec3_rotate_around_axis(uint8_t* rdram, recomp_context* ctx) {
    const gpr vector = ctx->r4, axis = ctx->r6;
    const float angle = real(ctx->r5);
    wdc_require_guest_range(vector, Vec3::bytes, 4);
    wdc_require_guest_range(axis, Vec3::bytes, 4);
    const Frame frame(rdram, ctx, 0x68);
    const float sine = frame.call_float(sdk_sinf, angle);
    const float cosine = frame.call_float(sdk_cosf, angle);
    const float rest = 1.0f - cosine;
    const float x = load_float(rdram, vector, Vec3::x), y = load_float(rdram, vector, Vec3::y), z = load_float(rdram, vector, Vec3::z);
    const float ax = load_float(rdram, axis, Vec3::x), ay = load_float(rdram, axis, Vec3::y), az = load_float(rdram, axis, Vec3::z);
    const float xy = rest * ax * ay, xz = rest * ax * az, yz = rest * ay * az;
    store_float(rdram, vector, Vec3::x, (rest * ax * ax + cosine) * x + y * (xy + sine * az) + z * (xz - sine * ay));
    store_float(rdram, vector, Vec3::y, (xy - sine * az) * x + y * (rest * ay * ay + cosine) + z * (yz + sine * ax));
    store_float(rdram, vector, Vec3::z, (xz + sine * ay) * x + y * (yz - sine * ax) + z * (rest * az * az + cosine));
}

// vec2_rotate(vector, angle): turns the first two components in place,
// clockwise. Has no caller. Seven more routines follow it, which nothing calls:
// ways to multiply a point by a matrix, with and without division by w.
extern "C" void vec2_rotate(uint8_t* rdram, recomp_context* ctx) {
    const gpr vector = ctx->r4;
    const float angle = real(ctx->r5);
    wdc_require_guest_range(vector, 8, 4);
    const Frame frame(rdram, ctx, 0x20);
    const float sine = frame.call_float(sdk_sinf, angle);
    const float cosine = frame.call_float(sdk_cosf, angle);
    const float x = load_float(rdram, vector, Vec3::x), y = load_float(rdram, vector, Vec3::y);
    store_float(rdram, vector, Vec3::x, x * cosine + y * sine);
    store_float(rdram, vector, Vec3::y, y * cosine - x * sine);
}

// matrix_transform_point(out, point, matrix): turns and moves a point.
extern "C" void matrix_transform_point(uint8_t* rdram, recomp_context* ctx) {
    const gpr out = ctx->r4, point = ctx->r5;
    wdc_require_guest_range(out, Vec3::bytes, 4);
    wdc_require_guest_range(point, Vec3::bytes, 4);
    const Matrix matrix(rdram, ctx->r6);
    const float x = load_float(rdram, point, Vec3::x), y = load_float(rdram, point, Vec3::y), z = load_float(rdram, point, Vec3::z);
    for (int i = 0; i < 3; ++i)
        store_float(rdram, out, i * 4, matrix.get(3, i) + (x * matrix.get(0, i) + y * matrix.get(1, i) + z * matrix.get(2, i)));
}

// matrix4_multiply(out, a, b): a * b. The output may be either input. Has no
// caller.
extern "C" void matrix4_multiply(uint8_t* rdram, recomp_context* ctx) {
    multiply(rdram, ctx, 4);
}

// matrix4_multiply_in_place(a, b): a = a * b, row by row; b must be another matrix.
extern "C" void matrix4_multiply_in_place(uint8_t* rdram, recomp_context* ctx) {
    const Matrix a(rdram, ctx->r4), b(rdram, ctx->r5);
    for (int row = 0; row < 4; ++row) {
        const float x = a.get(row, 0), y = a.get(row, 1), z = a.get(row, 2), w = a.get(row, 3);
        for (int column = 0; column < 4; ++column)
            a.set(row, column, b.get(3, column) * w + (x * b.get(0, column) + y * b.get(1, column) + z * b.get(2, column)));
    }
}

// rotation_multiply(out, a, b): the product of the two rotations. The output
// may be either input and keeps its last row and column.
extern "C" void rotation_multiply(uint8_t* rdram, recomp_context* ctx) {
    multiply(rdram, ctx, 3);
}

// matrix_scale_pivot_turn_move(out, scale, pivot, angles, offset): the matrix that scales,
// moves by `pivot`, turns about the three axes and moves by `offset`.
extern "C" void matrix_scale_pivot_turn_move(uint8_t* rdram, recomp_context* ctx) {
    const Matrix out(rdram, ctx->r4);
    const float scale = real(ctx->r5);
    const gpr pivot = ctx->r6, angles = ctx->r7, offset = argument(rdram, ctx, 5);
    for (gpr vector : {pivot, angles, offset}) wdc_require_guest_range(vector, Vec3::bytes, 4);
    const Frame frame(rdram, ctx, 0x68);
    for (int row = 0; row < 3; ++row)
        for (int column = 0; column < 4; ++column) out.set(row, column, row == column ? scale : 0.0f);
    for (int i = 0; i < 3; ++i) out.set(3, i, load_float(rdram, pivot, i * 4));
    out.set(3, 3, 1.0f);

    const auto angle = [&](int i) { return load_float(rdram, angles, i * 4); };
    if (angle(0) == 0.0f && angle(1) == 0.0f && angle(2) == 0.0f) {
        for (int i = 0; i < 3; ++i) out.set(3, i, out.get(3, i) + load_float(rdram, offset, i * 4));
        return;
    }
    const gpr turned = frame.local(0x28);
    frame.call(rotation_from_angles, turned, angle(0), angle(1), angle(2));
    wdc::guest::copy_words(rdram, ADD32(turned, layout::Matrix::position), offset, Vec3::bytes);
    frame.call(matrix4_multiply_in_place, out.base, turned);
}

// matrix_scale_pivot_turn_move_scaled(out, scale, pivot, angles, offset, factor): the same matrix
// with every input multiplied by the factor, the angles too.
extern "C" void matrix_scale_pivot_turn_move_scaled(uint8_t* rdram, recomp_context* ctx) {
    const gpr out = ctx->r4, scale = ctx->r5, pivot = ctx->r6, angles = ctx->r7, offset = argument(rdram, ctx, 5);
    const float factor = real(argument(rdram, ctx, 6));
    const Frame frame(rdram, ctx, 0x48);
    if (factor == 1.0f) {
        frame.call(matrix_scale_pivot_turn_move, out, scale, pivot, angles, offset);
        return;
    }
    const gpr scaled_pivot = frame.local(0x3C), scaled_angles = frame.local(0x30), scaled_offset = frame.local(0x24);
    frame.call(vec3_scale, scaled_pivot, pivot, factor);
    frame.call(vec3_scale, scaled_angles, angles, factor);
    frame.call(vec3_scale, scaled_offset, offset, factor);
    frame.call(matrix_scale_pivot_turn_move, out, real(scale) * factor, scaled_pivot, scaled_angles, scaled_offset);
}

// affine_invert(out, matrix): the inverse of a matrix whose last column is
// 0, 0, 0, 1, which must be another one. Reports an error and writes nothing
// when the determinant is lost in rounding. Has no caller.
extern "C" void affine_invert(uint8_t* rdram, recomp_context* ctx) {
    constexpr float least_precision = 1e-15f;
    const Matrix out(rdram, ctx->r4), in(rdram, ctx->r5);
    const Frame frame(rdram, ctx, 0x58);

    // The columns that rows 0, 1 and 2 give to each term of the determinant.
    constexpr int terms[6][3] = {{0, 1, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}, {1, 0, 2}, {0, 2, 1}};
    float positive = 0.0f, negative = 0.0f;
    for (int i = 0; i < 6; ++i) {
        const auto& [a, b, c] = terms[i];
        const float first = in.get(0, a);
        const float term = in.get(2, c) * ((i < 3 ? first : -first) * in.get(1, b));
        (term >= 0.0f ? positive : negative) += term;
    }
    const float determinant = positive + negative;
    const float precision = determinant / (positive - negative);
    if (determinant == 0.0f || (precision < 0.0f ? -precision : precision) < least_precision) {
        frame.call(fault_note_failed_check, rom_text::matrix4inverse_singular_matrix);
        return;
    }

    const float factor = 1.0f / determinant;
    for (int column = 0; column < 3; ++column) {
        for (int row = 0; row < 3; ++row) {
            // The minor without this row and column, transposed.
            const int r0 = column == 0 ? 1 : 0, r1 = column == 2 ? 1 : 2;
            const int c0 = row == 0 ? 1 : 0, c1 = row == 2 ? 1 : 2;
            const float minor = in.get(r0, c0) * in.get(r1, c1) - in.get(r1, c0) * in.get(r0, c1);
            out.set(row, column, ((row + column) % 2 != 0 ? -minor : minor) * factor);
        }
    }
    for (int i = 0; i < 3; ++i)
        out.set(3, i, -(out.get(2, i) * in.get(3, 2) + (in.get(3, 0) * out.get(0, i) + in.get(3, 1) * out.get(1, i))));
    for (int row = 0; row < 3; ++row) out.set(row, 3, 0.0f);
    out.set(3, 3, 1.0f);
}
