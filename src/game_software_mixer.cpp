#include "guest_call.h"
#include "guest_memory.h"

extern "C" void osWritebackDCache_recomp(uint8_t*, recomp_context*); // address, bytes

// What is left of a mixer that ran on the CPU. Nothing calls it: BOSS mixes on
// the RSP, from src/game_audio_build.cpp. It read decoded 16-bit samples through
// the TLB: an 8 KiB ring for each voice, voice n's at virtual address n MiB. No
// code in the ROM maps those, so a call would fault.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;

// A voice, 0x68 bytes. The position counts bytes, with 32 fraction bits; the
// step for one output frame has 16.
constexpr int position = 0x0, step = 0x8, left_volume = 0x14, right_volume = 0x16, voice_bytes = 0x68;
constexpr int window_shift = 20;

// An output sample of both sides, s16 each.
constexpr int left_side = 0x0, right_side = 0x2, stereo_bytes = 4;
constexpr int next_sample = 2; // of one side

// The copy uses two more rings, for its output and its input.
constexpr gpr stereo_ring = 0, mono_ring = 1 << window_shift;
constexpr int32_t ring_mask = 0x1FFF;
constexpr int read_offset = 0x8; // of the reader: only the bits within the ring count

class Voice {
public:
    Voice(uint8_t* memory, gpr voice, int32_t window) : rdram(memory), at(voice), rate(MEM_W(step, voice)),
        volumes(int64_t(MEM_HU(left_volume, voice)) << 32 | MEM_HU(right_volume, voice)),
        cursor((uint64_t(int64_t(window)) << (window_shift + 16)) + ((LD(position, voice) >> 16) & 0x1FFFFFFF)) {}

    // The next sample times both volumes: left in the high word, right in the low.
    int64_t next(bool interpolate) {
        cursor += rate;
        const gpr from = address(uint32_t(cursor >> 16) & ~1u);
        int32_t sample = AT_H(from);
        // 14 bits of the way to the next sample.
        if (interpolate) sample += ((MEM_H(next_sample, from) - sample) * int32_t(cursor >> 3 & 0x3FFF)) >> 14;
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
            left += MEM_H(left_side, out);
            right += MEM_H(right_side, out);
        }
        MEM_H(left_side, out) = mode.clamp ? clamped(left) : left;
        MEM_H(right_side, out) = mode.clamp ? clamped(right) : right;
        out = ADD32(out, stereo_bytes);
        remaining -= 2;
    } while (remaining != 0);
    first.advance(uint32_t(count) >> 1);
    second.advance(uint32_t(count) >> 1);
}
}

// software_mix_copy_mono_to_stereo(reader, count, output offset): copies samples from the mono
// ring to both sides of the stereo ring, until `count` rounded up to even. Then
// writes back the cache of count * 2 bytes, half of what it wrote. Uncalled.
extern "C" void software_mix_copy_mono_to_stereo(uint8_t* rdram, recomp_context* ctx) {
    const gpr reader = ctx->r4;
    const int32_t count = ctx->r5;
    const gpr output = stereo_ring + (ctx->r6 & ring_mask);
    const Frame frame(rdram, ctx, 0x30);
    gpr from = mono_ring + (MEM_W(read_offset, reader) & ring_mask), to = output;
    for (int32_t done = 0; done < count; done += 2, from += next_sample, to += stereo_bytes) {
        MEM_H(left_side, to) = AT_HU(from);
        MEM_H(right_side, to) = AT_HU(from);
    }
    frame.call(osWritebackDCache_recomp, output, count * 2);
}

// software_mix_two_voices(voices, window, output, count): mixes two voices, with
// interpolation and saturation, over what the output holds. Uncalled.
extern "C" void software_mix_two_voices(uint8_t* rdram, recomp_context* ctx) {
    mix_pair(rdram, ctx, {.interpolate = true, .add = false, .clamp = true});
}

// software_mix_two_voices_into_output(voices, window, output, count): the same, added to the
// output. Uncalled.
extern "C" void software_mix_two_voices_into_output(uint8_t* rdram, recomp_context* ctx) {
    mix_pair(rdram, ctx, {.interpolate = true, .add = true, .clamp = true});
}

// software_mix_two_voices_cheaply(voices, window, output, count): the cheap form, added to the
// output with neither interpolation nor saturation. Uncalled.
extern "C" void software_mix_two_voices_cheaply(uint8_t* rdram, recomp_context* ctx) {
    mix_pair(rdram, ctx, {.interpolate = false, .add = true, .clamp = false});
}
