#include "sdk_printf.h"

extern "C" {
void func_80019EC4(uint8_t*, recomp_context*); // to, from, bytes: memcpy
void func_8007BA60(uint8_t*, recomp_context*); // s0 conversion, s1 digits, s2 exponent, s3 count, s4 letter: lays them out
void func_8007C620(uint8_t*, recomp_context*); // out s32[2], dividend, divisor: quotient and remainder
}

// How printf writes floating-point numbers: func_8007BFD0 finds the decimal
// digits and func_8007BA60 lays them out as 'e', 'f' or 'g' ask for. Names in
// the comments are the public ones. Any thread; no state but the conversion's.
namespace {
using namespace wdc::printf;

constexpr gpr powers_of_ten = address(0x800A1C50); // float64[9]: 10^1, 10^2, 10^4, ... 10^256
constexpr gpr nan_text = address(0x800A1C98), infinity_text = address(0x800A1C9C); // "NaN", "Inf"
constexpr gpr zero_digit = address(0x800A1CA0);    // "0"
constexpr gpr digit_group = address(0x800A1CA8);   // float64: 10^8
constexpr int digits_per_group = 8, most_digits = 19;
constexpr int exponent_bias = 0x3FE, special_exponent = 0x7FF; // a float64 is 0.5 to 1 times 2^(exponent - bias)

constexpr bool general(char letter) { return letter == 'g' || letter == 'G'; }
int32_t smaller(int32_t a, int32_t b) { return a < b ? a : b; }

// Multiplies by 10^power.
double times_ten_to(uint8_t* rdram, double product, int32_t power) {
    for (int bit = 0; power > 0; power >>= 1, ++bit)
        if (power & 1) product *= load_double(rdram, powers_of_ten, bit * 8);
    return product;
}

class Layout {
public:
    Layout(uint8_t* rdram, const Frame& frame, const Conversion& to, gpr digits, int16_t count)
        : rdram(rdram), frame(frame), to(to), digits(digits), count(count) {}

    // `whole` digits come before the point; a negative number of them is that
    // of zeros right after it.
    void fixed(int16_t whole, char letter) {
        if (letter != 'f') {
            if (!to.has(hash) && count < to[precision]) to[precision] = count;
            to[precision] -= whole;
            if (to[precision] < 0) to[precision] = 0;
        }
        if (whole <= 0) {
            to.append('0');
            if (shows_point()) to.append('.');
            if (to[precision] < -whole) whole = -to[precision];
            to[zeros_between] = -whole;
            to[precision] += whole;
            count = smaller(to[precision], count);
            to[length_after] = count;
            copy(0, count);
            to[zeros_last] = to[precision] - count;
        } else if (count < whole) {
            copy(0, count);
            to[length] += count;
            to[zeros_between] = whole - count;
            if (shows_point()) to.append('.', length_after);
            to[zeros_last] = to[precision];
        } else {
            copy(0, whole);
            to[length] += whole;
            count -= whole;
            if (shows_point()) to.append('.');
            fraction(whole);
        }
    }

    void scientific(int16_t exponent, char letter) {
        if (general(letter)) {
            to[precision] = smaller(to[precision], count) - 1;
            if (to[precision] < 0) to[precision] = 0;
            letter = letter == 'g' ? 'e' : 'E';
        }
        to.append(MEM_BU(0, digits));
        if (shows_point()) to.append('.');
        if (to[precision] > 0) {
            --count;
            fraction(1);
        }
        const gpr start = ADD32(to[text], to[length]);
        int32_t used = 0;
        const auto put = [&](char character) { MEM_B(used++, start) = character; };
        put(letter);
        put(exponent < 0 ? '-' : '+');
        int32_t left = exponent < 0 ? -exponent : exponent;
        if (left >= 1000) put('0' + left / 1000);
        if (left >= 100) put('0' + left / 100 % 10);
        put('0' + left / 10 % 10);
        put('0' + left % 10);
        to[length_after] = start + used - to[text] - to[length];
    }

private:
    uint8_t* rdram;
    const Frame& frame;
    const Conversion& to;
    gpr digits;
    int16_t count;

    bool shows_point() const { return to[precision] > 0 || to.has(hash); }
    void copy(int32_t first, int32_t bytes) const {
        frame.call(func_80019EC4, ADD32(to[text], to[length]), ADD32(digits, first), bytes);
    }
    // The digits from `first` on, and zeros up to the precision.
    void fraction(int32_t first) {
        count = smaller(to[precision], count);
        copy(first, count);
        to[length] += count;
        to[zeros_between] = to[precision] - count;
    }
};
}

