#include "sdk_printf.h"

extern "C" {
void func_8007196C(uint8_t*, recomp_context*); // u64, u64: remainder, v0:v1
void func_800719A8(uint8_t*, recomp_context*); // u64, u64: quotient, v0:v1
void func_80019EC4(uint8_t*, recomp_context*); // to, from, bytes: memcpy
void func_80079BE0(uint8_t*, recomp_context*); // -, letter, argument list, scratch; s0: conversion. Converts a value
void func_8007A250(uint8_t*, recomp_context*); // output, its state, format, argument list: characters written
void func_8007B74C(uint8_t*, recomp_context*); // text: length
void func_8007B774(uint8_t*, recomp_context*); // text, character: its place or 0
void func_8007B7C0(uint8_t*, recomp_context*); // conversion, letter: writes an integer
void func_8007BFD0(uint8_t*, recomp_context*); // conversion, letter: writes a floating-point number
void func_8007C520(uint8_t*, recomp_context*); // out s64[2], unused, s64, s64: quotient and remainder
}

// printf of the C library, down to integers; src/sdk_printf_float.cpp has the
// rest. Names in the comments are the public ones (_Printf, _Putfld, _Litob).
// Any thread. The only state is on the caller's stack.
namespace {
using namespace wdc::printf;

constexpr gpr append_to_text = address(0x80074250);   // func_80074250
constexpr gpr size_letters = address(0x800A1AD0);     // "hlL"
constexpr gpr flag_letters = address(0x800A1AD4);     // " +-#0"
constexpr gpr flag_bits = address(0x800A1ADC);        // s32[6], the last for the terminator: 0
constexpr gpr spaces = address(0x80099F30), zeros = address(0x80099F54); // 32 characters each
constexpr int padding_at_once = 32;
constexpr gpr lower_digits = address(0x80099FD0), upper_digits = address(0x80099FE4);
constexpr int largest_number = 999; // a width or precision takes no more digits from there on

bool is_digit(uint8_t character) { return character >= '0' && character <= '9'; }

// Takes arguments from a list whose place is in guest memory.
class Arguments {
public:
    Arguments(uint8_t* rdram, gpr list) : rdram(rdram), list(list) {}
    int32_t word() const {
        const gpr at = (MEM_W(0, list) + 3) & ~3;
        MEM_W(0, list) = ADD32(at, 4);
        return MEM_W(0, at);
    }
    void wide(const Conversion& to) const {
        const gpr at = (MEM_W(0, list) + 7) & ~7;
        MEM_W(0, list) = ADD32(at, 8);
        to[value] = MEM_W(0, at);
        to[value + 4] = MEM_W(4, at);
    }
    // The compiler marks a list that starts at f12 or f14, saved below the
    // integer registers, with 1 or 2 in the low bits. No list here has them.
    double real() const {
        const int32_t place = MEM_W(0, list);
        const bool first = place & 1, second = place & 2;
        const gpr after = first ? place + 7 : second ? place + 10 : ((place + 7) & ~7) + 8;
        MEM_W(0, list) = after;
        return load_double(rdram, ADD32(after, first ? -0x16 : second ? -0x28 : 0), -8);
    }

private:
    uint8_t* rdram;
    gpr list;
};

void store_long(const Conversion& to, int32_t number) {
    to[value] = number >> 31;
    to[value + 4] = number;
}
void take_integer(const Conversion& to, const Arguments& arguments) {
    if (to.size_letter() == 'L') arguments.wide(to);
    else store_long(to, arguments.word());
}
}

// USA func_80074250(end of the text, characters, count): appends them and
// returns the new end. The output function of sprintf. proutSprintf.
extern "C" void func_80074250(uint8_t* rdram, recomp_context* ctx) {
    const int32_t count = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = ADD32(frame.call(func_80019EC4, ctx->r4, ctx->r5, count), count);
}

// USA func_80074274(out, format, values...): writes the text and a terminator.
// Returns its length. It has no limit: the caller's buffer must hold it. sprintf.
extern "C" void func_80074274(uint8_t* rdram, recomp_context* ctx) {
    const gpr out = ctx->r4, format = ctx->r5;
    MEM_W(0x08, ctx->r29) = ctx->r6; // the values continue on the caller's stack
    MEM_W(0x0C, ctx->r29) = ctx->r7;
    const Frame frame(rdram, ctx, 0x20);
    const int32_t count = frame.call(func_8007A250, append_to_text, out, format, frame.local(0x28));
    if (count >= 0) MEM_B(count, out) = 0;
    ctx->r2 = count;
}

