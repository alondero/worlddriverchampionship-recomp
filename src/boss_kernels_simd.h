// The kernels of src/boss_kernels.cpp with vectors, included there inside its
// namespace. Eight 32-bit lanes: AVX2 has them in one register, NEON in two.
// Results out of range saturate as in src/boss_fixed.h, on a path that is
// taken only when there are any.

#if defined(__x86_64__)
// The program runs without AVX2 too, so only these functions use it.
#if defined(__clang__)
#pragma clang attribute push(__attribute__((target("avx2"))), apply_to = function)
#else
#pragma GCC push_options
#pragma GCC target("avx2")
#endif

using Lanes = __m256i;
using Floats = __m256;
constexpr auto vector_kind = boss_native::Kernels::Avx2;

inline Lanes all(int32_t value) { return _mm256_set1_epi32(value); }
inline Lanes list(int32_t a, int32_t b, int32_t c, int32_t d, int32_t e, int32_t f, int32_t g, int32_t h) { return _mm256_setr_epi32(a, b, c, d, e, f, g, h); }
inline Lanes load(const int32_t* from) { return _mm256_loadu_si256(reinterpret_cast<const __m256i*>(from)); }
inline Lanes plus(Lanes a, Lanes b) { return _mm256_add_epi32(a, b); }
inline Lanes minus(Lanes a, Lanes b) { return _mm256_sub_epi32(a, b); }
inline Lanes times(Lanes a, Lanes b) { return _mm256_mullo_epi32(a, b); } // lower 32 bits
inline Lanes both(Lanes a, Lanes b) { return _mm256_and_si256(a, b); }
inline Lanes either(Lanes a, Lanes b) { return _mm256_or_si256(a, b); }
inline Lanes differ(Lanes a, Lanes b) { return _mm256_xor_si256(a, b); }
inline Lanes smaller(Lanes a, Lanes b) { return _mm256_min_epi32(a, b); }
inline Lanes larger(Lanes a, Lanes b) { return _mm256_max_epi32(a, b); }
inline Lanes above(Lanes a, Lanes b) { return _mm256_cmpgt_epi32(a, b); }
inline Lanes magnitude(Lanes a) { return _mm256_abs_epi32(a); }
inline Lanes equal(Lanes a, Lanes b) { return _mm256_cmpeq_epi32(a, b); }
inline Lanes choose(Lanes mask, Lanes a, Lanes b) { return _mm256_blendv_epi8(b, a, mask); }
inline bool any(Lanes mask) { return !_mm256_testz_si256(mask, mask); }
inline bool any_negative(Lanes a) { return _mm256_movemask_ps(_mm256_castsi256_ps(a)) != 0; }
template <int bits> Lanes up(Lanes a) { return _mm256_slli_epi32(a, bits); }
template <int bits> Lanes down(Lanes a) { return _mm256_srli_epi32(a, bits); }
template <int bits> Lanes down_signed(Lanes a) { return _mm256_srai_epi32(a, bits); }
inline Lanes up_by(Lanes a, Lanes bits) { return _mm256_sllv_epi32(a, bits); }
inline Lanes down_by(Lanes a, Lanes bits) { return _mm256_srlv_epi32(a, bits); }

inline Floats all_float(float value) { return _mm256_set1_ps(value); }
inline Floats to_float(Lanes a) { return _mm256_cvtepi32_ps(a); }
inline Lanes to_int(Floats a) { return _mm256_cvttps_epi32(a); }
inline Lanes float_bits(Floats a) { return _mm256_castps_si256(a); }
inline Floats plus(Floats a, Floats b) { return _mm256_add_ps(a, b); }
inline Floats minus(Floats a, Floats b) { return _mm256_sub_ps(a, b); }
inline Floats times(Floats a, Floats b) { return _mm256_mul_ps(a, b); }
inline Floats over(Floats a, Floats b) { return _mm256_div_ps(a, b); }
inline Lanes beyond(Floats a, float limit) { // either way
    return float_bits(_mm256_cmp_ps(_mm256_andnot_ps(_mm256_set1_ps(-0.0f), a), _mm256_set1_ps(limit), _CMP_NLE_UQ));
}

// 64-bit products, of the even lanes and of the odd ones.
struct Products { __m256i even, odd; };
inline Products products(Lanes a, Lanes b) {
    return {_mm256_mul_epi32(a, b), _mm256_mul_epi32(_mm256_srli_epi64(a, 32), _mm256_srli_epi64(b, 32))};
}
inline Products products(Lanes a, int32_t b) {
    const __m256i factor = _mm256_set1_epi32(b);
    return {_mm256_mul_epi32(a, factor), _mm256_mul_epi32(_mm256_srli_epi64(a, 32), factor)};
}
inline Products plus(Products a, Products b) { return {_mm256_add_epi64(a.even, b.even), _mm256_add_epi64(a.odd, b.odd)}; }
inline Lanes lanes(__m256i even, __m256i odd) { return _mm256_blend_epi32(even, odd, 0xAA); }
inline Lanes from_16(Products a) { return lanes(_mm256_srli_epi64(a.even, 16), _mm256_slli_epi64(a.odd, 16)); } // bits 16 to 47
inline Lanes from_32(Products a) { return lanes(_mm256_srli_epi64(a.even, 32), a.odd); }
inline Products without_16(Products a) { // the lowest bits cleared
    const __m256i kept = _mm256_set1_epi64x(-0x10000);
    return {_mm256_and_si256(a.even, kept), _mm256_and_si256(a.odd, kept)};
}
inline Products less_upper(Products a, Lanes b) { // a - (b << 32)
    return {_mm256_sub_epi64(a.even, _mm256_slli_epi64(b, 32)), _mm256_sub_epi64(a.odd, _mm256_blend_epi32(_mm256_setzero_si256(), b, 0xAA))};
}
inline bool any_wide(Products a) { // whether any a >> 16 needs more than 32 bits
    const __m256i half_range = _mm256_set1_epi64x(int64_t(1) << 47);
    return !_mm256_testz_si256(_mm256_or_si256(_mm256_add_epi64(a.even, half_range), _mm256_add_epi64(a.odd, half_range)), _mm256_set1_epi64x(int64_t(0xFFFF000000000000)));
}
inline Lanes too_high(Products a) {
    const __m256i most = _mm256_set1_epi64x((int64_t(1) << 47) - 1);
    return lanes(_mm256_cmpgt_epi64(a.even, most), _mm256_cmpgt_epi64(a.odd, most));
}
inline Lanes too_low(Products a) {
    const __m256i least = _mm256_set1_epi64x(-(int64_t(1) << 47));
    return lanes(_mm256_cmpgt_epi64(least, a.even), _mm256_cmpgt_epi64(least, a.odd));
}

