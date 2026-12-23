#include "drafts.h"

extern "C" void func_8001E6D0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0, D_800927A0) == 0 || MEM_BU(1, arg0) >= 6) {
        frame.call(func_80042A44, MEM_BU(1, arg0), 0);
        frame.call(func_80042A8C, MEM_BU(1, arg0), 0, 0);
    }
    MEM_B(0, arg0) = 6;
    MEM_B(1, arg0) = uint8_t(int16_t(arg1));
}

extern "C" void func_8001E744(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80019F60, arg0 + 0x18, arg1);
}

extern "C" void func_8001E768(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80019F60, arg0 + 0x18, arg1);
    frame.call(func_80019F60, arg0 + 0x24, arg1);
}

extern "C" void func_8001E7A8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80019F60, arg0 + 0x24, arg1);
}

extern "C" void func_8001E7CC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const Frame frame(rdram, ctx, 0x18);
    int32_t temp_v1 = 0;
    const int32_t temp_v0 = MEM_HU(2, arg0);
    if (!(temp_v0 & 2) && ((temp_v1 = MEM_BU(0, arg0), int16_t(arg5) < temp_v1 != 0) || int16_t(arg5) == temp_v1 && temp_v0 & 1)) {
        MEM_B(0, arg0) = uint8_t(int16_t(arg5));
        MEM_H(2, arg0) = uint16_t(int16_t(arg4) | 0x8000);
        MEM_H(0xa, arg0) = uint16_t(arg2);
        MEM_H(4, arg0) = int16_t(arg1);
        frame.call(func_8001E768, arg0, arg3);
        MEM_W(0xc, arg0) = 0x20000;
        MEM_W(0x10, arg0) = 0x20000;
    }
}

extern "C" void func_8001E85C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    MEM_B(0, arg0) = 4;
    MEM_H(0xa, arg0) = MEM_HU(2, MEM_W(0, arg1));
    MEM_H(4, arg0) = int16_t(MEM_BU(0, MEM_W(0, arg1)));
    frame.call(func_8001E768, arg0, MEM_W(0, arg1) + 8);
    MEM_W(0xc, arg0) = 0x10000;
    MEM_W(0x10, arg0) = 0x10000;
    MEM_H(2, arg0) = 0x8000U;
    int32_t var_v0 = MEM_W(0, arg1);
    if (MEM_BU(1, var_v0) & 0x10) {
        MEM_H(2, arg0) = uint16_t(0x8000 | 0x1000);
        var_v0 = MEM_W(0, arg1);
    }
    if (MEM_HU(6, var_v0) != 0) {
        MEM_H(2, arg0) |= 2;
        return;
    }
    MEM_H(2, arg0) |= 1;
}

extern "C" void func_8001E910(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_a0 = 0;
    MEM_B(0, arg0) = 2;
    const int32_t temp_v0 = MEM_W(0x30, arg0);
    const int32_t temp_v1 = MEM_W(0, MEM_W(0, arg1));
    if (temp_v1 == MEM_W(0x2e0, temp_v0) && ((temp_a0 = MEM_W(0x74, temp_v0), temp_a0 == 0) || temp_a0 == 1)) {
        frame.call(func_80019F60, arg0 + 0x18, MEM_W(0x2dc, temp_v0) + 0x30);
        frame.call(func_80019F60, arg0 + 0x24, MEM_W(0x2dc, MEM_W(0x30, arg0)) + 0x30);
    } else {
        frame.call(func_80019F60, arg0 + 0x18, temp_v1 + 0x44);
        frame.call(func_80019F60, arg0 + 0x24, MEM_W(0, MEM_W(0, arg1)) + 0x84);
    }
    MEM_H(0xa, arg0) = MEM_HU(6, MEM_W(0, arg1));
    MEM_H(4, arg0) = MEM_H(4, MEM_W(0, arg1));
    const int32_t temp_v0_2 = MEM_W(8, MEM_W(0, arg1));
    MEM_W(0xc, arg0) = temp_v0_2;
    MEM_W(0x10, arg0) = temp_v0_2;
}