// USA func_80079BE0(-, u8 letter, argument list, scratch; s0 conversion): takes
// the value of one conversion and writes it. The prefix goes into `scratch`,
// digits follow it there. An unknown letter gives itself. A long that is
// written without a sign keeps its sign bits: -1 with "%lx" gives 16 digits.
// _Putfld, whose first argument the compiler moved into s0.
extern "C" void func_80079BE0(uint8_t* rdram, recomp_context* ctx) {
    const uint8_t letter = ctx->r5;
    const gpr scratch = ctx->r7;
    const Conversion to(rdram, ctx->r16);
    const Arguments arguments(rdram, ctx->r6);
    const Frame frame(rdram, ctx, 0x18);
    const auto prefix = [&](char character) {
        MEM_B(0, ADD32(scratch, to[prefix_length])) = character;
        ++to[prefix_length];
    };
    const auto sign = [&](bool negative) {
        if (negative) prefix('-');
        else if (to.has(plus)) prefix('+');
        else if (to.has(space)) prefix(' ');
    };
    const auto write = [&](recomp_func_t* writer, char as) {
        to[text] = ADD32(scratch, to[prefix_length]);
        frame.call(writer, to.address(), as);
    };

    for (int part : parts) to[part] = 0;
    switch (letter) {
    case 'c':
        prefix(arguments.word());
        break;
    case 'd':
    case 'i':
        take_integer(to, arguments);
        if (to.size_letter() == 'h') store_long(to, int16_t(to[value + 4]));
        sign(to[value] < 0);
        write(func_8007B7C0, letter);
        break;
    case 'X':
    case 'o':
    case 'u':
    case 'x':
        take_integer(to, arguments);
        if (to.size_letter() == 'h' || to.size_letter() == 0) {
            to[value] = 0;
            if (to.size_letter() == 'h') to[value + 4] &= 0xFFFF;
        }
        if (to.has(hash)) {
            prefix('0');
            if (letter == 'x' || letter == 'X') prefix(letter);
        }
        write(func_8007B7C0, letter);
        break;
    case 'E':
    case 'G':
    case 'e':
    case 'f':
    case 'g':
        store_double(rdram, to.address(), value, arguments.real());
        sign(to[value] < 0);
        write(func_8007BFD0, letter);
        break;
    case 'n': {
        const gpr out = arguments.word();
        if (to.size_letter() == 'h') {
            MEM_H(0, out) = to[written];
        } else if (to.size_letter() == 'L') {
            MEM_W(0, out) = 0;
            MEM_W(4, out) = to[written];
        } else {
            MEM_W(0, out) = to[written];
        }
        break;
    }
    case 'p':
        store_long(to, arguments.word());
        write(func_8007B7C0, 'x');
        break;
    case 's': {
        to[text] = arguments.word();
        const int32_t whole = frame.call(func_8007B74C, to[text]);
        to[length] = to[precision] >= 0 && to[precision] < whole ? to[precision] : whole;
        break;
    }
    default: // '%' too
        prefix(letter);
    }
}

