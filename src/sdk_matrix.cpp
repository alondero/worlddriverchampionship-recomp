#include "guest_call.h"
#include "guest_memory.h"
#include <cmath>

extern "C" {
void func_80070720(uint8_t*, recomp_context*); // f12: square root, f0
void func_80070730(uint8_t*, recomp_context*); // out matrix, degrees, x, y, z: rotation around an axis
void func_80070920(uint8_t*, recomp_context*); // out matrix, out lights, eye, target, up: view matrix
void func_80070DB0(uint8_t*, recomp_context*); // out matrix, out u16, degrees, aspect, near, far, scale: projection
void func_80071250(uint8_t*, recomp_context*); // f12 radians: sine, f0
void func_80071410(uint8_t*, recomp_context*); // f12 radians: cosine, f0
void func_80077200(uint8_t*, recomp_context*); // x, y, z, float32 pointers: normalizes in place
void func_80077290(uint8_t*, recomp_context*); // matrix, out: to the fixed point form of the RSP
void func_80077390(uint8_t*, recomp_context*); // out matrix: identity
}

// The matrix part of the Nintendo 64 library (libgultra) and the float
// functions it needs. A matrix is float32[4][4] of rows for row vectors, with
// the translation in the last row. The names in the comments are the public
// ones. Any thread; no function keeps state but guRotateF.
namespace {
using namespace wdc::guest;

constexpr int size = 4, row = 0x10, matrix_bytes = size * row;
constexpr gpr radians_per_degree = address(0x800E2250); // float32, guRotateF's own
constexpr gpr rotation_radians_per_degree = address(0x800A1980); // float32, 3.1415926 / 180
constexpr gpr view_radians_per_degree = address(0x800A1990);     // float64, the same

constexpr int at(int i, int j) { return i * row + j * 4; }
void require_matrix(gpr matrix) { wdc_require_guest_range(matrix, matrix_bytes, 4); }

// Argument `index` of the function being entered, from its caller's stack.
float stack_float(uint8_t* rdram, const recomp_context* ctx, int index) { return load_float(rdram, ctx->r29, index * 4); }
float register_float(gpr value) { return std::bit_cast<float>(uint32_t(value)); }

// sinf and cosf. The angle is reduced by whole half turns, with pi in two
// parts, and a polynomial gives the sine of what is left. Each function has its
// own copy of the constants in the ROM, float64 but for the last.
constexpr gpr sine_constants = address(0x800A19A0), cosine_constants = address(0x800A19F0);
constexpr int coefficients = 0x08; // [4] of x^3, x^5, x^7 and x^9: about -1/6, 1/120, -1/5040, 1/362880
constexpr int inverse_pi = 0x28, pi_high = 0x30, pi_low = 0x38, too_large_result = 0x40; // the last is 0.0f
constexpr gpr quiet_nan = address(0x800A1AC0); // __libm_qnan_f: 7F810000
// Exponent and top mantissa bit: they order magnitudes as integers.
constexpr int magnitude_of(float value) { return std::bit_cast<int32_t>(value) >> 22 & 0x1FF; }
constexpr int one_and_a_half = magnitude_of(1.5f), tiny = magnitude_of(0x1p-12f), too_large = magnitude_of(0x1p28f);

float sine_near_zero(uint8_t* rdram, gpr constants, double x) {
    const auto coefficient = [&](int i) { return load_double(rdram, constants, coefficients + i * 8); };
    const double square = x * x;
    return float(x * square * (coefficient(0) +
        ((coefficient(3) * square + coefficient(2)) * square + coefficient(1)) * square) + x);
}
float sine_after_half_turns(uint8_t* rdram, gpr constants, double x, double half_turns, int32_t whole) {
    const float sine = sine_near_zero(rdram, constants, x - half_turns * load_double(rdram, constants, pi_high) -
        half_turns * load_double(rdram, constants, pi_low));
    return whole & 1 ? -sine : sine;
}
int32_t rounded(double value) { return int32_t(value >= 0.0 ? value + 0.5 : value - 0.5); }
}

// USA func_80070720(f12): square root in f0. sqrtf.
extern "C" void func_80070720(uint8_t*, recomp_context* ctx) {
    ctx->f0.fl = std::sqrt(ctx->f12.fl);
}