extern "C" void func_8001E9E8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    MEM_B(0, arg0) = 5;
    frame.call(func_80019F60, arg0 + 0x18, MEM_W(0x2dc, MEM_W(0x30, arg0)) + 0x30);
    frame.call(func_80019F60, arg0 + 0x24, MEM_W(0x2dc, MEM_W(0x30, arg0)) + 0x30);
    MEM_H(0xa, arg0) = MEM_HU(6, MEM_W(0, arg1));
    MEM_H(4, arg0) = MEM_H(4, MEM_W(0, arg1));
    const int32_t temp_v0 = MEM_W(8, MEM_W(0, arg1));
    MEM_H(2, arg0) = 0x8001;
    MEM_W(0xc, arg0) = temp_v0;
    MEM_W(0x10, arg0) = temp_v0;
}

extern "C" void func_8001EA74(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    MEM_B(0, arg0) = 3;
    frame.call(func_80019F60, arg0 + 0x18, MEM_W(0, MEM_W(0, arg1)) + 0x44);
    frame.call(func_80019F60, arg0 + 0x24, MEM_W(0, MEM_W(0, arg1)) + 0x84);
    MEM_H(0xa, arg0) = MEM_HU(6, MEM_W(0, arg1));
    MEM_H(4, arg0) = MEM_H(4, MEM_W(0, arg1));
    const int32_t temp_v0 = MEM_W(8, MEM_W(0, arg1));
    MEM_W(0xc, arg0) = temp_v0;
    MEM_W(0x10, arg0) = temp_v0;
}

extern "C" void func_8001EB00(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_B(0, arg0) = 1;
    MEM_H(0xa, arg0) = MEM_HU(6, MEM_W(0, arg1));
    MEM_H(4, arg0) = MEM_H(4, MEM_W(0, arg1));
    const int32_t temp_v0 = MEM_W(8, MEM_W(0, arg1));
    MEM_H(2, arg0) = 0x8006;
    store_float(rdram, arg0, 0x14, 0.0f);
    MEM_W(0xc, arg0) = temp_v0;
    MEM_W(0x10, arg0) = temp_v0;
}

extern "C" void func_8001EB48(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    int32_t temp_t8 = 0;
    MEM_W(0x30, arg0) = MEM_W(4, arg1);
    MEM_W(0x34, arg0) = MEM_W(0, arg1);
    temp_t8 = MEM_HU(8, arg1);
    switch (temp_t8) {
    case 0:
        frame.call(func_8001E85C, arg0, arg1);
        return;
    case 4:
        MEM_H(2, arg0) = 0x8002;
        frame.call(func_8001E910, arg0, arg1);
        return;
    case 2:
        MEM_H(2, arg0) = 0x8001;
        frame.call(func_8001E910, arg0, arg1);
        return;
    case 3:
        MEM_H(2, arg0) = 0x8002;
        frame.call(func_8001EA74, arg0, arg1);
        return;
    case 1:
        MEM_H(2, arg0) = 0x8001;
        frame.call(func_8001EA74, arg0, arg1);
        return;
    case 5:
        frame.call(func_8001EB00, arg0, arg1);
        return;
    case 6:
        frame.call(func_8001E9E8, arg0, arg1);
    default:
        return;
    }
}

extern "C" void func_8001EC88(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const Frame frame(rdram, ctx, 0x18);
    int32_t temp_v1 = 0;
    const int32_t temp_v0 = MEM_HU(2, arg0);
    if (!(temp_v0 & 2) && ((temp_v1 = MEM_BU(0, arg0), int16_t(arg5) < temp_v1 != 0) || int16_t(arg5) == temp_v1 && temp_v0 & 1)) {
        MEM_B(0, arg0) = uint8_t(int16_t(arg5));
        MEM_H(2, arg0) = uint16_t(int16_t(arg4) | 0x8001);
        MEM_H(0xa, arg0) = uint16_t(arg2);
        MEM_H(4, arg0) = int16_t(arg1);
        frame.call(func_8001E768, arg0, arg3);
        MEM_W(0xc, arg0) = 0x20000;
        MEM_W(0x10, arg0) = 0x20000;
    }
}

