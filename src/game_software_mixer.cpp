#include "guest_call.h"

// What is left of a mixer that ran on the CPU. Nothing calls it: BOSS mixes on
// the RSP, from src/game_audio_build.cpp. It read decoded 16-bit samples through
// the TLB: an 8 KiB ring for each voice, voice n's at virtual address n MiB. No
// code in the ROM maps those, so a call would fault.
namespace {
using wdc::guest::address;

// A voice, 0x68 bytes. The position counts bytes, with 32 fraction bits; the
// step for one output frame has 16.
constexpr int position = 0x0, step = 0x8, left_volume = 0x14, right_volume = 0x16, voice_bytes = 0x68;
constexpr int window_shift = 20;

class Voice {
public:
    Voice(uint8_t* memory, gpr voice, int32_t window) : rdram(memory), at(voice), rate(MEM_W(step, voice)),
        volumes(int64_t(MEM_HU(left_volume, voice)) << 32 | MEM_HU(right_volume, voice)),
        cursor((uint64_t(int64_t(window)) << (window_shift + 16)) + ((LD(position, voice) >> 16) & 0x1FFFFFFF)) {}

    // The next sample times both volumes: left in the high word, right in the low.
    int64_t next(bool interpolate) {
        cursor += rate;
        const gpr from = address(uint32_t(cursor >> 16) & ~1u);
        int32_t sample = MEM_H(0, from);
        // 14 bits of the way to the next sample, two bytes on.
        if (interpolate) sample += ((MEM_H(2, from) - sample) * int32_t(cursor >> 3 & 0x3FFF)) >> 14;
        return volumes * sample;
    }
    void advance(uint32_t frames) const {
        const uint64_t after = LD(position, at) + (uint64_t(int64_t(int32_t(rate * frames))) << 16);
        SD(after, position, at);
    }

private:
    uint8_t* rdram;
    gpr at;
    uint32_t rate;
    int64_t volumes;
    uint64_t cursor; // 16 fraction bits
};

struct Mode { bool interpolate, add, clamp; };

int32_t clamped(int32_t value) { return value >= 0x7FFF ? 0x7FFF : value < -0x8000 ? -0x8000 : value; }

// The arguments: two voices in a row, the first one's window number, s16 stereo
// output, and how many s16 to write, an even number that is not 0.
void mix_pair(uint8_t* rdram, recomp_context* ctx, Mode mode) {
    const gpr voices = ctx->r4;
    const int32_t window = ctx->r5, count = ctx->r7;
    gpr out = ctx->r6;
    Voice first(rdram, voices, window), second(rdram, ADD32(voices, voice_bytes), window + 1);
    int32_t remaining = count;
    do {
        const int64_t a = first.next(mode.interpolate), b = second.next(mode.interpolate);
        int32_t left = int32_t(a >> 48) + int32_t(b >> 48), right = (int32_t(a) >> 16) + (int32_t(b) >> 16);
        if (mode.add) {
            left += MEM_H(0, out);
            right += MEM_H(2, out);
        }
        MEM_H(0, out) = mode.clamp ? clamped(left) : left;
        MEM_H(2, out) = mode.clamp ? clamped(right) : right;
        out = ADD32(out, 4);
        remaining -= 2;
    } while (remaining != 0);
    first.advance(uint32_t(count) >> 1);
    second.advance(uint32_t(count) >> 1);
}
}

// USA func_80044AE0(voices, window, output, count): mixes two voices, with
// interpolation and saturation, over what the output holds. Uncalled.
extern "C" void func_80044AE0(uint8_t* rdram, recomp_context* ctx) {
    mix_pair(rdram, ctx, {.interpolate = true, .add = false, .clamp = true});
}

// USA func_80044C7C(voices, window, output, count): the same, added to the
// output. Uncalled.
extern "C" void func_80044C7C(uint8_t* rdram, recomp_context* ctx) {
    mix_pair(rdram, ctx, {.interpolate = true, .add = true, .clamp = true});
}
