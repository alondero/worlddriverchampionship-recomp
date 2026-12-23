#pragma once
#include "recomp.h"

// Recovered guest functions the generator leaves out of RecompiledFuncs:
// original USA entry address, then symbol. Keep it equal to decompilation.toml
// (tests/test_native_functions.py). The camera projection and the depth sort
// declare their own entries. Translated callers reach these by symbol and
// function pointers by address (src/register_overlays.cpp).
#define WDC_NATIVE_FUNCTIONS(X) \
    X(0x800013DC, func_800013DC) \
    X(0x80001D88, func_80001D88) \
    X(0x80002F58, func_80002F58) \
    X(0x80008ED8, func_80008ED8) \
    X(0x8000C0D0, func_8000C0D0) \
    X(0x8000C560, func_8000C560) \
    X(0x8000E1F4, func_8000E1F4) \
    X(0x8000FC18, func_8000FC18) \
    X(0x800108B4, func_800108B4) \
    X(0x80012354, func_80012354) \
    X(0x80016DF8, func_80016DF8) \
    X(0x80017164, func_80017164) \
    X(0x8001F7F8, func_8001F7F8) \
    X(0x8001F9CC, func_8001F9CC) \
    X(0x8001FC64, func_8001FC64) \
    X(0x800214C8, func_800214C8) \
    X(0x800218F0, func_800218F0) \
    X(0x800224F0, func_800224F0) \
    X(0x800230D4, func_800230D4) \
    X(0x8002343C, func_8002343C) \
    X(0x80024944, func_80024944) \
    X(0x80024FCC, func_80024FCC) \
    X(0x80025378, func_80025378) \
    X(0x8002CB0C, func_8002CB0C) \
    X(0x8002D99C, func_8002D99C) \
    X(0x8002E13C, func_8002E13C) \
    X(0x80031674, func_80031674) \
    X(0x800364A0, func_800364A0) \
    X(0x800369E0, func_800369E0) \
    X(0x8003BC50, func_8003BC50) \
    X(0x80042FA8, func_80042FA8) \
    X(0x80043274, func_80043274) \
    X(0x80043A30, func_80043A30) \
    X(0x8004580C, func_8004580C) \
    X(0x8004654C, func_8004654C) \
    X(0x80046D40, func_80046D40) \
    X(0x8004D450, func_8004D450) \
    X(0x8004E950, func_8004E950) \
    X(0x8004F840, func_8004F840) \
    X(0x800500E0, func_800500E0) \
    X(0x8005063C, func_8005063C) \
    X(0x80051028, func_80051028) \
    X(0x800565E0, func_800565E0) \
    X(0x800565EC, func_800565EC) \
    X(0x80056974, func_80056974) \
    X(0x80056B90, func_80056B90) \
    X(0x80057000, func_80057000) \
    X(0x80057420, func_80057420) \
    X(0x80057FD4, func_80057FD4) \
    X(0x8005821C, func_8005821C) \
    X(0x8005906C, func_8005906C) \
    X(0x800598F4, func_800598F4) \
    X(0x8005A9E8, func_8005A9E8) \
    X(0x8005AE44, func_8005AE44) \
    X(0x8005B218, func_8005B218) \
    X(0x8005C198, func_8005C198) \
    X(0x8005E708, func_8005E708) \
    X(0x8005EF20, func_8005EF20) \
    X(0x8005F11C, func_8005F11C) \
    X(0x800664F4, func_800664F4) \
    X(0x80066558, func_80066558) \
    X(0x8006663C, func_8006663C) \
    X(0x80066648, func_80066648) \
    X(0x80067F94, func_80067F94) \
    X(0x80068AA8, func_80068AA8) \
    X(0x8006969C, func_8006969C) \
    X(0x800696A8, func_800696A8) \
    X(0x8006B998, func_8006B998)

#ifdef __cplusplus
extern "C" {
#endif
#define WDC_DECLARE_NATIVE(vram, name) void name(uint8_t* rdram, recomp_context* ctx);
WDC_NATIVE_FUNCTIONS(WDC_DECLARE_NATIVE)
#undef WDC_DECLARE_NATIVE
#ifdef __cplusplus
}
#endif
