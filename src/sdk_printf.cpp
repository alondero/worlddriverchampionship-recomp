#include "sdk_printf.h"
#include "guest_entries.h"
#include "guest_globals.h"
#include "guest_texts.h"

extern "C" {
void sdk_ull_rem(uint8_t*, recomp_context*); // u64, u64: remainder, v0:v1
void sdk_ull_div(uint8_t*, recomp_context*); // u64, u64: quotient, v0:v1
void memory_copy(uint8_t*, recomp_context*); // to, from, bytes: memcpy
void sdk_Putfld(uint8_t*, recomp_context*); // -, letter, argument list, scratch; s0: conversion. Converts a value
void sdk_Printf(uint8_t*, recomp_context*); // output, its state, format, argument list: characters written
void sdk_strlen(uint8_t*, recomp_context*); // text: length
void sdk_strchr(uint8_t*, recomp_context*); // text, character: its place or 0
void sdk_Litob(uint8_t*, recomp_context*); // conversion, letter: writes an integer
void sdk_Ldtob(uint8_t*, recomp_context*); // conversion, letter: writes a floating-point number
void sdk_lldiv(uint8_t*, recomp_context*); // out s64[2], unused, s64, s64: quotient and remainder
}

// printf of the C library, down to integers; src/sdk_printf_float.cpp has the
// rest. Names in the comments are the public ones (_Printf, _Putfld, _Litob).
// Any thread. The only state is on the caller's stack.
namespace {
using namespace wdc::printf;

constexpr gpr append_to_text = address(entry::sdk_proutSprintf);   // sdk_proutSprintf
constexpr int padding_at_once = 32;
constexpr int largest_number = 999; // a width or precision takes no more digits from there on

bool is_digit(uint8_t character) { return character >= '0' && character <= '9'; }

// Takes arguments from a list whose place is in guest memory.
class Arguments {
    static constexpr int word_bytes = 4, wide_bytes = 8, low_word = 4;
    // What the library adds for a list that starts at f12 or f14. No list here does.
    static constexpr int from_f12 = -0x16, from_f14 = -0x28;

public:
    Arguments(uint8_t* rdram, gpr list) : rdram(rdram), list(list) {}
    int32_t word() const {
        const gpr at = (AT_W(list) + 3) & ~3;
        AT_W(list) = ADD32(at, word_bytes);
        return AT_W(at);
    }
    void wide(const Conversion& to) const {
        const gpr at = (AT_W(list) + 7) & ~7;
        AT_W(list) = ADD32(at, wide_bytes);
        to[value] = AT_W(at);
        to[value_low] = MEM_W(low_word, at);
    }
    // The compiler marks a list that starts at f12 or f14, saved below the
    // integer registers, with 1 or 2 in the low bits. No list here has them.
    double real() const {
        const int32_t place = AT_W(list);
        const bool first = place & 1, second = place & 2;
        const gpr after = first ? place + 7 : second ? place + 10 : ((place + 7) & ~7) + 8;
        AT_W(list) = after;
        return load_double(rdram, ADD32(after, first ? from_f12 : second ? from_f14 : 0), -wide_bytes);
    }

private:
    uint8_t* rdram;
    gpr list;
};

void store_long(const Conversion& to, int32_t number) {
    to[value] = number >> 31;
    to[value_low] = number;
}
void take_integer(const Conversion& to, const Arguments& arguments) {
    if (to.size_letter() == 'L') arguments.wide(to);
    else store_long(to, arguments.word());
}
}

// sdk_proutSprintf(end of the text, characters, count): appends them and
// returns the new end. The output function of sprintf. proutSprintf.
extern "C" void sdk_proutSprintf(uint8_t* rdram, recomp_context* ctx) {
    const int32_t count = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = ADD32(frame.call(memory_copy, ctx->r4, ctx->r5, count), count);
}

// sdk_sprintf(out, format, values...): writes the text and a terminator.
// Returns its length. It has no limit: the caller's buffer must hold it. sprintf.
extern "C" void sdk_sprintf(uint8_t* rdram, recomp_context* ctx) {
    const gpr out = ctx->r4, format = ctx->r5;
    wdc::guest::argument(rdram, ctx, 3) = ctx->r6; // the values continue on the caller's stack
    wdc::guest::argument(rdram, ctx, 4) = ctx->r7;
    const Frame frame(rdram, ctx, 0x20);
    const int32_t count = frame.call(sdk_Printf, append_to_text, out, format, frame.local(0x28));
    if (count >= 0) MEM_B(count, out) = 0;
    ctx->r2 = count;
}

