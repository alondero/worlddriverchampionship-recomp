#pragma once
#include "guest_call.h"

// One conversion of the C library's printf, which its functions build up
// together (_Pft in the public source). The converted text has up to six parts,
// in this order: a prefix from the scratch buffer, zeros, digits, zeros, more
// digits, zeros. Spaces fill it up to the field's width.
namespace wdc::printf {
using namespace wdc::guest;

inline constexpr int value = 0x00;    // s64 or float64
inline constexpr int text = 0x08;     // where the digits, or the string, are
inline constexpr int prefix_length = 0x0C, zeros_first = 0x10, length = 0x14, zeros_between = 0x18, length_after = 0x1C,
    zeros_last = 0x20;                // s32: n0, nz0, n1, nz1, n2, nz2
inline constexpr int parts[] = {prefix_length, zeros_first, length, zeros_between, length_after, zeros_last};
inline constexpr int precision = 0x24, width = 0x28; // s32; a precision of -1 is none
inline constexpr int written = 0x2C;  // s32, characters so far
inline constexpr int flags = 0x30;    // s32
inline constexpr int size = 0x34;     // char: 'h', 'l', 'L' for long double or "ll", or 0

inline constexpr int space = 1, plus = 2, minus = 4, hash = 8, zero = 16;

class Conversion {
public:
    Conversion(uint8_t* rdram, gpr at) : rdram(rdram), at(at) {}
    gpr address() const { return at; }
    int32_t& operator[](int field) const { return MEM_W(field, at); }
    bool has(int flag) const { return ((*this)[flags] & flag) != 0; }
    char size_letter() const { return MEM_BU(size, at); }
    // A minus flag takes back the zero flag.
    bool filled_with_zeros() const { return ((*this)[flags] & (zero | minus)) == zero; }
    // Puts a character after the digits and counts it in `count`.
    void append(char character, int count = length) const {
        const gpr end = ADD32((*this)[text], (*this)[length]);
        MEM_B(0, end) = character;
        ++(*this)[count];
    }

private:
    uint8_t* rdram;
    gpr at;
};
}