// Eight points of three s16 as 32-bit lanes. Reads 52 bytes.
inline void load_points(const uint8_t* from, Lanes& x, Lanes& y, Lanes& z) {
    const auto pairs = [&](int near, int far) {
        return _mm256_inserti128_si256(_mm256_castsi128_si256(_mm_loadu_si128(reinterpret_cast<const __m128i*>(from + near))),
            _mm_loadu_si128(reinterpret_cast<const __m128i*>(from + far)), 1);
    };
    const __m256i first = pairs(0, 24), second = pairs(12, 36);
    const __m256i to_xy = _mm256_broadcastsi128_si256(_mm_setr_epi8(-1, -1, 2, 3, -1, -1, 4, 5, -1, -1, 0, 1, -1, -1, 10, 11));
    const __m256i to_z = _mm256_broadcastsi128_si256(_mm_setr_epi8(-1, -1, 6, 7, -1, -1, 8, 9, -1, -1, -1, -1, -1, -1, -1, -1));
    const __m256i xy = _mm256_shuffle_epi8(first, to_xy), more_xy = _mm256_shuffle_epi8(second, to_xy);
    x = _mm256_srai_epi32(_mm256_unpacklo_epi64(xy, more_xy), 16);
    y = _mm256_srai_epi32(_mm256_unpackhi_epi64(xy, more_xy), 16);
    z = _mm256_srai_epi32(_mm256_unpacklo_epi64(_mm256_shuffle_epi8(first, to_z), _mm256_shuffle_epi8(second, to_z)), 16);
}
// Eight times four words, a lane of each.
inline void store_points(uint8_t* to, Lanes a, Lanes b, Lanes c, Lanes d) {
    const __m256i ab = _mm256_unpacklo_epi32(a, b), more_ab = _mm256_unpackhi_epi32(a, b);
    const __m256i cd = _mm256_unpacklo_epi32(c, d), more_cd = _mm256_unpackhi_epi32(c, d);
    const __m256i rows[4] = {_mm256_unpacklo_epi64(ab, cd), _mm256_unpackhi_epi64(ab, cd), _mm256_unpacklo_epi64(more_ab, more_cd), _mm256_unpackhi_epi64(more_ab, more_cd)};
    for (int i = 0; i < 4; ++i) {
        _mm_storeu_si128(reinterpret_cast<__m128i*>(to + i * 16), _mm256_castsi256_si128(rows[i]));
        _mm_storeu_si128(reinterpret_cast<__m128i*>(to + 64 + i * 16), _mm256_extracti128_si256(rows[i], 1));
    }
}

// r, g, b and a in 16.16 with a half, then s, t, and twice the largest s16, times w.
inline Lanes corner_lanes(uint32_t color, uint32_t texture, int32_t w) {
    const __m128i channels = _mm_or_si128(_mm_shuffle_epi8(_mm_cvtsi32_si128(int32_t(color)),
        _mm_setr_epi8(-1, -1, 3, -1, -1, -1, 2, -1, -1, -1, 1, -1, -1, -1, 0, -1)), _mm_set1_epi32(0x8000));
    const __m128i place = _mm_srai_epi32(_mm_shuffle_epi8(_mm_cvtsi32_si128(int32_t(texture)),
        _mm_setr_epi8(-1, -1, 2, 3, -1, -1, 0, 1, -1, -1, -1, -1, -1, -1, -1, -1)), 16);
    const __m128i factors = _mm_or_si128(place, _mm_setr_epi32(0, 0, 0x7FFF, 0x7FFF));
    return _mm256_inserti128_si256(_mm256_castsi128_si256(channels), _mm_mullo_epi32(factors, _mm_set1_epi32(w)), 1);
}
// The attribute blocks of a triangle, as write_attributes() does.
inline void store_attributes(uint8_t* to, Lanes start, Lanes along_x, Lanes along_edge, Lanes along_y) {
    // Four upper halves, then four lower ones, in the order of word-swapped memory.
    const __m256i halves_apart = _mm256_broadcastsi128_si256(_mm_setr_epi8(6, 7, 2, 3, 14, 15, 10, 11, 4, 5, 0, 1, 12, 13, 8, 9));
    const auto apart = [&](Lanes value) { return _mm256_shuffle_epi8(value, halves_apart); };
    const auto store = [&](int at, Lanes first, Lanes second) {
        const __m256i uppers = _mm256_unpacklo_epi64(apart(first), apart(second)), lowers = _mm256_unpackhi_epi64(apart(first), apart(second));
        _mm256_storeu_si256(reinterpret_cast<__m256i*>(to + at), _mm256_permute2x128_si256(uppers, lowers, 0x20));
        _mm256_storeu_si256(reinterpret_cast<__m256i*>(to + at + 0x40), _mm256_permute2x128_si256(uppers, lowers, 0x31));
    };
    store(0x00, start, along_x);
    store(0x20, along_edge, along_y);
}