// USA func_80070730(out matrix, degrees, x, y, z): a rotation around an axis of
// any length, counterclockwise when the axis points at the viewer. guRotateF.
extern "C" void func_80070730(uint8_t* rdram, recomp_context* ctx) {
    const gpr matrix = ctx->r4;
    const float degrees = register_float(ctx->r5);
    require_matrix(matrix);
    MEM_W(0x08, ctx->r29) = ctx->r6;
    MEM_W(0x0C, ctx->r29) = ctx->r7;
    const Frame frame(rdram, ctx, 0x38);
    const gpr axis = frame.local(0x40); // x, y and z where the arguments were
    store_float(rdram, radians_per_degree, 0, load_float(rdram, rotation_radians_per_degree));
    frame.call(func_80077200, axis, ADD32(axis, 4), ADD32(axis, 8));
    const float radians = degrees * load_float(rdram, radians_per_degree);
    const float sine = frame.call_float(func_80071250, radians);
    const float cosine = frame.call_float(func_80071410, radians);
    const float x = load_float(rdram, axis, 0), y = load_float(rdram, axis, 4), z = load_float(rdram, axis, 8);
    const float xy = x * y * (1.0f - cosine), yz = y * z * (1.0f - cosine), zx = z * x * (1.0f - cosine);
    frame.call(func_80077390, matrix);
    const auto store = [&](int i, int j, float value) { store_float(rdram, matrix, at(i, j), value); };
    store(0, 0, (1.0f - x * x) * cosine + x * x);
    store(2, 1, yz - x * sine);
    store(1, 2, x * sine + yz);
    store(1, 1, (1.0f - y * y) * cosine + y * y);
    store(2, 0, y * sine + zx);
    store(0, 2, zx - y * sine);
    store(2, 2, (1.0f - z * z) * cosine + z * z);
    store(1, 0, xy - z * sine);
    store(0, 1, z * sine + xy);
}

