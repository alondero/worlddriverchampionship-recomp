#include "recomp.h"

// Cache maintenance: two calls of the library and one of the game's own. They
// hold nothing but cache instructions, and guest memory in the port has no cache,
// so nothing is left to do.

// USA wdc_invalidate_cache(address, bytes): drops a range from the data cache. It
// jumps into an unrolled loop, one cache instruction for each 16-byte line.
extern "C" void wdc_invalidate_cache(uint8_t* rdram, recomp_context* ctx) {
}

// USA func_8006F1E0(): writes back the whole data cache. osWritebackDCacheAll.
extern "C" void func_8006F1E0(uint8_t* rdram, recomp_context* ctx) {
}

// USA func_800741D0(address, bytes): drops a range from the instruction cache.
// osInvalICache.
extern "C" void func_800741D0(uint8_t* rdram, recomp_context* ctx) {
}