// Eight halfwords, in the order of word-swapped memory: a pair's second comes first.
using Halves = __m128i;
inline Halves load_halves(const void* from) { return _mm_loadu_si128(static_cast<const __m128i*>(from)); }
inline void store_halves(void* to, Halves value) { _mm_storeu_si128(static_cast<__m128i*>(to), value); }
inline Halves plus_clamped(Halves a, Halves b) { return _mm_adds_epi16(a, b); }
inline Halves minus_clamped(Halves a, Halves b) { return _mm_subs_epi16(a, b); }
// s16 * u16 >> 16
inline Halves share(Halves value, Halves fraction) {
    return _mm_add_epi16(_mm_mulhi_epi16(value, fraction), _mm_and_si128(value, _mm_srai_epi16(fraction, 15)));
}
// a * b * 2 >> 16, rounded. Only the product of two lowest numbers needs its clamp.
inline Halves rounded_times(Halves a, Halves b) {
    const __m128i product = _mm_mulhrs_epi16(a, b);
    return _mm_xor_si128(product, _mm_cmpeq_epi16(product, _mm_set1_epi16(INT16_MIN)));
}
inline Halves not_negative(Halves a) { return _mm_max_epi16(a, _mm_setzero_si128()); }
// Lanes 0 and 1, or 2 and 3, four times each.
template <int pair> Halves four_each(Halves a) {
    const __m128i twice = _mm_unpacklo_epi16(a, a);
    return pair == 0 ? _mm_unpacklo_epi32(twice, twice) : _mm_unpackhi_epi32(twice, twice);
}

// a * times_a + b * times_b, all of them s16. The sum wraps.
inline Lanes pair_sum(Halves a, int32_t times_a, Halves b, int32_t times_b) {
    const __m256i both_sides = _mm256_inserti128_si256(_mm256_castsi128_si256(_mm_unpacklo_epi16(a, b)), _mm_unpackhi_epi16(a, b), 1);
    return _mm256_madd_epi16(both_sides, _mm256_set1_epi32(join(times_b, uint32_t(times_a))));
}
inline Halves narrow_clamped(Lanes value) { return _mm_packs_epi32(_mm256_castsi256_si128(value), _mm256_extracti128_si256(value, 1)); }
template <int count> Halves lanes_up(Halves value) { return _mm_slli_si128(value, 2 * count); } // each to a later lane
inline Lanes up_all(Lanes value, int bits) { return _mm256_sll_epi32(value, _mm_cvtsi32_si128(bits)); }
inline Lanes down_all_signed(Lanes value, int bits) { return _mm256_sra_epi32(value, _mm_cvtsi32_si128(bits)); }

#else
struct Lanes { int32x4_t a, b; };
struct Floats { float32x4_t a, b; };
constexpr auto vector_kind = boss_native::Kernels::Neon;

inline uint32x4_t bits(int32x4_t a) { return vreinterpretq_u32_s32(a); }
inline int32x4_t ints(uint32x4_t a) { return vreinterpretq_s32_u32(a); }
inline Lanes all(int32_t value) { return {vdupq_n_s32(value), vdupq_n_s32(value)}; }
inline Lanes list(int32_t a, int32_t b, int32_t c, int32_t d, int32_t e, int32_t f, int32_t g, int32_t h) {
    const int32_t values[8] = {a, b, c, d, e, f, g, h};
    return {vld1q_s32(values), vld1q_s32(values + 4)};
}
inline Lanes load(const int32_t* from) { return {vld1q_s32(from), vld1q_s32(from + 4)}; }
inline Lanes plus(Lanes a, Lanes b) { return {vaddq_s32(a.a, b.a), vaddq_s32(a.b, b.b)}; }
inline Lanes minus(Lanes a, Lanes b) { return {vsubq_s32(a.a, b.a), vsubq_s32(a.b, b.b)}; }
inline Lanes times(Lanes a, Lanes b) { return {vmulq_s32(a.a, b.a), vmulq_s32(a.b, b.b)}; }
inline Lanes both(Lanes a, Lanes b) { return {vandq_s32(a.a, b.a), vandq_s32(a.b, b.b)}; }
inline Lanes either(Lanes a, Lanes b) { return {vorrq_s32(a.a, b.a), vorrq_s32(a.b, b.b)}; }
inline Lanes differ(Lanes a, Lanes b) { return {veorq_s32(a.a, b.a), veorq_s32(a.b, b.b)}; }
inline Lanes smaller(Lanes a, Lanes b) { return {vminq_s32(a.a, b.a), vminq_s32(a.b, b.b)}; }
inline Lanes larger(Lanes a, Lanes b) { return {vmaxq_s32(a.a, b.a), vmaxq_s32(a.b, b.b)}; }
inline Lanes above(Lanes a, Lanes b) { return {ints(vcgtq_s32(a.a, b.a)), ints(vcgtq_s32(a.b, b.b))}; }
inline Lanes magnitude(Lanes a) { return {vabsq_s32(a.a), vabsq_s32(a.b)}; }
inline Lanes equal(Lanes a, Lanes b) { return {ints(vceqq_s32(a.a, b.a)), ints(vceqq_s32(a.b, b.b))}; }
inline Lanes choose(Lanes mask, Lanes a, Lanes b) { return {vbslq_s32(bits(mask.a), a.a, b.a), vbslq_s32(bits(mask.b), a.b, b.b)}; }
inline bool any(Lanes mask) { return vmaxvq_u32(vorrq_u32(bits(mask.a), bits(mask.b))) != 0; }
inline bool any_negative(Lanes a) { return vminvq_s32(vminq_s32(a.a, a.b)) < 0; }
template <int n> Lanes up(Lanes a) { return {vshlq_n_s32(a.a, n), vshlq_n_s32(a.b, n)}; }
template <int n> Lanes down(Lanes a) { return {ints(vshrq_n_u32(bits(a.a), n)), ints(vshrq_n_u32(bits(a.b), n))}; }
template <int n> Lanes down_signed(Lanes a) { return {vshrq_n_s32(a.a, n), vshrq_n_s32(a.b, n)}; }
inline Lanes up_by(Lanes a, Lanes n) { return {vshlq_s32(a.a, n.a), vshlq_s32(a.b, n.b)}; }
inline Lanes down_by(Lanes a, Lanes n) { return {ints(vshlq_u32(bits(a.a), vnegq_s32(n.a))), ints(vshlq_u32(bits(a.b), vnegq_s32(n.b)))}; }

