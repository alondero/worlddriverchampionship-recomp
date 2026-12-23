// Registration fixtures link every native entry but run only their own.
#ifdef WDC_LINKS_SCENE_LAYOUT
#define func_8000FC18 unused_func_8000FC18
#define func_80019EC4 unused_func_80019EC4
#define func_8001A6E4 unused_func_8001A6E4
#define func_8001A79C unused_func_8001A79C
#define func_8001A864 unused_func_8001A864
#endif
#include "native_functions.h"
#include <cstdio>
#include <cstdlib>

#define WDC_STUB_NATIVE(vram, name) \
    extern "C" void name(uint8_t*, recomp_context*) { \
        std::fprintf(stderr, "unexpected call to " #name "\n"); \
        std::abort(); \
    }
WDC_NATIVE_FUNCTIONS(WDC_STUB_NATIVE)
