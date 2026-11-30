#include "recomp.h"

// USA func_80043A30 before 80043B5C, game thread. The ROM stops exhausted
// one-shot voices, then merges pending pitch updates. At one synthesis block
// per rendered frame (common at 60 fps), that merge resurrects the voice on
// every frame, reading beyond the sample end. Multiple blocks at 30 fps often
// hide the problem because the second block stops it without another update.
//
// s1 identifies a ROM-owned live voice; t8 is the pending u32 16.16 pitch.
// High SFX slots (channels 6..9, 0x60-byte live/pending pairs) are always
// accepted. Low slots (channels 0..3) are accepted only while the positional
// pool owns them: game byte 8007E850 (u8 slot count, game thread) is 4 when
// music owns the low channels and 8 when music is muted and the pool expands.
// Read +08 source position, +28 source length (u32 sample frames), and +2C
// loop flags (u32, bit 0), N64 big-endian through word-swapped MEM_W/MEM_BU.
// All addresses are fixed within 8 MiB RDRAM. No pointer survives the call;
// null memory or an unexpected slot leaves the register unchanged. The ROM
// retains all writes and volume updates. Its full-state/new-sound branch
// bypasses this instruction, so reusing a finished slot still works.
// Replace this bridge when the voice update exposes named stop/merge logic.
extern "C" void wdc_audio_oneshot_pitch(uint8_t* rdram, recomp_context* ctx) {
    constexpr uint32_t base = 0x800D47B0;
    const uint32_t address = uint32_t(ctx->r17);
    if (!rdram || address < base || address > base + 9 * 0x60 || (address - base) % 0x60) return;
    const uint32_t channel = (address - base) / 0x60;
    if (channel < 4) {
        if (4 + channel >= uint32_t(MEM_BU(0, int32_t(0x8007E850)))) return;
    } else if (channel < 6) {
        return;
    }
    const int32_t voice = int32_t(address);
    if (!(uint32_t(MEM_W(0x2C, voice)) & 1) &&
        uint32_t(MEM_W(0x08, voice)) >= uint32_t(MEM_W(0x28, voice)))
        ctx->r24 = 0;
}