inline Floats all_float(float value) { return {vdupq_n_f32(value), vdupq_n_f32(value)}; }
inline Floats to_float(Lanes a) { return {vcvtq_f32_s32(a.a), vcvtq_f32_s32(a.b)}; }
inline Lanes to_int(Floats a) { return {vcvtq_s32_f32(a.a), vcvtq_s32_f32(a.b)}; }
inline Lanes float_bits(Floats a) { return {vreinterpretq_s32_f32(a.a), vreinterpretq_s32_f32(a.b)}; }
inline Floats plus(Floats a, Floats b) { return {vaddq_f32(a.a, b.a), vaddq_f32(a.b, b.b)}; }
inline Floats minus(Floats a, Floats b) { return {vsubq_f32(a.a, b.a), vsubq_f32(a.b, b.b)}; }
inline Floats times(Floats a, Floats b) { return {vmulq_f32(a.a, b.a), vmulq_f32(a.b, b.b)}; }
inline Floats over(Floats a, Floats b) { return {vdivq_f32(a.a, b.a), vdivq_f32(a.b, b.b)}; }
inline Lanes beyond(Floats a, float limit) {
    const float32x4_t most = vdupq_n_f32(limit);
    return {ints(vmvnq_u32(vcaleq_f32(a.a, most))), ints(vmvnq_u32(vcaleq_f32(a.b, most)))};
}

struct Products { int64x2_t part[4]; }; // lanes 0 and 1, 2 and 3, and so on
inline Products products(Lanes a, Lanes b) {
    return {{vmull_s32(vget_low_s32(a.a), vget_low_s32(b.a)), vmull_high_s32(a.a, b.a), vmull_s32(vget_low_s32(a.b), vget_low_s32(b.b)), vmull_high_s32(a.b, b.b)}};
}
inline Products products(Lanes a, int32_t b) {
    return {{vmull_n_s32(vget_low_s32(a.a), b), vmull_high_n_s32(a.a, b), vmull_n_s32(vget_low_s32(a.b), b), vmull_high_n_s32(a.b, b)}};
}
inline Products plus(Products a, Products b) {
    for (int i = 0; i < 4; ++i) a.part[i] = vaddq_s64(a.part[i], b.part[i]);
    return a;
}
template <int shift> Lanes cut(Products a) {
    return {vshrn_high_n_s64(vshrn_n_s64(a.part[0], shift), a.part[1], shift), vshrn_high_n_s64(vshrn_n_s64(a.part[2], shift), a.part[3], shift)};
}
inline Lanes from_16(Products a) { return cut<16>(a); }
inline Lanes from_32(Products a) { return cut<32>(a); }
inline Products without_16(Products a) {
    for (int64x2_t& part : a.part) part = vandq_s64(part, vdupq_n_s64(-0x10000));
    return a;
}
inline Products less_upper(Products a, Lanes b) {
    a.part[0] = vsubq_s64(a.part[0], vshll_n_s32(vget_low_s32(b.a), 32));
    a.part[1] = vsubq_s64(a.part[1], vshll_high_n_s32(b.a, 32));
    a.part[2] = vsubq_s64(a.part[2], vshll_n_s32(vget_low_s32(b.b), 32));
    a.part[3] = vsubq_s64(a.part[3], vshll_high_n_s32(b.b, 32));
    return a;
}
inline bool any_wide(Products a) {
    const int64x2_t half_range = vdupq_n_s64(int64_t(1) << 47);
    int64x2_t all_bits = vdupq_n_s64(0);
    for (const int64x2_t part : a.part) all_bits = vorrq_s64(all_bits, vaddq_s64(part, half_range));
    return ((vgetq_lane_s64(all_bits, 0) | vgetq_lane_s64(all_bits, 1)) & int64_t(0xFFFF000000000000)) != 0;
}
inline Lanes masks(uint64x2_t a, uint64x2_t b, uint64x2_t c, uint64x2_t d) {
    return {ints(vcombine_u32(vmovn_u64(a), vmovn_u64(b))), ints(vcombine_u32(vmovn_u64(c), vmovn_u64(d)))};
}
inline Lanes too_high(Products a) {
    const int64x2_t most = vdupq_n_s64((int64_t(1) << 47) - 1);
    return masks(vcgtq_s64(a.part[0], most), vcgtq_s64(a.part[1], most), vcgtq_s64(a.part[2], most), vcgtq_s64(a.part[3], most));
}
inline Lanes too_low(Products a) {
    const int64x2_t least = vdupq_n_s64(-(int64_t(1) << 47));
    return masks(vcltq_s64(a.part[0], least), vcltq_s64(a.part[1], least), vcltq_s64(a.part[2], least), vcltq_s64(a.part[3], least));
}