// USA func_80070920(out matrix, out lights, eye x, y, z, target x, y, z, up x,
// y, z): the view matrix of a camera, which looks along its negative z axis,
// and the two directions that map reflections, along its x and y axes, as two
// lights of 0x10 bytes. guLookAtReflectF.
extern "C" void func_80070920(uint8_t* rdram, recomp_context* ctx) {
    const gpr matrix = ctx->r4, lights = ctx->r5;
    require_matrix(matrix);
    constexpr int light_bytes = 0x10, light_direction = 0x08; // color and its copy, each u8[4], then s8[3]
    wdc_require_guest_range(lights, 2 * light_bytes);
    struct Vector { float x, y, z; };
    const Vector eye = {register_float(ctx->r6), register_float(ctx->r7), stack_float(rdram, ctx, 4)};
    const Vector target = {stack_float(rdram, ctx, 5), stack_float(rdram, ctx, 6), stack_float(rdram, ctx, 7)};
    const Vector up = {stack_float(rdram, ctx, 8), stack_float(rdram, ctx, 9), stack_float(rdram, ctx, 10)};
    const Frame frame(rdram, ctx, 0x48);

    const auto with_length = [&](Vector v, double length) {
        const float factor = float(length / double(frame.call_float(func_80070720, v.x * v.x + v.y * v.y + v.z * v.z)));
        return Vector{v.x * factor, v.y * factor, v.z * factor};
    };
    const auto cross = [](Vector a, Vector b) {
        return Vector{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
    };
    frame.call(func_80077390, matrix);
    const Vector back = with_length({target.x - eye.x, target.y - eye.y, target.z - eye.z}, -1.0);
    const Vector right = with_length(cross(up, back), 1.0);
    const Vector above = with_length(cross(back, right), 1.0);

    const auto store_light = [&](int number, Vector direction, int green) {
        const gpr light = ADD32(lights, number * light_bytes);
        for (int copy = 0; copy < 2; ++copy)
            for (int i = 0; i < 4; ++i) MEM_B(copy * 4 + i, light) = i == 1 ? green : 0;
        const float axes[] = {direction.x, direction.y, direction.z};
        for (int i = 0; i < 3; ++i) {
            const float scaled = axes[i] * 128.0f;
            MEM_B(light_direction + i, light) = int8_t(TRUNC_W_S(scaled < 127.0f ? scaled : 127.0f));
        }
    };
    store_light(0, right, 0);
    store_light(1, above, 0x80);

    const Vector columns[] = {right, above, back};
    for (int j = 0; j < 3; ++j) {
        const Vector axis = columns[j];
        store_float(rdram, matrix, at(0, j), axis.x);
        store_float(rdram, matrix, at(1, j), axis.y);
        store_float(rdram, matrix, at(2, j), axis.z);
        store_float(rdram, matrix, at(3, j), -(eye.x * axis.x + eye.y * axis.y + eye.z * axis.z));
    }
    for (int i = 0; i < size; ++i) store_float(rdram, matrix, at(i, 3), i == 3 ? 1.0f : 0.0f);
}

// USA func_80070D2C(out fixed point matrix, out lights, eye, target, up):
// func_80070920 for the RSP. Nothing calls it. guLookAtReflect.
extern "C" void func_80070D2C(uint8_t* rdram, recomp_context* ctx) {
    const gpr out = ctx->r4, lights = ctx->r5;
    float rest[9]; // eye, target and up
    rest[0] = register_float(ctx->r6);
    rest[1] = register_float(ctx->r7);
    for (int i = 2; i < 9; ++i) rest[i] = stack_float(rdram, ctx, i + 2);
    const Frame frame(rdram, ctx, 0x78);
    const gpr matrix = frame.local(0x38);
    frame.call(func_80070920, matrix, lights, rest[0], rest[1], rest[2], rest[3], rest[4], rest[5], rest[6], rest[7], rest[8]);
    frame.call(func_80077290, matrix, out);
}

// USA func_80070DB0(out matrix, out u16 or 0, vertical angle of view in degrees,
// aspect, near, far, scale): a perspective projection, every element times
// `scale`. The u16 is what the RSP divides by to keep its precision,
// 0x20000 / (near + far). guPerspectiveF.
extern "C" void func_80070DB0(uint8_t* rdram, recomp_context* ctx) {
    const gpr matrix = ctx->r4, normalizer = ctx->r5;
    const float degrees = register_float(ctx->r6), aspect = register_float(ctx->r7);
    const float near = stack_float(rdram, ctx, 4), far = stack_float(rdram, ctx, 5), scale = stack_float(rdram, ctx, 6);
    require_matrix(matrix);
    if (normalizer != 0) wdc_require_guest_range(normalizer, 2, 2);
    const Frame frame(rdram, ctx, 0x30);
    frame.call(func_80077390, matrix);
    const float half_angle = float(double(degrees) * load_double(rdram, view_radians_per_degree)) / 2.0f;
    const float cosine = frame.call_float(func_80071410, half_angle);
    const float cotangent = cosine / frame.call_float(func_80071250, half_angle);
    const auto store = [&](int i, int j, float value) { store_float(rdram, matrix, at(i, j), value); };
    store(0, 0, cotangent / aspect);
    store(1, 1, cotangent);
    store(2, 2, (near + far) / (near - far));
    store(2, 3, -1.0f);
    store(3, 2, 2.0f * near * far / (near - far));
    store(3, 3, 0.0f);
    for (int offset = 0; offset < matrix_bytes; offset += 4)
        store_float(rdram, matrix, offset, load_float(rdram, matrix, offset) * scale);

    if (normalizer == 0) return;
    const double sum = near + far;
    if (sum <= 2.0) {
        MEM_H(0, normalizer) = 0xFFFF;
        return;
    }
    const uint16_t divisor = to_unsigned(double(2 << 16) / sum);
    MEM_H(0, normalizer) = divisor == 0 ? 1 : divisor;
}

// USA func_80070FE0(out fixed point matrix, out u16 or 0, angle, aspect, near,
// far, scale): func_80070DB0 for the RSP. Nothing calls it. guPerspective.
extern "C" void func_80070FE0(uint8_t* rdram, recomp_context* ctx) {
    const gpr out = ctx->r4, normalizer = ctx->r5;
    const float degrees = register_float(ctx->r6), aspect = register_float(ctx->r7);
    const float near = stack_float(rdram, ctx, 4), far = stack_float(rdram, ctx, 5), scale = stack_float(rdram, ctx, 6);
    const Frame frame(rdram, ctx, 0x68);
    const gpr matrix = frame.local(0x28);
    frame.call(func_80070DB0, matrix, normalizer, degrees, aspect, near, far, scale);
    frame.call(func_80077290, matrix, out);
}

// USA func_800710E0(a, b, out): out = a * b, which applies `a` first. The output
// may be an input. Nothing calls it. guMtxCatF.
extern "C" void func_800710E0(uint8_t* rdram, recomp_context* ctx) {
    const gpr a = ctx->r4, b = ctx->r5, out = ctx->r6;
    require_matrix(a);
    require_matrix(b);
    require_matrix(out);
    float product[size][size];
    for (int i = 0; i < size; ++i)
        for (int j = 0; j < size; ++j) {
            product[i][j] = 0.0f;
            for (int k = 0; k < size; ++k)
                product[i][j] += load_float(rdram, a, at(i, k)) * load_float(rdram, b, at(k, j));
        }
    for (int i = 0; i < size; ++i)
        for (int j = 0; j < size; ++j) store_float(rdram, out, at(i, j), product[i][j]);
}

// USA func_80071250(f12 radians): sine in f0. Gives 0 from 2^28 on, where no
// digit of the angle within a turn is left. sinf.
extern "C" void func_80071250(uint8_t* rdram, recomp_context* ctx) {
    const float radians = ctx->f12.fl;
    const int magnitude = magnitude_of(radians);
    if (magnitude < tiny) {
        ctx->f0.fl = radians;
    } else if (magnitude < one_and_a_half) {
        ctx->f0.fl = sine_near_zero(rdram, sine_constants, radians);
    } else if (magnitude < too_large) {
        const int32_t half_turns = rounded(double(radians) * load_double(rdram, sine_constants, inverse_pi));
        ctx->f0.fl = sine_after_half_turns(rdram, sine_constants, radians, half_turns, half_turns);
    } else if (std::isnan(radians)) {
        ctx->f0.u32l = MEM_W(0, quiet_nan);
    } else {
        ctx->f0.fl = load_float(rdram, sine_constants, too_large_result);
    }
}

// USA func_80071410(f12 radians): cosine in f0, as the sine of a quarter turn
// more. Gives 0 from 2^28 on. cosf.
extern "C" void func_80071410(uint8_t* rdram, recomp_context* ctx) {
    const float radians = ctx->f12.fl;
    if (magnitude_of(radians) < too_large) {
        const double angle = radians > 0.0f ? radians : -radians;
        const int32_t half_turns = rounded(angle * load_double(rdram, cosine_constants, inverse_pi) + 0.5);
        ctx->f0.fl = sine_after_half_turns(rdram, cosine_constants, angle, double(half_turns) - 0.5, half_turns);
    } else if (std::isnan(radians)) {
        ctx->f0.u32l = MEM_W(0, quiet_nan);
    } else {
        ctx->f0.fl = load_float(rdram, cosine_constants, too_large_result);
    }
}

// USA func_80071580(out matrix, x, y, z): scales each axis. guScaleF.
extern "C" void func_80071580(uint8_t* rdram, recomp_context* ctx) {
    const gpr matrix = ctx->r4;
    const float factors[size] = {register_float(ctx->r5), register_float(ctx->r6), register_float(ctx->r7), 1.0f};
    require_matrix(matrix);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80077390, matrix);
    for (int i = 0; i < size; ++i) store_float(rdram, matrix, at(i, i), factors[i]);
}