extern "C" void func_8001ED94(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80042A8C, MEM_BU(1, arg0), 0, 0);
    frame.call(func_80042A44, MEM_BU(1, arg0), 0);
    frame.call(func_8001EDDC, arg0);
}

extern "C" void func_8001EDDC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0xc, arg0) = 0;
    MEM_H(0xa, arg0) = 0;
    MEM_H(6, arg0) = 0;
    MEM_H(8, arg0) = 0;
    MEM_B(0, arg0) = 6;
    MEM_H(2, arg0) = 0;
}

extern "C" void func_8001EE00(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80042A44, MEM_BU(1, arg0), S32(U32(arg1) >> 1));
    MEM_W(0xc, arg0) = arg1;
}

extern "C" void func_8001EE64(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_v0 = 0;
    if (MEM_W(0, D_8007DFA0) != 0 || MEM_W(0, D_8007D794) != 0) {
        if (MEM_BU(0, D_8007E840) != 0) {
            frame.call(func_8001ED94, arg0);
        }
    } else if (MEM_BU(0, arg0) != 6) {
        temp_v0 = MEM_HU(2, arg0);
        if (temp_v0 & 0x8000) {
            frame.call(func_80042880, MEM_BU(1, arg0), MEM_HU(4, arg0), temp_v0 & 1);
            MEM_H(2, arg0) &= 0x7FFF;
            goto block_12;
        }
        if (!(temp_v0 & 1) && S32(frame.call(func_80042A00, MEM_BU(1, arg0))) != 0) {
            frame.call(func_8001ED94, arg0);
            return;
        }
        if (MEM_W(0xc, arg0) == 0) {
            frame.call(func_8001ED94, arg0);
            return;
        }
block_12:;
        frame.call(func_8001EF80, arg0);
        frame.call(func_8001F2C0, arg0);
        frame.call(func_80042A44, MEM_BU(1, arg0), S32(U32(MEM_W(0x10, arg0)) >> 1));
        frame.call(func_80042A8C, MEM_BU(1, arg0), MEM_HU(6, arg0), MEM_HU(8, arg0));
    }
}

extern "C" void func_8001EF80(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x48);
    float temp_f0 = 0, temp_f0_2 = 0, temp_f12 = 0, temp_f16 = 0, temp_f18 = 0, temp_f2 = 0, temp_f2_2 = 0, var_f0 = 0, var_f16 = 0, var_f18 = 0;
    int32_t temp_a2 = 0, temp_cond = 0, temp_v0_2 = 0, temp_t8 = 0, var_v0 = 0, temp_v0 = 0;
    if (MEM_HU(2, arg0) & 4) {
        var_v0 = MEM_HU(0xa, arg0);
        MEM_H(8, arg0) = var_v0;
        goto block_19;
    }
    temp_t8 = MEM_HU(0xa, arg0);
    var_f0 = float(temp_t8);
    if (temp_t8 < 0) {
        var_f0 += 4294967296.0f;
    }
    temp_v0 = MEM_BU(0, arg0);
    var_f18 = var_f0;
    if (temp_v0 == 4) {
        var_f16 = load_float(rdram, D_8009A9CC);
    } else {
        var_f16 = load_float(rdram, D_8009A9D0);
    }
    if (temp_v0 != 2 && ((temp_v0_2 = MEM_W(0x74, MEM_W(0x30, arg0)), temp_v0_2 == 0) || temp_v0_2 == 1)) {
        var_f18 = var_f0 * 0.75f;
    }
    temp_a2 = MEM_W(0x2dc, MEM_W(0x30, arg0));
    store_float(rdram, frame.local(0x2C), 0, var_f18);
    store_float(rdram, frame.local(0x28), 0, var_f16);
    frame.call(func_8001A0C8, S32(frame.local(0x3C)), arg0 + 0x18, temp_a2 + 0x30);
    temp_f0 = frame.call_float(func_80019FCC, S32(frame.local(0x3C)));
    temp_f16 = load_float(rdram, frame.local(0x28));
    temp_f18 = load_float(rdram, frame.local(0x2C));
    temp_cond = temp_f16 < temp_f0;
    store_float(rdram, arg0, 0x14, temp_f0);
    if (temp_cond) {
        MEM_H(8, arg0) = 0U;
        MEM_H(6, arg0) = 0U;
        frame.call(func_8001ED94, arg0);
        return;
    }
    temp_f2 = temp_f18 * ((temp_f16 - load_float(rdram, arg0, 0x14)) / temp_f16);
    store_float(rdram, frame.local(0x34), 0, temp_f2);
    store_float(rdram, frame.local(0x20), 0, temp_f2);
    frame.call(func_8001A2AC, S32(frame.local(0x3C)));
    temp_f0_2 = frame.call_float(func_8001A090, MEM_W(0x2dc, MEM_W(0x30, arg0)) + 0x10, S32(frame.local(0x3C)));
    if (MEM_BU(0, D_8007E830) != 0) {
        temp_f12 = load_float(rdram, frame.local(0x34)) * temp_f0_2;
        temp_f2_2 = load_float(rdram, frame.local(0x34)) + temp_f12;
        MEM_H(8, arg0) = uint16_t(wdc::guest::to_unsigned(load_float(rdram, frame.local(0x34)) - temp_f12));
        MEM_H(6, arg0) = uint16_t(wdc::guest::to_unsigned(temp_f2_2));
        if (MEM_HU(6, arg0) >= 0x4001) {
            MEM_H(6, arg0) = 0x4000U;
        }
        if (MEM_HU(8, arg0) >= 0x4001) {
            MEM_H(8, arg0) = 0x4000U;
        }
    } else {
        var_v0 = uint16_t(wdc::guest::to_unsigned(load_float(rdram, frame.local(0x20))));
        MEM_H(8, arg0) = var_v0;
block_19:;
        MEM_H(6, arg0) = var_v0;
    }
}