inline void load_points(const uint8_t* from, Lanes& x, Lanes& y, Lanes& z) {
    const auto swapped = [&](int at) { return vrev32q_s16(vreinterpretq_s16_u8(vld1q_u8(from + at))); };
    const int16x8x3_t points = {{swapped(0), swapped(16), swapped(32)}};
    int16_t in_order[24];
    for (int i = 0; i < 3; ++i) vst1q_s16(in_order + i * 8, points.val[i]);
    const int16x8x3_t axes = vld3q_s16(in_order);
    const auto wide = [](int16x8_t a) { return Lanes{vmovl_s16(vget_low_s16(a)), vmovl_high_s16(a)}; };
    x = wide(axes.val[0]);
    y = wide(axes.val[1]);
    z = wide(axes.val[2]);
}
inline void store_points(uint8_t* to, Lanes a, Lanes b, Lanes c, Lanes d) {
    vst4q_s32(reinterpret_cast<int32_t*>(to), (int32x4x4_t{{a.a, b.a, c.a, d.a}}));
    vst4q_s32(reinterpret_cast<int32_t*>(to + 64), (int32x4x4_t{{a.b, b.b, c.b, d.b}}));
}

inline Lanes corner_lanes(uint32_t color, uint32_t texture, int32_t w) {
    const int32_t channels[4] = {int32_t(color >> 8 & 0xFF0000), int32_t(color & 0xFF0000), int32_t(color << 8 & 0xFF0000), int32_t(color << 16 & 0xFF0000)};
    const int32_t factors[4] = {upper(texture), lower(texture), 0x7FFF, 0x7FFF};
    return {vorrq_s32(vld1q_s32(channels), vdupq_n_s32(0x8000)), vmulq_n_s32(vld1q_s32(factors), w)};
}
inline void store_attributes(uint8_t* to, Lanes start, Lanes along_x, Lanes along_edge, Lanes along_y) {
    const auto store = [&](uint8_t* at, int32x4_t first, int32x4_t second) {
        const int16x8_t a = vreinterpretq_s16_s32(first), b = vreinterpretq_s16_s32(second);
        vst1q_u8(at, vreinterpretq_u8_s16(vrev32q_s16(vuzp2q_s16(a, b))));
        vst1q_u8(at + 16, vreinterpretq_u8_s16(vrev32q_s16(vuzp1q_s16(a, b))));
    };
    store(to, start.a, along_x.a);
    store(to + 0x20, along_edge.a, along_y.a);
    store(to + 0x40, start.b, along_x.b);
    store(to + 0x60, along_edge.b, along_y.b);
}

using Halves = int16x8_t;
inline Halves load_halves(const void* from) { return vreinterpretq_s16_u8(vld1q_u8(static_cast<const uint8_t*>(from))); }
inline void store_halves(void* to, Halves value) { vst1q_u8(static_cast<uint8_t*>(to), vreinterpretq_u8_s16(value)); }
inline Halves plus_clamped(Halves a, Halves b) { return vqaddq_s16(a, b); }
inline Halves minus_clamped(Halves a, Halves b) { return vqsubq_s16(a, b); }
inline Halves share(Halves value, Halves fraction) {
    const uint16x8_t unsigned_fraction = vreinterpretq_u16_s16(fraction);
    const int32x4_t near = vmulq_s32(vmovl_s16(vget_low_s16(value)), ints(vmovl_u16(vget_low_u16(unsigned_fraction))));
    const int32x4_t far = vmulq_s32(vmovl_high_s16(value), ints(vmovl_high_u16(unsigned_fraction)));
    return vshrn_high_n_s32(vshrn_n_s32(near, 16), far, 16);
}
inline Halves rounded_times(Halves a, Halves b) { return vqrdmulhq_s16(a, b); }
inline Halves not_negative(Halves a) { return vmaxq_s16(a, vdupq_n_s16(0)); }
template <int pair> Halves four_each(Halves a) {
    const int32x4_t twice = vreinterpretq_s32_s16(vzip1q_s16(a, a));
    return vreinterpretq_s16_s32(pair == 0 ? vzip1q_s32(twice, twice) : vzip2q_s32(twice, twice));
}
inline Lanes pair_sum(Halves a, int32_t times_a, Halves b, int32_t times_b) {
    const int32x4_t low = vmull_n_s16(vget_low_s16(a), int16_t(times_a)), high = vmull_high_n_s16(a, int16_t(times_a));
    return {vmlal_n_s16(low, vget_low_s16(b), int16_t(times_b)), vmlal_high_n_s16(high, b, int16_t(times_b))};
}
inline Halves narrow_clamped(Lanes value) { return vqmovn_high_s32(vqmovn_s32(value.a), value.b); }
template <int count> Halves lanes_up(Halves value) { return vextq_s16(vdupq_n_s16(0), value, 8 - count); }
inline Lanes up_all(Lanes value, int n) { return {vshlq_s32(value.a, vdupq_n_s32(n)), vshlq_s32(value.b, vdupq_n_s32(n))}; }
inline Lanes down_all_signed(Lanes value, int n) { return up_all(value, -n); }
#endif

