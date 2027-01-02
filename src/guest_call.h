#pragma once
#include "recomp.h"
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#ifdef WDC_ORACLE
// tests/oracle/oracle.cpp observes every call a recovered body makes.
extern "C" void wdc_oracle_call(recomp_func_t* function, uint8_t* rdram, recomp_context* ctx, int count, int floats);
#endif

// o32 call plumbing for recovered source that still calls translated guest
// functions. A recovered body keeps its values in C++ locals, so it owns only
// what the ABI makes it responsible for: the stack frame it lends its callees
// and the caller's sp/ra. Guest thread only; nothing outlives the call.
namespace wdc::guest {

// Guest addresses are sign-extended in 64-bit GPRs, as the hardware holds them.
constexpr gpr address(uint32_t value) { return int32_t(value); }
constexpr uint32_t bits(gpr value) { return uint32_t(value); }

// The memory the game runs in, with an Expansion Pak, as cached addresses.
inline constexpr uint32_t ram = 0x80000000, ram_bytes = 0x800000, ram_end = ram + ram_bytes;
inline constexpr uint32_t program_start = 0x80000400; // the ROM's program is loaded here and starts here

// Exactly a float: an enum or a double would convert to one. Pass an enum's integer.
template <std::same_as<float> T> gpr word(T value) { return std::bit_cast<int32_t>(value); }
template <std::integral T> constexpr gpr word(T value) { return int32_t(value); }

// The value a pointer points at: an element of an array, a counter, a result
// that the caller wants there. A structure's first field has a name instead,
// MEM_W(Scene::left, scene). Like MEM_W they use the function's `rdram`.
#define AT_W(pointer) MEM_W(0, pointer)
#define AT_H(pointer) MEM_H(0, pointer)
#define AT_HU(pointer) MEM_HU(0, pointer)
#define AT_B(pointer) MEM_B(0, pointer)
#define AT_BU(pointer) MEM_BU(0, pointer)

inline float load_float(const uint8_t* rdram, gpr base, int offset = 0) {
    return std::bit_cast<float>(uint32_t(MEM_W(offset, base)));
}
inline void store_float(uint8_t* rdram, gpr base, int offset, float value) {
    MEM_W(offset, base) = std::bit_cast<int32_t>(value);
}

// The integers that a Global can be. A float32 and a Block have their own form.
template <typename T> concept GuestInteger = std::same_as<T, int32_t> || std::same_as<T, int16_t> || std::same_as<T, uint16_t>
    || std::same_as<T, int8_t> || std::same_as<T, uint8_t>;

// A variable at a fixed address; src/guest_globals.h names them all. It converts
// to its guest address. Called with the RDRAM, it is the value itself, and with
// a const RDRAM a copy of the value.
template <typename T> struct Global {
    static_assert(GuestInteger<T>, "no guest access has this type");
    uint32_t address;
    constexpr operator gpr() const { return guest::address(address); }

    T operator()(const uint8_t* rdram) const { return (*this)(const_cast<uint8_t*>(rdram)); }
    T& operator()(uint8_t* rdram) const {
        const gpr at = *this;
        if constexpr (std::same_as<T, int32_t>) return MEM_W(0, at);
        else if constexpr (std::same_as<T, int16_t>) return MEM_H(0, at);
        else if constexpr (std::same_as<T, uint16_t>) return MEM_HU(0, at);
        else if constexpr (std::same_as<T, int8_t>) return MEM_B(0, at);
        else return MEM_BU(0, at);
    }
};

// A float32, which memory holds as its bits.
template <> struct Global<float> {
    uint32_t address;
    constexpr operator gpr() const { return guest::address(address); }

    struct Value {
        uint8_t* rdram;
        gpr at;
        operator float() const { return load_float(rdram, at); }
        const Value& operator=(float value) const { store_float(rdram, at, 0, value); return *this; }
        const Value& operator=(const Value& other) const { return *this = float(other); }
    };
    float operator()(const uint8_t* rdram) const { return load_float(rdram, *this); }
    Value operator()(uint8_t* rdram) const { return {rdram, *this}; }
};

// A structure, table, buffer or text: only its address.
template <> struct Global<void> {
    uint32_t address;
    constexpr operator gpr() const { return guest::address(address); }
};
using Block = Global<void>;
template <typename T> constexpr gpr word(Global<T> global) { return global; }

inline double load_double(uint8_t* rdram, gpr base, int offset = 0) {
    return std::bit_cast<double>(uint64_t(LD(offset, base)));
}
inline void store_double(uint8_t* rdram, gpr base, int offset, double value) {
    SD(std::bit_cast<uint64_t>(value), offset, base);
}

// The words of a double passed to a variadic callee, high word first.
inline int32_t high_word(double value) { return int32_t(std::bit_cast<uint64_t>(value) >> 32); }
inline int32_t low_word(double value) { return int32_t(std::bit_cast<uint64_t>(value)); }

// Words at any alignment, as lwl/lwr and swl/swr access them.
inline int32_t load_unaligned(uint8_t* rdram, gpr base, int offset) {
    uint32_t word = 0;
    for (int i = 0; i < 4; ++i) word = word << 8 | MEM_BU(offset + i, base);
    return int32_t(word);
}
inline void store_unaligned(uint8_t* rdram, gpr base, int offset, int32_t value) {
    for (int i = 0; i < 4; ++i) MEM_B(offset + i, base) = int8_t(uint32_t(value) >> (24 - 8 * i));
}
// Structure assignment: ascending aligned words.
inline void copy_words(uint8_t* rdram, gpr to, gpr from, int bytes) {
    for (int offset = 0; offset < bytes; offset += 4) MEM_W(offset, to) = MEM_W(offset, from);
}
// The compiler's float-to-unsigned conversion: truncates like the FCR31 mode
// it selects, and yields all ones when the value has no unsigned result.
inline uint32_t to_unsigned(double value) {
    return value > -1.0 && value < 4294967296.0 ? uint32_t(int64_t(value)) : 0xFFFFFFFFu;
}

// The place of an argument on the stack, as long as the function has no Frame.
// Arguments count from 1. The first four are in r4 to r7, and theirs are free.
inline int32_t& argument(uint8_t* rdram, const recomp_context* ctx, int number) {
    return MEM_W((number - 1) * 4, ctx->r29);
}

// Reserves the original frame size so callees run at their original stack
// depth, and restores the caller's sp and ra when the body returns or unwinds.
class Frame {
public:
    Frame(uint8_t* rdram, recomp_context* ctx, int size)
        : rdram_(rdram), ctx_(ctx), sp_(ctx->r29), ra_(ctx->r31) {
        ctx->r29 = ADD32(ctx->r29, -size);
    }
    ~Frame() {
        ctx_->r29 = sp_;
        ctx_->r31 = ra_;
    }
    Frame(const Frame&) = delete;
    Frame& operator=(const Frame&) = delete;