extern "C" void func_8001F2C0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x60);
    float result1 = 0, result2 = 0, temp_f0 = 0, temp_f12 = 0, var_f2 = 0, var_f6 = 0;
    int32_t temp_a1 = 0, temp_a0 = 0, temp_v0 = 0, temp_v0_3 = 0;
    uint32_t temp_t3 = 0, temp_v0_2 = 0, temp_v0_4 = 0, temp_v1 = 0, var_t8 = 0;
    temp_v0 = MEM_W(0x2dc, MEM_W(0x30, arg0));
    if (MEM_W(0x4c, temp_v0) != 0) {
        temp_v0_2 = U32(MEM_W(0x10, arg0));
        var_t8 = 0x6000;
        if (temp_v0_2 < 0x6000U) {
            goto block_24;
        }
        if (temp_v0_2 >= 0x60001U) {
            MEM_W(0x10, arg0) = 0x60000U;
        }
    } else {
        temp_v1 = U32(MEM_W(0xc, arg0));
        if (temp_v1 == 0 || (temp_a0 = MEM_HU(2, arg0), (temp_a0 & 4) != 0) || temp_a0 & 0x1000) {
            MEM_W(0x10, arg0) = temp_v1;
            return;
        }
        temp_a1 = arg0 + 0x18;
        MEM_W(0, frame.local(0x24)) = temp_a1;
        frame.call(func_8001A0C8, S32(frame.local(0x54)), temp_a1, temp_v0 + 0x30);
        temp_v0_3 = MEM_W(0x2dc, MEM_W(0x30, arg0));
        frame.call(func_8001A0C8, S32(frame.local(0x38)), temp_v0_3 + 0x30, temp_v0_3 + 0x40);
        frame.call(func_8001A0C8, S32(frame.local(0x44)), MEM_W(0, frame.local(0x24)), arg0 + 0x24);
        temp_f0 = frame.call_float(wdc_length3, S32(frame.local(0x54)));
        if (temp_f0 != 0.0f) {
            frame.call(func_8001A100, S32(frame.local(0x54)), std::bit_cast<int32_t>(temp_f0));
        }
        result1 = frame.call_float(func_8001A090, S32(frame.local(0x44)), S32(frame.local(0x54)));
        store_float(rdram, frame.local(0x34), 0, -result1 / load_float(rdram, D_800B75F0));
        result2 = frame.call_float(func_8001A090, S32(frame.local(0x38)), S32(frame.local(0x54)));
        temp_f12 = result2 / load_float(rdram, D_800B75F0);
        if (temp_f12 != 0.0f || load_float(rdram, frame.local(0x34)) != 0.0f) {
            var_f2 = (temp_f12 * load_float(rdram, D_8009A9D4) + 1.0f) / (1.0f - load_float(rdram, frame.local(0x34)) * load_float(rdram, D_8009A9D4));
            if (var_f2 > 3.0f) {
                var_f2 = 3.0f;
            } else if (var_f2 < 0.1875f) {
                var_f2 = 0.1875f;
            }
            temp_t3 = U32(MEM_W(0xc, arg0));
            var_f6 = float(temp_t3);
            if (S32(temp_t3) < 0) {
                var_f6 += 4294967296.0f;
            }
            MEM_W(0x10, arg0) = wdc::guest::to_unsigned(var_f6 * var_f2);
        } else {
            MEM_W(0x10, arg0) = U32(MEM_W(0xc, arg0));
        }
        temp_v0_4 = U32(MEM_W(0x10, arg0));
        if (temp_v0_4 < 0x6000U) {
            MEM_W(0x10, arg0) = 0x6000U;
            return;
        }
        var_t8 = 0x60000;
        if (temp_v0_4 >= 0x60001U) {
block_24:;
            MEM_W(0x10, arg0) = var_t8;
        }
    }
}