// multiply(), add() and subtract() of src/boss_fixed.h, and the others, for eight.

inline Lanes outside_half(Lanes a) { return differ(a, up<1>(a)); } // negative where a is not within 30 bits and a sign
inline Lanes multiply(Lanes a, Lanes b) {
    const Products whole = products(a, b);
    const Lanes result = from_16(whole);
    // Without the product of the upper halves this cannot need more either,
    // as long as those add up to less than 2^15.
    const Lanes uppers = plus(magnitude(down_signed<16>(a)), magnitude(down_signed<16>(b)));
    if (!any_wide(whole) && !any(above(uppers, all(0x7FFE)))) [[likely]] return result;
    const Products before = less_upper(whole, times(down_signed<16>(a), down_signed<16>(b)));
    const Lanes cut = from_16(before);
    const Lanes upper = choose(too_high(whole), all(0x7FFF0000), choose(too_low(whole), all(INT32_MIN), both(result, all(int32_t(0xFFFF0000)))));
    const Lanes lower = choose(too_high(before), all(0xFFFF), choose(too_low(before), all(0), both(cut, all(0xFFFF))));
    return either(upper, lower);
}
inline Lanes subtract(Lanes a, Lanes b) {
    const Lanes result = minus(a, b);
    const Lanes wrapped = both(differ(a, b), differ(a, result));
    if (!any_negative(wrapped)) [[likely]] return result;
    const Lanes end = both(differ(down_signed<31>(a), all(INT32_MAX)), all(int32_t(0xFFFF0000)));
    return choose(down_signed<31>(wrapped), either(end, both(result, all(0xFFFF))), result);
}
inline Lanes scaled(Lanes a, int32_t b) { return from_16(products(a, b)); } // for results that fit

inline Lanes reciprocal(Lanes input) {
    const Lanes sign = down_signed<31>(input);
    const Lanes size = minus(differ(input, sign), both(sign, above(input, all(-0x8000))));
    // The exponent of a float counts the leading zeros. The lowest bits are
    // cleared, so that the conversion does not round up to the next power.
    const Lanes exponent = down<23>(float_bits(to_float(both(size, differ(down<8>(size), all(-1))))));
    const Lanes shift = minus(all(158), exponent);
    const Lanes index = both(down<22>(up_by(size, shift)), all(0x1FF));
    // The table of src/boss_fixed.h: this division gives all 512 entries.
    const Lanes entry = smaller(to_int(over(all_float(67108864.0f), to_float(plus(index, all(512))))), all(0x1FFFF));
    const Lanes result = differ(down_by(up<14>(entry), minus(all(31), shift)), sign);
    return choose(equal(input, all(0)), all(INT32_MAX), choose(equal(input, all(-0x8000)), all(int32_t(0xFFFF0000)), result));
}

void triangle_vectors(uint8_t* out, uint32_t command, const Corner (&corners)[3], const EdgeFactors& factors) {
    const Order order = sort_corners(corners);
    const Corner &top_corner = corners[order.top], &middle_corner = corners[order.middle], &bottom_corner = corners[order.bottom];
    const Sizes of = measure(top_corner, middle_corner, bottom_corner);
    const Lanes inverses = reciprocal(list(of.middle_height, of.long_height, of.low_height, of.area, of.nearest, 0, 0, 0));
    alignas(32) int32_t inverse[8], product[8];
    std::memcpy(inverse, &inverses, sizeof(inverse));
    const int32_t depth = inverse[4];
    const Lanes products_of = multiply(
        list(scaled_height(inverse[0]), scaled_height(inverse[1]), scaled_height(inverse[2]), 0, int32_t(top_corner.inverse), int32_t(middle_corner.inverse), int32_t(bottom_corner.inverse), 0),
        list(int32_t(uint32_t(of.middle_width) << 14), int32_t(uint32_t(of.long_width) << 14), int32_t(uint32_t(of.low_width) << 14), 0, depth, depth, depth, 0));
    std::memcpy(product, &products_of, sizeof(product));
    const Gradient by = write_edges(out, command, top_corner, middle_corner, bottom_corner, of,
        {product[0], product[1], product[2], scaled_height(inverse[1]), inverse[3]}, factors);
    const int32_t* const w = product + 4;
    const auto small = [](int32_t value) { return uint32_t(value) + 0xFFFF <= 0x1FFFE; }; // cannot bring an s16 out of range
    if (!(small(w[0]) && small(w[1]) && small(w[2]))) [[unlikely]]
        return write_attributes(out + 0x20, by, attributes_of(top_corner, w[0]), attributes_of(middle_corner, w[1]), attributes_of(bottom_corner, w[2]));
    const Lanes top = corner_lanes(top_corner.color, top_corner.texture, w[0]);
    const Lanes to_middle = subtract(corner_lanes(middle_corner.color, middle_corner.texture, w[1]), top);
    const Lanes to_bottom = subtract(corner_lanes(bottom_corner.color, bottom_corner.texture, w[2]), top);
    const Lanes inverse_area = all(by.inverse_area);
    const Lanes along_x = multiply(from_16(plus(products(to_bottom, by.middle_height), products(to_middle, by.bottom_to_top))), inverse_area);
    const Lanes along_y = multiply(from_16(plus(products(to_middle, by.bottom_width), products(to_bottom, by.middle_to_top))), inverse_area);
    const Lanes along_edge = multiply(to_bottom, all(by.inverse_height));
    store_attributes(out + 0x20, subtract(top, scaled(along_edge, by.above)), along_x, along_edge, along_y);
}