    recomp_context* context() const { return ctx_; }

    // Address of a stack local at its original offset from the lowered sp.
    gpr local(int offset) const { return ADD32(ctx_->r29, offset); }

    // Passes arguments as o32 does, so list them in the callee's order. A float
    // goes in f12 when it is first and in f14 when it follows a first float;
    // each still uses up its integer register, which is left alone. Every other
    // word, later floats' bits included, goes in a0..a3 and then on the stack
    // from sp+0x10. Returns v0.
    template <typename... Args>
    gpr call(recomp_func_t* function, Args... args) const {
        uint8_t* rdram = rdram_;
        const gpr words[sizeof...(Args) + 1] = {word(args)..., 0};
        constexpr bool floats[sizeof...(Args) + 2] = {std::same_as<Args, float>...};
        fpr* const float_registers[] = {&ctx_->f12, &ctx_->f14};
        gpr* const registers[] = {&ctx_->r4, &ctx_->r5, &ctx_->r6, &ctx_->r7};
        for (std::size_t i = 0; i < sizeof...(Args); ++i) {
            if (i < 2 && floats[0] && floats[i]) float_registers[i]->fl = std::bit_cast<float>(uint32_t(words[i]));
            else if (i < 4) *registers[i] = words[i];
            else MEM_W(int(i) * 4, ctx_->r29) = int32_t(words[i]);
        }
#ifdef WDC_ORACLE
        wdc_oracle_call(function, rdram, ctx_, sizeof...(Args), floats[0] ? floats[1] ? 2 : 1 : 0);
#else
        function(rdram, ctx_);
#endif
        return ctx_->r2;
    }
    template <typename... Args>
    float call_float(recomp_func_t* function, Args... args) const {
        call(function, args...);
        return ctx_->f0.fl;
    }

private:
    uint8_t* rdram_;
    recomp_context* ctx_;
    gpr sp_, ra_;
};

}
