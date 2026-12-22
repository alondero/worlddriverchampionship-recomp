// Registration fixtures link every native entry but run only their own.
#include "native_functions.h"
#include <cstdio>
#include <cstdlib>

#define WDC_STUB_NATIVE(vram, name) \
    extern "C" void name(uint8_t*, recomp_context*) { \
        std::fprintf(stderr, "unexpected call to " #name "\n"); \
        std::abort(); \
    }
WDC_NATIVE_FUNCTIONS(WDC_STUB_NATIVE)