void points_vectors(const Projection& with, uint32_t from, uint32_t to, uint32_t count) {
    count = (count + 1) & ~1u;
    // Eight are read before any of them is written, so the output may not reach the input too soon.
    const uint32_t last = (count - 1) & ~7u;
    if ((from & 3) || from + last * 6 + 52 > 0x1000 || to + count * 16 > 0x1000 || (to < from + count * 6 && to + last * 16 > from + last * 6))
        return project_points(with, from, to, count);
    const auto& m = with.matrix.at;
    Lanes rows[4][4];
    Floats row_floats[4][4], x_uppers[4];
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            rows[i][j] = all(m[i][j]);
            row_floats[i][j] = all_float(float(m[i][j]));
        }
        x_uppers[i] = all_float(float(m[0][i] & ~0xFFFF));
    }
    for (uint32_t done = 0; done < count; done += 8, from += 48, to += 128) {
        const uint32_t now = std::min(count - done, 8u);
        Lanes x, y, z;
        load_points(dmem + from, x, y, z);
        const Floats fx = to_float(x), fy = to_float(y), fz = to_float(z);
        Lanes clip[4], wide = all(0);
        for (int i = 0; i < 4; ++i) {
            // The lower 32 bits are the result if the sums do not need more, which floats tell.
            clip[i] = plus(plus(rows[3][i], times(rows[0][i], x)), plus(times(rows[1][i], y), times(rows[2][i], z)));
            const Floats sum = plus(plus(row_floats[3][i], times(row_floats[0][i], fx)), plus(times(row_floats[1][i], fy), times(row_floats[2][i], fz)));
            wide = either(wide, either(beyond(sum, 2147470000.0f), beyond(minus(sum, times(x_uppers[i], fx)), 2147470000.0f)));
        }
        if (any(wide)) [[unlikely]] {
            project_points(with, from, to, now);
            continue;
        }
        const Lanes w = clip[3], whole_w = down_signed<16>(w);
        const Lanes inverse = reciprocal(scaled(w, int32_t(with.perspective)));
        const Lanes divisor = choose(down_signed<31>(inverse), either(both(inverse, all(0xFFFF)), all(0x7FFF0000)), inverse);
        Lanes screen[2], outside = all(0);
        for (int i = 0; i < 2; ++i) {
            const Lanes place = plus(all(with.center[i]), from_32(products(all(with.scale[i]), multiply(clip[i], divisor))));
            screen[i] = smaller(larger(place, all(-0x8000)), all(0x7FFF));
        }
        const Lanes behind = down_signed<31>(w);
        for (int i = 0; i < 3; ++i) {
            const Lanes signs_differ = down_signed<31>(differ(clip[i], w));
            const Lanes high_side = choose(signs_differ, behind, differ(above(w, clip[i]), all(-1)));
            const Lanes low_side = choose(signs_differ, differ(above(plus(clip[i], w), all(0)), all(-1)), behind);
            outside = either(outside, either(both(high_side, all(0x10 << i)), both(low_side, all(1 << i))));
        }
        const Lanes fog = larger(smaller(plus(all(with.fog_offset), down_signed<16>(times(whole_w, all(int32_t(with.fog_factor))))), all(127)), all(-128));
        alignas(32) int32_t alphas[8];
        std::memcpy(alphas, &fog, sizeof(alphas));
        for (int32_t& alpha : alphas) alpha = byte(fog_table_middle + uint32_t(alpha));
        alignas(16) uint8_t made[128];
        uint8_t* const out = now == 8 ? dmem + to : made;
        store_points(out, either(up<16>(screen[0]), both(screen[1], all(0xFFFF))), inverse,
            either(both(clip[0], all(int32_t(0xFFFF0000))), down<16>(clip[1])),
            either(either(up<24>(outside), up<16>(load(alphas))), both(whole_w, all(0xFFFF))));
        if (now != 8) std::memcpy(dmem + to, made, now * 16);
    }
}