extern "C" void func_8001F578(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    int32_t var_v0 = S32(D_800B2200);
    int32_t var_s1 = S32(D_800B2280);
    int32_t var_s0 = 0;
    MEM_W(0, D_800927A4) = MEM_W(0, S32(D_80099970)) * 7;
    MEM_W(0, D_8009297C) = MEM_W(4, S32(D_80099970)) * 7;
    do {
        var_v0 += 8;
        MEM_W(-8, var_v0) = 0;
        MEM_H(-4, var_v0) = 0;
    } while (U32(var_v0) < U32(S32(D_800B2280)));
    do {
        frame.call(func_8001E6D0, var_s1, int16_t(var_s0 + 6));
        ++var_s0;
        var_s1 += 0x38;
    } while (var_s0 < 4);
    int32_t var_s1_2 = S32(D_800B2360);
    int32_t var_s0_2 = 0;
    do {
        frame.call(func_8001E6D0, var_s1_2, int16_t(var_s0_2));
        ++var_s0_2;
        var_s1_2 += 0x38;
    } while (var_s0_2 < 4);
    int32_t var_v0_2 = S32(D_800BA7F0);
    do {
        var_v0_2 += 0x18A0;
        MEM_H(-0xe9c, var_v0_2) = -1;
        MEM_H(-0xe9a, var_v0_2) = -1;
        store_float(rdram, var_v0_2, -0xe98, -1.0f);
        MEM_H(-0xe94, var_v0_2) = 1;
        MEM_H(-0xe92, var_v0_2) = 0;
        MEM_H(-0xe90, var_v0_2) = -1;
        MEM_H(-0xe8e, var_v0_2) = 0;
    } while (U32(var_v0_2) < U32(S32(D_800C6CF0)));
    int32_t var_v0_3 = S32(D_800B20D0);
    do {
        var_v0_3 += 0x30;
        MEM_H(-0x20, var_v0_3) = -1;
        MEM_W(-0x24, var_v0_3) = 0;
        MEM_H(-0x14, var_v0_3) = -1;
        MEM_W(-0x18, var_v0_3) = 0;
        MEM_H(-8, var_v0_3) = -1;
        MEM_W(-0xc, var_v0_3) = 0;
        MEM_H(-0x2c, var_v0_3) = -1;
        MEM_W(-0x30, var_v0_3) = 0;
    } while (var_v0_3 != S32(D_800B2190));
    MEM_B(0, D_8007E83C) = 0;
    MEM_B(0, D_8007E840) = 0;
    MEM_B(0, D_8007E844) = 0;
    MEM_B(0, D_8007E848) = 0;
    MEM_B(0, D_8007E84C) = 0;
    MEM_B(0, D_8007E834) = 0;
    MEM_H(0, D_8007E868) = -1;
    frame.call(func_80021784);
}

