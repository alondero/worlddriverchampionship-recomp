// Registration fixtures link every native entry but run only their own. A stub
// is weak, so it gives way to the source or the ROM body a fixture links.
#include "native_functions.h"
#include <cstdio>
#include <cstdlib>

#define WDC_STUB_NATIVE(vram, name) \
    extern "C" __attribute__((weak)) void name(uint8_t*, recomp_context*) { \
        std::fprintf(stderr, "unexpected call to " #name "\n"); \
        std::abort(); \
    }
WDC_NATIVE_FUNCTIONS(WDC_STUB_NATIVE)