void mix_vectors(const Mix& mix) {
    constexpr int64_t positions_end = int64_t(0x7E0) << 16; // within the data memory
    const int64_t step = mix.step[1];
    // The usual case: whole vectors, no carry, and left and right together.
    bool usual = mix.carry == 0 && (mix.target & 15) == 0 && step >= 0 && mix.position[7] + (int64_t(mix.count) + 4) * step < positions_end &&
        mix.target + uint32_t(std::max(mix.count, 1) + 3) / 4 * 16 <= 0x1000;
    for (int i = 0; i < 8; i += 2) usual = usual && mix.position[i] == mix.position[i + 1] && mix.position[i] >= 0 && mix.position[i] < positions_end;
    for (int i = 0; i < 8; ++i) usual = usual && mix.step[i] == (i / 2 + 1) * step;
    if (!usual) return mix_samples(mix);
    const int16_t volumes[8] = {int16_t(mix.volume[1]), int16_t(mix.volume[0]), int16_t(mix.volume[1]), int16_t(mix.volume[0]),
        int16_t(mix.volume[1]), int16_t(mix.volume[0]), int16_t(mix.volume[1]), int16_t(mix.volume[0])};
    const Halves volume = load_halves(volumes);
    uint8_t* target = dmem + mix.target;
    // The first four are not always a step apart, see Processor::mix().
    uint32_t positions[4] = {uint32_t(mix.position[1]), uint32_t(mix.position[3]), uint32_t(mix.position[5]), uint32_t(mix.position[7])};
    int32_t left = mix.count;
    do {
        // Each number twice, for left and right.
        uint32_t here[4], next[4], fraction[4];
        for (int i = 0; i < 4; ++i) {
            const uint32_t position = positions[i];
            const uint32_t at = decoded + (position >> 16) * 2;
            here[i] = (uint32_t(half(at)) & 0xFFFF) * 0x10001;
            next[i] = (uint32_t(half(at + 2)) & 0xFFFF) * 0x10001;
            fraction[i] = (position & 0xFFFF) * 0x10001;
        }
        const Halves first = load_halves(here);
        const Halves sample = plus_clamped(first, share(minus_clamped(load_halves(next), first), load_halves(fraction)));
        store_halves(target, plus_clamped(load_halves(target), share(sample, volume)));
        for (uint32_t i = 0, last = positions[3]; i < 4; ++i) positions[i] = last += uint32_t(step);
        target += 16;
        left -= 4;
    } while (left > 0);
}

void decode_vectors(const int8_t (&codes)[8], int scale, const int16_t (&factors)[2][8], int32_t before, int32_t last, int16_t (&made)[8]) {
    // Each code counts at its own sample and, times a factor, at the later ones.
    const Halves factor = load_halves(factors[1]);
    Lanes residue = pair_sum(lanes_up<1>(factor), codes[0], lanes_up<2>(factor), codes[1]);
    residue = plus(residue, pair_sum(lanes_up<3>(factor), codes[2], lanes_up<4>(factor), codes[3]));
    residue = plus(residue, pair_sum(lanes_up<5>(factor), codes[4], lanes_up<6>(factor), codes[5]));
    alignas(16) int16_t own[8];
    for (int i = 0; i < 8; ++i) own[i] = codes[i];
    residue = plus(residue, pair_sum(lanes_up<7>(factor), codes[6], load_halves(own), 0x800));
    const Lanes scaled_residue = up_all(residue, scale);
    if (scale == 15 || any(differ(down_all_signed(scaled_residue, scale), residue))) [[unlikely]]
        return decode_samples(codes, scale, factors, before, last, made);
    const Lanes predicted = pair_sum(load_halves(factors[0]), before, factor, last);
    // (a + b) >> 11, where the sum may need 33 bits.
    const Lanes cut = all(0x7FF);
    const Lanes sum = plus(plus(down_signed<11>(scaled_residue), down_signed<11>(predicted)), down<11>(plus(both(scaled_residue, cut), both(predicted, cut))));
    store_halves(made, narrow_clamped(sum));
}

void rows_vectors(const int32_t (&left)[2][4], const Matrix& right, int32_t (&made)[2][4]) {
    Products sum{};
    Lanes large = all(0), uppers{};
    for (int i = 0; i < 4; ++i) {
        const Lanes factor = list(left[0][i], left[0][i], left[0][i], left[0][i], left[1][i], left[1][i], left[1][i], left[1][i]);
        const auto& row = right.at[i];
        const Lanes other = list(row[0], row[1], row[2], row[3], row[0], row[1], row[2], row[3]);
        large = either(large, outside_half(factor));
        sum = plus(sum, without_16(products(factor, other)));
        if (i == 3) uppers = times(down_signed<16>(factor), down_signed<16>(other));
    }
    const Products before = less_upper(sum, uppers);
    // Factors below 2^30 keep the sum in 64 bits.
    if (any_negative(large) || any_wide(sum) || any_wide(before)) [[unlikely]] return multiply_rows(left, right, made);
    const Lanes result = from_16(sum);
    std::memcpy(made, &result, sizeof(made));
}

void light_vectors(const Normals& normals, uint32_t light, int16_t (&shares)[8], int16_t (&lit)[16]) {
    alignas(16) int16_t toward[3][8], color[8];
    for (uint32_t i = 0; i < 8; ++i) {
        for (uint32_t axis = 0; axis < 3; ++axis) toward[axis][i] = int16_t(byte(light + 0x18 + (i & 1) * 4 + axis) << 8);
        color[i] = int16_t(byte(light + 8 + i) << 7);
    }
    const auto part = [&](int axis) { return rounded_times(load_halves(normals.at[axis]), load_halves(toward[axis])); };
    const Halves share = plus_clamped(plus_clamped(part(0), part(1)), part(2)), colors = load_halves(color);
    store_halves(shares, share);
    for (int pair = 0; pair < 2; ++pair)
        store_halves(lit + pair * 8, plus_clamped(load_halves(lit + pair * 8), not_negative(rounded_times(colors, pair == 0 ? four_each<0>(share) : four_each<1>(share)))));
}

constexpr Table vector_kernels{vector_kind, triangle_vectors, points_vectors, mix_vectors, decode_vectors, rows_vectors, light_vectors};

#if defined(__x86_64__)
#if defined(__clang__)
#pragma clang attribute pop
#else
#pragma GCC pop_options
#endif
#endif