// sdk_Putfld(-, u8 letter, argument list, scratch; s0 conversion): takes
// the value of one conversion and writes it. The prefix goes into `scratch`,
// digits follow it there. An unknown letter gives itself. A long that is
// written without a sign keeps its sign bits: -1 with "%lx" gives 16 digits.
// _Putfld, whose first argument the compiler moved into s0.
extern "C" void sdk_Putfld(uint8_t* rdram, recomp_context* ctx) {
    const uint8_t letter = ctx->r5;
    const gpr scratch = ctx->r7;
    const Conversion to(rdram, ctx->r16);
    const Arguments arguments(rdram, ctx->r6);
    const Frame frame(rdram, ctx, 0x18);
    const auto prefix = [&](char character) {
        AT_B(ADD32(scratch, to[prefix_length])) = character;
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
        if (to.size_letter() == 'h') store_long(to, int16_t(to[value_low]));
        sign(to[value] < 0);
        write(sdk_Litob, letter);
        break;
    case 'X':
    case 'o':
    case 'u':
    case 'x':
        take_integer(to, arguments);
        if (to.size_letter() == 'h' || to.size_letter() == 0) {
            to[value] = 0;
            if (to.size_letter() == 'h') to[value_low] &= 0xFFFF;
        }
        if (to.has(hash)) {
            prefix('0');
            if (letter == 'x' || letter == 'X') prefix(letter);
        }
        write(sdk_Litob, letter);
        break;
    case 'E':
    case 'G':
    case 'e':
    case 'f':
    case 'g':
        store_double(rdram, to.address(), value, arguments.real());
        sign(to[value] < 0);
        write(sdk_Ldtob, letter);
        break;
    case 'n': {
        const gpr out = arguments.word();
        if (to.size_letter() == 'h') {
            AT_H(out) = to[written];
        } else if (to.size_letter() == 'L') {
            constexpr int high_word = 0x0, low_word = 0x4;
            MEM_W(high_word, out) = 0;
            MEM_W(low_word, out) = to[written];
        } else {
            AT_W(out) = to[written];
        }
        break;
    }
    case 'p':
        store_long(to, arguments.word());
        write(sdk_Litob, 'x');
        break;
    case 's': {
        to[text] = arguments.word();
        const int32_t whole = frame.call(sdk_strlen, to[text]);
        to[length] = to[precision] >= 0 && to[precision] < whole ? to[precision] : whole;
        break;
    }
    default: // '%' too
        prefix(letter);
    }
}

// sdk_Printf(output, its state, format, argument list): printf for any
// output. `output(state, characters, count)` returns the next state, or 0 to
// stop. Returns the number of characters. _Printf.
extern "C" void sdk_Printf(uint8_t* rdram, recomp_context* ctx) {
    const gpr output = ctx->r4;
    gpr state = ctx->r5, format = ctx->r6;
    wdc::guest::argument(rdram, ctx, 4) = ctx->r7;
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
    const auto next = [&] { return AT_BU(format); };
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
        while (const gpr found = frame.call(sdk_strchr, rom_text::plus_0, next())) {
            to[flags] |= AT_W(ADD32(globals::printf_flag_bits, (found - rom_text::plus_0) * 4));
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
        if (frame.call(sdk_strchr, rom_text::hll, next()) != 0) {
            MEM_B(size, to.address()) = next();
            skip();
        }
        if (to.size_letter() == 'l' && next() == 'l') {
            MEM_B(size, to.address()) = 'L';
            skip();
        }

        const gpr saved = ctx->r16;
        ctx->r16 = to.address();
        frame.call(sdk_Putfld, 0, next(), list, scratch);
        ctx->r16 = saved;

        for (int part : parts) to[width] -= to[part];
        if (!to.has(minus) && !pad(globals::printf_spaces, to[width])) break;
        if (!put(scratch, to[prefix_length]) || !pad(globals::printf_zeros, to[zeros_first]) || !put(to[text], to[length]) ||
            !pad(globals::printf_zeros, to[zeros_between]) || !put(ADD32(to[text], to[length]), to[length_after]) ||
            !pad(globals::printf_zeros, to[zeros_last])) break;
        if (to.has(minus) && !pad(globals::printf_spaces, to[width])) break;
    }
    ctx->r2 = to[written];
}

// sdk_Litob(conversion, u8 letter): writes the 64-bit integer at the
// conversion's text, in base 8 for 'o', 16 for 'x' and 'X' and else 10. Zero
// with a precision of 0 has no digits. _Litob.
extern "C" void sdk_Litob(uint8_t* rdram, recomp_context* ctx) {
    constexpr int longest = 24; // digits
    const Conversion to(rdram, ctx->r4);
    const uint8_t letter = ctx->r5;
    const Frame frame(rdram, ctx, 0x90);
    const gpr digits = frame.local(0x78), division = frame.local(0x50); // u8[24]; s64 quotient, remainder
    const gpr figures = letter == 'X' ? globals::printf_upper_digits : globals::printf_lower_digits;
    const int32_t base = letter == 'o' ? 8 : letter == 'x' || letter == 'X' ? 16 : 10;

    int32_t high = to[value], low = to[value_low], first = longest;
    if ((letter == 'd' || letter == 'i') && high < 0) {
        high = ~high + (low == 0);
        low = -uint32_t(low);
    }
    const auto put_first = [&](gpr digit) { MEM_B(--first, digits) = AT_BU(ADD32(figures, digit)); };
    if (high != 0 || low != 0 || to[precision] != 0) {
        frame.call(sdk_ull_rem, high, low, 0, base);
        put_first(ctx->r3);
    }
    frame.call(sdk_ull_div, high, low, 0, base);
    to[value] = ctx->r2;
    to[value_low] = ctx->r3;
    while ((to[value] > 0 || (to[value] == 0 && to[value_low] != 0)) && first > 0) {
        frame.call(sdk_lldiv, division, 0, to[value], to[value_low], 0, base);
        to[value] = MEM_W(LongLongDivision::quot, division);
        to[value_low] = MEM_W(LongLongDivision::quot_low, division);
        put_first(MEM_W(LongLongDivision::rem_low, division));
    }
    to[length] = longest - first;
    frame.call(memory_copy, to[text], ADD32(digits, first), to[length]);
    if (to[length] < to[precision]) to[zeros_first] = to[precision] - to[length];
    if (to[precision] < 0 && to.filled_with_zeros()) {
        const int32_t missing = to[width] - to[prefix_length] - to[zeros_first] - to[length];
        if (missing > 0) to[zeros_first] += missing;
    }
}