// USA func_8007BA60(s0 conversion, s1 digits, s2 s16 exponent, s3 s16 count, s4 u8
// letter): writes digits, the first of which counts 10^exponent. No digits
// stand for 0. The compiler gave this static function registers of its own
// choice, but it still stores three of them where its caller keeps arguments.
// _Genld.
extern "C" void func_8007BA60(uint8_t* rdram, recomp_context* ctx) {
    const Conversion to(rdram, ctx->r16);
    gpr digits = ctx->r17;
    const int16_t exponent = ctx->r18;
    int16_t count = ctx->r19;
    const char letter = ctx->r20;
    MEM_W(0x04, ctx->r29) = ctx->r20;
    MEM_W(0x0C, ctx->r29) = ctx->r19;
    MEM_W(0x10, ctx->r29) = ctx->r18;
    const Frame frame(rdram, ctx, 0x18);
    if (count <= 0) {
        digits = zero_digit;
        count = 1;
    }
    Layout layout(rdram, frame, to, digits, count);
    if (letter == 'f' || (general(letter) && exponent >= -4 && exponent < to[precision])) layout.fixed(exponent + 1, letter);
    else layout.scientific(exponent, letter);
    if (!to.filled_with_zeros()) return;
    const int32_t used = to[prefix_length] + to[length] + to[zeros_between] + to[length_after] + to[zeros_last];
    if (used < to[width]) to[zeros_first] = to[width] - used;
}

// USA func_8007BFD0(conversion, u8 letter): writes the float64 of the conversion,
// whose sign is already written. The precision is 6 when there is none. The
// value is scaled to about eight digits before the point, and each group of
// eight digits taken from it as an integer: never more than 24 in all, of which
// the last ones are not exact. Halves round up, but 'f' never rounds a number
// up whose first digit is not shown: 0.96 with "%.0f" gives 0. Denormal
// numbers count as 0. _Ldtob.
extern "C" void func_8007BFD0(uint8_t* rdram, recomp_context* ctx) {
    const Conversion to(rdram, ctx->r4);
    const char letter = uint8_t(ctx->r5);
    const Frame frame(rdram, ctx, 0xD0);
    const gpr buffer = frame.local(0xB0), division = frame.local(0x74); // u8[32]; s32 quotient, remainder
    if (to[precision] < 0) to[precision] = 6;
    else if (to[precision] == 0 && general(letter)) to[precision] = 1;

    double left = load_double(rdram, to.address(), value);
    const int32_t binary = to[value] >> 20 & special_exponent;
    if (binary == special_exponent) {
        const bool not_a_number = (to[value] & 0xFFFFF) != 0 || to[value + 4] != 0;
        to[length] = 3;
        frame.call(func_80019EC4, to[text], not_a_number ? nan_text : infinity_text, 3);
        return;
    }

    gpr digits = buffer;
    int16_t exponent = 0, count = 0;
    if (binary > 0) {
        to[value] = (to[value] & 0x800FFFFF) | 0x3FF00000; // unused afterwards
        if (left < 0.0) left = -left;
        exponent = (binary - exponent_bias) * 30103 / 100000 - 4; // log10(2)
        if (exponent < 0) {
            exponent = -((3 - exponent) & ~3);
            left = times_ten_to(rdram, left, -exponent);
        } else if (exponent > 0) {
            exponent &= ~3;
            left /= times_ten_to(rdram, 1.0, exponent);
        }

        // One zero in front, for rounding up into.
        digits = ADD32(buffer, 1);
        MEM_B(0, buffer) = '0';
        int32_t wanted = smaller(to[precision] + (letter == 'f' ? exponent + 10 : 6), most_digits), generated = 0;
        while (wanted > 0 && left > 0.0) {
            int32_t group = TRUNC_W_D(left);
            wanted -= digits_per_group;
            if (wanted > 0) left = (left - group) * load_double(rdram, digit_group);
            generated += digits_per_group;
            for (int i = 1; i <= digits_per_group; ++i) {
                int32_t digit = 0;
                if (group > 0) {
                    frame.call(func_8007C620, division, group, 10);
                    group = MEM_W(0, division);
                    digit = MEM_W(4, division);
                }
                MEM_B(generated - i, digits) = '0' + digit;
            }
        }

        for (exponent += digits_per_group - 1; MEM_BU(0, digits) == '0'; digits = ADD32(digits, 1)) {
            --generated;
            --exponent;
        }
        count = to[precision] + (letter == 'f' ? exponent + 1 : letter == 'e' || letter == 'E' ? 1 : 0);
        count = smaller(generated, count);
        if (count > 0) {
            const bool up = count < generated && MEM_BU(count, digits) >= '5';
            const char dropped = up ? '9' : '0';
            int32_t last = count - 1;
            for (; MEM_BU(last, digits) == dropped; --last) --count;
            if (up) ++MEM_B(last, digits);
            if (last < 0) {
                digits = ADD32(digits, -1);
                ++count;
                ++exponent;
            }
        }
    }

    gpr* const registers[] = {&ctx->r16, &ctx->r17, &ctx->r18, &ctx->r19, &ctx->r20};
    const gpr arguments[] = {to.address(), digits, exponent, count, uint8_t(letter)};
    gpr saved[5];
    for (int i = 0; i < 5; ++i) {
        saved[i] = *registers[i];
        *registers[i] = arguments[i];
    }
    frame.call(func_8007BA60);
    for (int i = 0; i < 5; ++i) *registers[i] = saved[i];
}
