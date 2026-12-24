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

inline gpr word(float value) { return std::bit_cast<int32_t>(value); }
// An enum would convert to the float overload. Pass its integer.
template <typename T> requires std::is_enum_v<T> gpr word(T) = delete;
template <std::integral T> constexpr gpr word(T value) { return int32_t(value); }

inline float load_float(const uint8_t* rdram, gpr base, int offset = 0) {
    return std::bit_cast<float>(uint32_t(MEM_W(offset, base)));
}
inline void store_float(uint8_t* rdram, gpr base, int offset, float value) {
    MEM_W(offset, base) = std::bit_cast<int32_t>(value);
}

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