// USA func_80077200(x, y, z, float32 pointers): gives the vector length 1. A
// vector of length 0 is divided by it. guNormalize.
extern "C" void func_80077200(uint8_t* rdram, recomp_context* ctx) {
    const gpr components[] = {ctx->r4, ctx->r5, ctx->r6};
    for (gpr component : components) wdc_require_guest_range(component, 4, 4);
    const Frame frame(rdram, ctx, 0x18);
    const float x = load_float(rdram, components[0]), y = load_float(rdram, components[1]), z = load_float(rdram, components[2]);
    const float factor = 1.0f / frame.call_float(func_80070720, z * z + (x * x + y * y));
    for (gpr component : components) store_float(rdram, component, 0, load_float(rdram, component) * factor);
}

// USA func_80077290(matrix, out): to the fixed point form of the RSP: the upper
// halves of the 16 numbers, s15.16, and then their lower halves. guMtxF2L.
extern "C" void func_80077290(uint8_t* rdram, recomp_context* ctx) {
    const gpr matrix = ctx->r4, out = ctx->r5;
    require_matrix(matrix);
    wdc_require_guest_range(out, matrix_bytes, 4);
    for (int pair = 0; pair < size * size / 2; ++pair) {
        const uint32_t first = TRUNC_W_S(load_float(rdram, matrix, pair * 8) * 65536.0f);
        const uint32_t second = TRUNC_W_S(load_float(rdram, matrix, pair * 8 + 4) * 65536.0f);
        MEM_W(pair * 4, out) = (first & 0xFFFF0000) | second >> 16;
        MEM_W(pair * 4 + matrix_bytes / 2, out) = first << 16 | (second & 0xFFFF);
    }
}

// USA func_80077390(out matrix): identity. guMtxIdentF.
extern "C" void func_80077390(uint8_t* rdram, recomp_context* ctx) {
    const gpr matrix = ctx->r4;
    require_matrix(matrix);
    for (int i = 0; i < size; ++i)
        for (int j = 0; j < size; ++j) store_float(rdram, matrix, at(i, j), i == j ? 1.0f : 0.0f);
}

// USA func_80077418(out fixed point matrix): identity for the RSP. Nothing calls
// it. guMtxIdent.
extern "C" void func_80077418(uint8_t* rdram, recomp_context* ctx) {
    const gpr out = ctx->r4;
    const Frame frame(rdram, ctx, 0x58);
    const gpr matrix = frame.local(0x18);
    frame.call(func_80077390, matrix);
    frame.call(func_80077290, matrix, out);
}
