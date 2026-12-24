#include "recomp.h"

// The library's calls that work on the whole data cache or on the instruction
// cache. They hold nothing but cache instructions, and guest memory in the port
// has no cache, so nothing is left to do. src/host.cpp has the one for a range.

// USA func_8006F1E0(): writes back the whole data cache. osWritebackDCacheAll.
extern "C" void func_8006F1E0(uint8_t* rdram, recomp_context* ctx) {
}

// USA func_800741D0(address, bytes): drops a range from the instruction cache.
// osInvalICache.
extern "C" void func_800741D0(uint8_t* rdram, recomp_context* ctx) {
}