// USA func_8007A250(output, its state, format, argument list): printf for any
// output. `output(state, characters, count)` returns the next state, or 0 to
// stop. Returns the number of characters. _Printf.
extern "C" void func_8007A250(uint8_t* rdram, recomp_context* ctx) {
    const gpr output = ctx->r4;
    gpr state = ctx->r5, format = ctx->r6;
    MEM_W(0x0C, ctx->r29) = ctx->r7;
    const Frame frame(rdram, ctx, 0xD8);
    const gpr scratch = frame.local(0x74), list = frame.local(0xE4); // u8[44]; the last argument's own place
    const Conversion to(rdram, frame.local(0xA0));
    const Arguments arguments(rdram, list);

    // False once the output has refused.
    const auto put = [&](gpr characters, int32_t count) {
        if (count <= 0) return true;
        state = frame.call(LOOKUP_FUNC(output), state, characters, count);
        if (state == 0) return false;
        to[written] += count;
        return true;
    };
    const auto pad = [&](gpr with, int32_t count) {
        for (; count > 0; count -= padding_at_once)
            if (!put(with, count < padding_at_once ? count : padding_at_once)) return false;
        return true;
    };
    const auto next = [&] { return MEM_BU(0, format); };
    const auto skip = [&] { format = ADD32(format, 1); };
    // A width or a precision; "*" takes it from the arguments.
    const auto read_number = [&](int field) {
        if (next() == '*') {
            to[field] = arguments.word();
            skip();
            return;
        }
        for (to[field] = 0; is_digit(next()); skip())
            if (to[field] < largest_number) to[field] = next() - '0' + to[field] * 10;
    };

    for (to[written] = 0;; skip()) {
        const gpr plain = format;
        while (next() != 0 && next() != '%') skip();
        const bool ended = next() == 0;
        if (!put(plain, format - plain) || ended) break;
        skip();

        to[flags] = 0;
        while (const gpr found = frame.call(func_8007B774, flag_letters, next())) {
            to[flags] |= MEM_W(0, ADD32(flag_bits, (found - flag_letters) * 4));
            skip();
        }
        const bool from_arguments = next() == '*';
        read_number(width);
        if (from_arguments && to[width] < 0) {
            to[width] = -to[width];
            to[flags] |= minus;
        }
        to[precision] = -1;
        if (next() == '.') {
            skip();
            read_number(precision);
        }
        MEM_B(size, to.address()) = 0;
        if (frame.call(func_8007B774, size_letters, next()) != 0) {
            MEM_B(size, to.address()) = next();
            skip();
        }
        if (to.size_letter() == 'l' && next() == 'l') {
            MEM_B(size, to.address()) = 'L';
            skip();
        }

        const gpr saved = ctx->r16;
        ctx->r16 = to.address();
        frame.call(func_80079BE0, 0, next(), list, scratch);
        ctx->r16 = saved;

        for (int part : parts) to[width] -= to[part];
        if (!to.has(minus) && !pad(spaces, to[width])) break;
        if (!put(scratch, to[prefix_length]) || !pad(zeros, to[zeros_first]) || !put(to[text], to[length]) ||
            !pad(zeros, to[zeros_between]) || !put(ADD32(to[text], to[length]), to[length_after]) ||
            !pad(zeros, to[zeros_last])) break;
        if (to.has(minus) && !pad(spaces, to[width])) break;
    }
    ctx->r2 = to[written];
}

// USA func_8007B7C0(conversion, u8 letter): writes the 64-bit integer at the
// conversion's text, in base 8 for 'o', 16 for 'x' and 'X' and else 10. Zero
// with a precision of 0 has no digits. _Litob.
extern "C" void func_8007B7C0(uint8_t* rdram, recomp_context* ctx) {
    constexpr int longest = 24; // digits
    const Conversion to(rdram, ctx->r4);
    const uint8_t letter = ctx->r5;
    const Frame frame(rdram, ctx, 0x90);
    const gpr digits = frame.local(0x78), division = frame.local(0x50); // u8[24]; s64 quotient, remainder
    const gpr figures = letter == 'X' ? upper_digits : lower_digits;
    const int32_t base = letter == 'o' ? 8 : letter == 'x' || letter == 'X' ? 16 : 10;

    int32_t high = to[value], low = to[value + 4], first = longest;
    if ((letter == 'd' || letter == 'i') && high < 0) {
        high = ~high + (low == 0);
        low = -uint32_t(low);
    }
    const auto put_first = [&](gpr digit) { MEM_B(--first, digits) = MEM_BU(0, ADD32(figures, digit)); };
    if (high != 0 || low != 0 || to[precision] != 0) {
        frame.call(func_8007196C, high, low, 0, base);
        put_first(ctx->r3);
    }
    frame.call(func_800719A8, high, low, 0, base);
    to[value] = ctx->r2;
    to[value + 4] = ctx->r3;
    while ((to[value] > 0 || (to[value] == 0 && to[value + 4] != 0)) && first > 0) {
        frame.call(func_8007C520, division, 0, to[value], to[value + 4], 0, base);
        to[value] = MEM_W(0, division);
        to[value + 4] = MEM_W(4, division);
        put_first(MEM_W(12, division));
    }
    to[length] = longest - first;
    frame.call(func_80019EC4, to[text], ADD32(digits, first), to[length]);
    if (to[length] < to[precision]) to[zeros_first] = to[precision] - to[length];
    if (to[precision] < 0 && to.filled_with_zeros()) {
        const int32_t missing = to[width] - to[prefix_length] - to[zeros_first] - to[length];
        if (missing > 0) to[zeros_first] += missing;
    }
}