extern "C" void func_8001F714(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    if (MEM_H(0, D_8007E858) != 0) {
        if (MEM_W(0, D_8007DFA0) != 0 || MEM_W(0, D_8007D794) != 0) {
            if (MEM_BU(0, D_8007E840) != 0) {
                MEM_B(0, D_8007E840) = 0;
                MEM_B(0, D_8007E83C) = 1;
            } else if (MEM_BU(0, D_8007E83C) == 0) {
                MEM_B(0, D_8007E840) = 1;
            }
        } else {
            MEM_B(0, D_8007E83C) = 0;
            MEM_B(0, D_8007E840) = 0;
        }
        int32_t var_s1 = S32(D_800B2280);
        int32_t var_s0 = 0;
        if (MEM_BU(0, D_8007E850) > 0) {
            do {
                frame.call(func_8001EE64, var_s1);
                ++var_s0;
                var_s1 += 0x38;
            } while (var_s0 < MEM_BU(0, D_8007E850));
        }
    }
}

extern "C" void func_8001F878(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const int32_t temp_v0 = S32(D_800B20D0) + int16_t(arg0) * 0xC;
    MEM_H(4, temp_v0) = int16_t(arg1);
    MEM_H(6, temp_v0) = int16_t(arg2 & 0xFFFF);
    MEM_W(8, temp_v0) = arg3;
    MEM_W(0, temp_v0) = arg4;
    if (arg4 == MEM_W(0x2e0, MEM_W(0, D_8007E570))) {
        MEM_H(8, MEM_W(0, D_8007E85C) + MEM_BU(0, D_8007E834) * 0x14) = 2;
    } else {
        MEM_H(8, MEM_W(0, D_8007E85C) + MEM_BU(0, D_8007E834) * 0x14) = 1;
    }
    if (int16_t(arg5) != 0) {
        const int32_t temp_v0_2 = MEM_W(0, D_8007E85C) + MEM_BU(0, D_8007E834) * 0x14;
        MEM_H(8, temp_v0_2) += 2;
    }
    MEM_W(0, MEM_W(0, D_8007E85C) + MEM_BU(0, D_8007E834) * 0x14) = S32(D_800B20D0) + int16_t(arg0) * 0xC;
    MEM_W(4, MEM_W(0, D_8007E85C) + MEM_BU(0, D_8007E834) * 0x14) = MEM_W(0, D_8007E570);
    ++MEM_B(0, D_8007E834);
}

extern "C" void func_8001FB24(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t var_v1 = 0, temp_v0 = 0, temp_t8 = 0;
    var_v1 = S32(D_800B2200);
    if (MEM_HU(6, arg0) == 0) {
        ctx->r2 = 1;
        return;
    }
loop_3:;
    temp_v0 = MEM_W(0, var_v1);
    if (arg0 == temp_v0) {
        temp_t8 = MEM_HU(4, var_v1) + 1;
        MEM_H(4, var_v1) = temp_t8;
        if ((temp_t8 & 0xFFFF) >= MEM_HU(6, arg0)) {
            MEM_H(4, var_v1) = 0U;
            ctx->r2 = 1;
            return;
        }
        ctx->r2 = 0;
        return;
    }
    if (temp_v0 == 0) {
        MEM_W(0, var_v1) = arg0;
        ctx->r2 = 0;
        return;
    }
    var_v1 += 8;
    if (var_v1 == S32(D_800B2280)) {
        ctx->r2 = 0;
        return;
    }
    goto loop_3;
}

extern "C" void func_8001FBB0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_BU(0, D_8007E834) < 0x20 && S32(frame.call(func_8001FB24, arg0)) != 0) {
        MEM_H(8, MEM_W(0, D_8007E85C) + MEM_BU(0, D_8007E834) * 0x14) = 0;
        MEM_W(0, MEM_W(0, D_8007E85C) + MEM_BU(0, D_8007E834) * 0x14) = arg0;
        MEM_W(4, MEM_W(0, D_8007E85C) + MEM_BU(0, D_8007E834) * 0x14) = MEM_W(0, D_8007E570);
        ++MEM_B(0, D_8007E834);
    }
}
