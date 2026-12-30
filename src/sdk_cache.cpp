#include "recomp.h"

// Cache maintenance: two calls of the library and one of the game's own. They
// hold nothing but cache instructions, and guest memory in the port has no cache,
// so nothing is left to do.

// USA wdc_invalidate_cache(address, bytes): drops a range from the data cache. It
// jumps into an unrolled loop, one cache instruction for each 16-byte line.
extern "C" void wdc_invalidate_cache(uint8_t* rdram, recomp_context* ctx) {
}

// sdk_osWritebackDCacheAll(): writes back the whole data cache. osWritebackDCacheAll.
extern "C" void sdk_osWritebackDCacheAll(uint8_t* rdram, recomp_context* ctx) {
}

// sdk_osInvalICache(address, bytes): drops a range from the instruction cache.
// osInvalICache.
extern "C" void sdk_osInvalICache(uint8_t* rdram, recomp_context* ctx) {
}
