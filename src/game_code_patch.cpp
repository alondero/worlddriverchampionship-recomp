#include "guest_call.h"
#include "guest_memory.h"

// The game finishes three of its own functions at boot, before it runs them:
// the compiler could not emit the `cache` instruction, so the source marks the
// places. The recompiled game contains the finished functions, because
// scripts/rom_transforms.py does the same before the translation. This still
// runs, on the copy of the code in guest memory, which nothing executes.
namespace {
constexpr uint32_t jump_to_return_address = 0x03E00008;
constexpr uint32_t opcode_mask = 0xFC000000, xori = 0x38000000;
constexpr uint32_t base_mask = 0x03E00000;            // the register an instruction addresses memory with
constexpr uint32_t marker_mask = 0xFFF, marker = 0xBFD; // of an immediate; the first one's top 4 bits count them
constexpr uint32_t create_dirty_line = 0xBC0D0000;    // cache 0xD, offset(base): a data line that is not read first
constexpr int line_bytes = 16;

// `or base, any register, zero`, with some bits not looked at.
constexpr uint32_t move_mask = 0xFC1FF8FF, move = 0x00000025;
constexpr int moves_searched = 6, stores_searched = 12;
constexpr uint32_t store_bits = 0xA0000000;           // set in the opcode of every store
}

// cache_patch_function(function): finishes one function, up to its first return.
// Each group of markers `xori rt, base, N << 12 | 0xBFD` becomes N `cache`
// instructions that claim consecutive 16-byte lines from `base` on without
// reading them from memory. When a move into `base` follows within six
// instructions it is taken out, and the stores among the twelve instructions
// from the end of the markers on use `base` instead of their own register.
// Does not clear the instruction cache.
extern "C" void cache_patch_function(uint8_t* rdram, recomp_context* ctx) {
    gpr at = ctx->r4;
    const auto load = [&] {
        wdc_require_guest_range(at, 4, 4);
        return uint32_t(MEM_W(0, at));
    };
    for (uint32_t code; (code = load()) != jump_to_return_address;) {
        if ((code & opcode_mask) != xori) {
            at = ADD32(at, 4);
            continue;
        }
        const uint32_t base = code & base_mask;
        const uint32_t count = code >> 12 & 0xF;
        for (uint32_t line = 0; line < count; at = ADD32(at, 4))
            if ((load() & marker_mask) == marker) MEM_W(0, at) = create_dirty_line | base | line++ * line_bytes;

        const gpr behind = at;
        const uint32_t move_to_base = move | base >> 10; // the same register as a target
        int searched = 0;
        while (searched < moves_searched && (load() & move_mask) != move_to_base) {
            at = ADD32(at, 4);
            ++searched;
        }
        if (searched == moves_searched) continue;
        MEM_W(0, at) = 0;
        at = behind;
        for (int i = 0; i < stores_searched; ++i, at = ADD32(at, 4))
            if (const uint32_t store = load(); (store & store_bits) == store_bits) MEM_W(0, at) = (store & ~base_mask) | base;
    }
}
