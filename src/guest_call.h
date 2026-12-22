#pragma once
#include "recomp.h"
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>

// o32 call plumbing for recovered source that still calls translated guest
// functions. A recovered body keeps its values in C++ locals, so it owns only
// what the ABI makes it responsible for: the stack frame it lends its callees
// and the caller's sp/ra. Guest thread only; nothing outlives the call.
namespace wdc::guest {

// Guest addresses are sign-extended in 64-bit GPRs, as the hardware holds them.
constexpr gpr address(uint32_t value) { return int32_t(value); }
constexpr uint32_t bits(gpr value) { return uint32_t(value); }

inline gpr word(float value) { return std::bit_cast<int32_t>(value); }
template <std::integral T> constexpr gpr word(T value) { return int32_t(value); }

inline float load_float(const uint8_t* rdram, gpr base, int offset = 0) {
    return std::bit_cast<float>(uint32_t(MEM_W(offset, base)));
}
inline void store_float(uint8_t* rdram, gpr base, int offset, float value) {
    MEM_W(offset, base) = std::bit_cast<int32_t>(value);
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

    // Passes integer words, pointers and float bit patterns in a0..a3, then on
    // the stack from sp+0x10. Returns v0.
    template <typename... Args>
    gpr call(recomp_func_t* function, Args... args) const {
        uint8_t* rdram = rdram_;
        const gpr words[sizeof...(Args) + 1] = {word(args)..., 0};
        gpr* const registers[] = {&ctx_->r4, &ctx_->r5, &ctx_->r6, &ctx_->r7};
        for (std::size_t i = 0; i < sizeof...(Args); ++i) {
            if (i < 4) *registers[i] = words[i];
            else MEM_W(int(i) * 4, ctx_->r29) = int32_t(words[i]);
        }
        function(rdram, ctx_);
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
