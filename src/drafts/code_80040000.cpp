#include "drafts.h"

extern "C" void func_800401B0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x28);
    uint32_t var_a0 = 0;
    const uint32_t temp_s1 = U32(MEM_W(0x2c, arg0));
    uint32_t temp_v0 = U32(MEM_W(0x30, arg0));
    const int32_t temp_s3 = MEM_W(0xc, arg1);
    if (temp_v0 >= temp_s1) {
        var_a0 = temp_v0;
    } else {
        var_a0 = U32(MEM_W(0x28, arg0));
    }
    const uint32_t temp_v1 = U32(MEM_W(0x10, arg1));
    uint32_t var_s0 = var_a0 - temp_s1;
    if (temp_v1 < var_s0) {
        var_s0 = temp_v1;
    }
    if (var_s0 != 0 && arg2 == -5) {
        arg2 = 0;
    }
    MEM_W(0x10, arg1) = temp_v1 - var_s0;
    MEM_W(0x14, arg1) += var_s0;
    const int32_t temp_v0_2 = MEM_W(0x34, arg0);
    if (temp_v0_2 != 0) {
        const int32_t temp_v0_3 = frame.call(LOOKUP_FUNC(temp_v0_2), MEM_W(0x38, arg0), temp_s1, var_s0, arg0);
        MEM_W(0x38, arg0) = temp_v0_3;
        MEM_W(0x30, arg1) = temp_v0_3;
    }
    frame.call(func_80019EC4, temp_s3, S32(temp_s1), S32(var_s0));
    uint32_t var_s1 = temp_s1 + var_s0;
    int32_t var_s3 = temp_s3 + var_s0;
    const uint32_t temp_v1_2 = U32(MEM_W(0x28, arg0));
    if (var_s1 == temp_v1_2) {
        uint32_t var_v0 = U32(MEM_W(0x30, arg0));
        const uint32_t temp_a0 = U32(MEM_W(0x24, arg0));
        if (temp_v1_2 == var_v0) {
            MEM_W(0x30, arg0) = temp_a0;
            var_v0 = temp_a0;
        }
        const uint32_t temp_v1_3 = U32(MEM_W(0x10, arg1));
        uint32_t var_s0_2 = var_v0 - temp_a0;
        if (temp_v1_3 < var_s0_2) {
            var_s0_2 = temp_v1_3;
        }
        if (var_s0_2 != 0 && arg2 == -5) {
            arg2 = 0;
        }
        MEM_W(0x10, arg1) = temp_v1_3 - var_s0_2;
        MEM_W(0x14, arg1) += var_s0_2;
        const int32_t temp_v0_4 = MEM_W(0x34, arg0);
        if (temp_v0_4 != 0) {
            const int32_t temp_v0_5 = frame.call(LOOKUP_FUNC(temp_v0_4), MEM_W(0x38, arg0), temp_a0, var_s0_2, arg0);
            MEM_W(0x38, arg0) = temp_v0_5;
            MEM_W(0x30, arg1) = temp_v0_5;
        }
        frame.call(func_80019EC4, var_s3, S32(temp_a0), S32(var_s0_2));
        var_s3 += var_s0_2;
        var_s1 = temp_a0 + var_s0_2;
    }
    MEM_W(0xc, arg1) = var_s3;
    MEM_W(0x2c, arg0) = var_s1;
    ctx->r2 = arg2;
}

extern "C" void func_80040540(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x20);
    const uint32_t temp_v0 = U32(MEM_W(0, arg0));
    const int32_t temp_v1 = (temp_v0 + 7) & ~7;
    const uint32_t temp_t8 = temp_v0 + ((arg2 * arg1 + 7) & ~7);
    const int32_t temp_at = U32(MEM_W(4, arg0)) < temp_t8;
    MEM_W(0, arg0) = temp_t8;
    if (temp_at != 0) {
        const int32_t sp1C = temp_v1;
        frame.call(func_8003C8A8, D_8009D310);
    }
}

extern "C" void func_800405A4(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    arg0 = 0;
    arg1 = 0;
}

extern "C" void func_800405C0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x58);
    MEM_W(0, frame.local(0x20)) = arg2;
    MEM_W(0, frame.local(0x24)) = arg3;
    MEM_W(0, frame.local(0x2C)) = arg0;
    const int32_t temp_t7 = MEM_W(0, arg1);
    MEM_W(0, frame.local(0x30)) = temp_t7;
    if (temp_t7 != MEM_W(0, arg1)) {
        return;
    }
    MEM_W(0, frame.local(0x40)) = 0;
    MEM_W(0, frame.local(0x44)) = 0;
    if (S32(frame.call(func_8003DF18, S32(frame.local(0x20)), D_8009D340, 0x38)) != 0) {
        return;
    }
    const int32_t temp_v0 = frame.call(func_8003DF44, S32(frame.local(0x20)), 4);
    if (temp_v0 != 1) {
        MEM_W(0, frame.local(0x1C)) = temp_v0;
        frame.call(func_8003DD04, S32(frame.local(0x20)));
        return;
    }
    MEM_W(0, arg1) = MEM_W(0, frame.local(0x34));
    frame.call(func_8003DD04, S32(frame.local(0x20)));
}

extern "C" void func_80040670(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    arg0 = 0;
loop_1:;
    frame.call(osRecvMesg_recomp, D_800CA5A8, S32(frame.local(0x2C)), 1);
    if (MEM_W(0, D_800927A0) != 0) {
        MEM_W(0, D_800927A0) = 0;
    }
    frame.call(func_80040844, MEM_W(0, MEM_W(0, frame.local(0x2C))), MEM_W(4, MEM_W(0, frame.local(0x2C))));
    frame.call(func_80040B04, MEM_W(8, MEM_W(0, frame.local(0x2C))));
    frame.call(osSendMesg_recomp, D_800CA5C8, 0, 1);
    goto loop_1;
}

extern "C" void func_8004072C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    frame.call(osCreateMesgQueue_recomp, D_800CA588, D_800CA5A0, 1);
    frame.call(osCreateMesgQueue_recomp, D_800CA5A8, D_800CA5C0, 1);
    frame.call(osCreateMesgQueue_recomp, D_800CA5C8, D_800CA5E0, 1);
    frame.call(osCreateThread_recomp, D_800CA600, 0x14, S32(0x80040670), 0, D_800CAFB0, 9);
    frame.call(osStartThread_recomp, D_800CA600);
}

extern "C" void func_800407C8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(osInvalDCache_recomp, arg0, arg3);
    frame.call(osPiStartDma_recomp, D_800CA5E8, 0, 0, arg1, arg0, arg3, D_800CA588);
    frame.call(osRecvMesg_recomp, D_800CA588, 0, 1);
}

extern "C" void func_80040844(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x40);
    int32_t var_s2_2 = 0, var_v1 = 0, var_v1_2 = 0;
    int32_t var_s2 = arg0;
    int32_t var_s4 = arg1;
    int32_t var_s5 = 0;
    int32_t var_s0 = S32(D_800CAFB0);
    do {
        frame.call(func_800407C8, D_800C94E8, var_s2, 0, 0x494);
        const int32_t temp_t0 = MEM_W(0, S32(D_800C94E8)) & 1;
        MEM_W(4, S32(D_800C94E8)) = (MEM_W(4, S32(D_800C94E8)) / 32) << 5;
        if (temp_t0 != 0) {
            var_s2_2 = var_s2 + 0x494;
        } else {
            var_s2_2 = var_s2 + 0x94;
        }
        const int32_t temp_t3 = MEM_B(0x10, S32(D_800C94E8));
        const int32_t temp_t4 = MEM_B(0x11, S32(D_800C94E8));
        const int32_t temp_lo = MEM_W(4, S32(D_800C94E8)) / 32 * 9;
        const int32_t temp_t5 = MEM_B(0x12, S32(D_800C94E8));
        const int32_t temp_t6 = MEM_B(0x13, S32(D_800C94E8));
        const int32_t temp_t7 = MEM_HU(0xc, S32(D_800C94E8));
        MEM_W(0x84, var_s0) = MEM_W(4, S32(D_800C94E8)) >> 1;
        MEM_W(0x80, var_s0) = var_s2_2;
        MEM_B(0x8e, var_s0) = temp_t3;
        int32_t var_s3 = temp_lo;
        MEM_B(0x8f, var_s0) = temp_t4;
        MEM_B(0x90, var_s0) = temp_t5;
        MEM_B(0x91, var_s0) = temp_t6;
        MEM_H(0x8c, var_s0) = temp_t7;
        frame.call(func_80019EC4, var_s0, D_800C94FC, 0x80);
        var_v1 = MEM_W(0, S32(D_800C94E8));
        if (var_v1 & 1) {
            const int32_t temp_a0 = var_s5 * 2 + S32(D_803F4A70);
            MEM_W(0x94, var_s0) = temp_a0;
            var_s5 += 0x200;
            frame.call(func_80019EC4, temp_a0, D_800C957C, 0x400);
            var_v1 = MEM_W(0, S32(D_800C94E8));
        } else {
            MEM_W(0x94, var_s0) = 0;
        }
        if (var_s3 & 1) {
            ++var_s3;
        }
        var_s2 = var_s3 + var_s2_2;
        var_s0 += 0x98;
    } while (var_v1 != -1);
    int32_t var_s5_2 = 0;
    int32_t var_s0_2 = S32(D_800CAFB0);
    do {
        frame.call(func_800407C8, D_800C94E8, var_s4, 0, 0x494);
        const int32_t temp_v1 = MEM_W(0, S32(D_800C94E8));
        const int32_t temp_t6_2 = temp_v1 & 1;
        MEM_W(4, S32(D_800C94E8)) = (MEM_W(4, S32(D_800C94E8)) / 32) << 5;
        if (temp_t6_2 != 0) {
            var_s4 += 0x494;
        } else {
            var_s4 += 0x94;
        }
        int32_t var_s3_2 = MEM_W(4, S32(D_800C94E8)) / 32 * 9;
        if (!(temp_v1 & 0x80)) {
            MEM_W(0x84, var_s0_2) = MEM_W(4, S32(D_800C94E8)) >> 1;
            MEM_W(0x80, var_s0_2) = var_s4;
        }
        const int32_t temp_t1 = MEM_B(0x11, S32(D_800C94E8));
        const int32_t temp_t2 = MEM_B(0x12, S32(D_800C94E8));
        const int32_t temp_t3_2 = MEM_B(0x13, S32(D_800C94E8));
        const int32_t temp_t4_2 = MEM_HU(0xc, S32(D_800C94E8));
        MEM_B(0x8e, var_s0_2) = MEM_B(0x10, S32(D_800C94E8));
        MEM_B(0x8f, var_s0_2) = temp_t1;
        MEM_B(0x90, var_s0_2) = temp_t2;
        MEM_B(0x91, var_s0_2) = temp_t3_2;
        MEM_H(0x8c, var_s0_2) = temp_t4_2;
        frame.call(func_80019EC4, var_s0_2, D_800C94FC, 0x80);
        var_v1_2 = MEM_W(0, S32(D_800C94E8));
        if (var_v1_2 & 1) {
            const int32_t temp_a0_2 = var_s5_2 * 2 + S32(D_803F4A70);
            MEM_W(0x94, var_s0_2) = temp_a0_2;
            var_s5_2 += 0x200;
            frame.call(func_80019EC4, temp_a0_2, D_800C957C, 0x400);
            var_v1_2 = MEM_W(0, S32(D_800C94E8));
        } else {
            MEM_W(0x94, var_s0_2) = 0;
        }
        if (var_s3_2 & 1) {
            ++var_s3_2;
        }
        if (!(var_v1_2 & 0x80)) {
            var_s4 += var_s3_2;
        }
        var_s0_2 += 0x98;
    } while (var_v1_2 != -1);
}

extern "C" void func_80040B04(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x40);
    frame.call(osPiReadIo_recomp, arg0, S32(frame.local(0x3C)));
    const int32_t temp_s0 = arg0 + 4;
    frame.call(func_800407C8, D_800C9980, temp_s0, 0, MEM_W(0, frame.local(0x3C)) * 0x60);
    int32_t var_s0 = temp_s0 + MEM_W(0, frame.local(0x3C)) * 0x60;
    if (var_s0 & 1) {
        ++var_s0;
    }
    frame.call(func_800407C8, D_800C9280, var_s0, 0, 0x10C);
    MEM_B(0, D_800C93AE) = int8_t(MEM_H(8, S32(D_800C9280)));
    MEM_B(0, D_8009289C) = int8_t(MEM_H(0xa, S32(D_800C9280)));
    MEM_H(0, D_800C93B0) = 0;
    MEM_B(0, D_800C93AF) = 0;
    const int32_t temp_a1 = (var_s0 + 0x10F) & ~3;
    frame.call(func_800407C8, D_803F4470, temp_a1, 0, 0x400);
    int32_t var_v0 = S32(D_803F4470);
    do {
        const int32_t temp_t5 = MEM_W(4, var_v0);
        const int32_t temp_t7 = MEM_W(8, var_v0);
        const int32_t temp_t9 = MEM_W(0xc, var_v0);
        const int32_t temp_t3 = MEM_W(0, var_v0);
        var_v0 += 0x10;
        MEM_W(-4, var_v0) = temp_t9 + S32(D_803F7270);
        MEM_W(-8, var_v0) = temp_t7 + S32(D_803F7270);
        MEM_W(-0xc, var_v0) = temp_t5 + S32(D_803F7270);
        MEM_W(-0x10, var_v0) = temp_t3 + S32(D_803F7270);
    } while (var_v0 != S32(D_803F4870));
    const int32_t temp_s0_2 = temp_a1 + 0x400;
    frame.call(func_800407C8, D_803F4870, temp_s0_2, 0, 0x200);
    frame.call(func_8006F63C, D_8009D350, D_803F7270);
    frame.call(func_800407C8, D_803F7270, temp_s0_2 + 0x200, 0, 0x7530);
}

extern "C" void func_80040C84(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t var_a0 = arg0;
    int32_t var_v1 = S32(D_800C9390);
    do {
        const int32_t temp_v0 = MEM_B(0, var_a0);
        ++var_a0;
        if (temp_v0 < 0) {
            if (temp_v0 & 1) {
                const int32_t temp_t7 = MEM_BU(0, var_a0);
                ++var_a0;
                MEM_B(0, var_v1) = temp_t7;
            } else {
                MEM_B(0, var_v1) = 0U;
            }
            if (temp_v0 & 2) {
                const int32_t temp_t9 = MEM_BU(0, var_a0);
                ++var_a0;
                MEM_B(1, var_v1) = temp_t9;
            } else {
                MEM_B(1, var_v1) = 0U;
            }
            if (temp_v0 & 4) {
                const int32_t temp_t1 = MEM_BU(0, var_a0);
                ++var_a0;
                MEM_B(2, var_v1) = temp_t1;
            } else {
                MEM_B(2, var_v1) = 0U;
            }
            if (temp_v0 & 8) {
                const int32_t temp_t3 = MEM_BU(0, var_a0);
                ++var_a0;
                MEM_B(3, var_v1) = temp_t3;
            } else {
                MEM_B(3, var_v1) = 0U;
            }
            if (temp_v0 & 0x10) {
                const int32_t temp_t5 = MEM_BU(0, var_a0);
                ++var_a0;
                MEM_B(4, var_v1) = temp_t5;
            } else {
                MEM_B(4, var_v1) = 0U;
            }
        } else {
            MEM_B(0, var_v1) = uint8_t(temp_v0);
            const int32_t temp_t6 = MEM_BU(0, var_a0);
            var_a0 += 4;
            MEM_B(1, var_v1) = temp_t6;
            MEM_B(2, var_v1) = MEM_BU(-3, var_a0);
            MEM_B(3, var_v1) = MEM_BU(-2, var_a0);
            MEM_B(4, var_v1) = MEM_BU(-1, var_a0);
        }
        const int32_t temp_t0 = MEM_BU(2, var_v1);
        var_v1 += 5;
        MEM_B(-3, var_v1) = int8_t(temp_t0 - 0x10);
    } while (var_v1 != S32(D_800C93AE));
    ctx->r2 = var_a0;
}

extern "C" void func_80040D7C(uint8_t* rdram, recomp_context* ctx) {
}

extern "C" void func_80040D84(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t temp_v1 = MEM_HU(0, S32(D_800C93D8) + arg0 * 2);
    const int32_t temp_a3 = arg0 * 6 * 0x10 + S32(D_800D47B0);
    const int32_t temp_t9 = (((arg1 * MEM_BU(0, D_800928A0)) >> 6) * MEM_W(0, D_800927A4)) >> 6;
    MEM_H(0x1e, temp_a3) = int16_t((temp_v1 * temp_t9) >> 8 << 9);
    MEM_H(0x1c, temp_a3) = int16_t(((0xFF - temp_v1) * temp_t9) >> 8 << 9);
}

extern "C" void func_80040E18(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0, S32(D_800D47C0) + arg0 * 6 * 0x10) = U32((0xDA7790 / arg1) << 0xF) / 10999U;
}

extern "C" void func_80040E80(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    int32_t temp_a3 = 0, temp_t6 = 0, temp_a0 = 0, temp_v1 = 0, temp_v1_2 = 0, var_v0 = 0;
    if (arg2 == 0) {
        var_v0 = arg0 * 6 * 0x10 + S32(D_800D47B0);
        temp_v1 = arg1 * 0x98 + S32(D_800CAFB0);
        MEM_W(8, var_v0) = 0;
        MEM_H(0xc, var_v0) = 0;
        MEM_W(0x18, var_v0) = 0;
        MEM_H(0x20, var_v0) = 0;
        MEM_H(0x24, var_v0) = 1;
        MEM_W(4, var_v0) = 0;
        MEM_W(0, var_v0) = temp_v1;
        MEM_W(0x14, var_v0) = MEM_W(0x80, temp_v1);
        MEM_W(0x28, var_v0) = MEM_W(0x84, temp_v1);
        MEM_W(0x2c, var_v0) = 0;
        return;
    }
    temp_v1_2 = arg1 * 0x98 + S32(D_800CAFB0);
    temp_a3 = MEM_W(0x94, temp_v1_2);
    if (temp_a3 == 0) {
        frame.call(func_8006F63C, D_8009D364, temp_a3);
        frame.call(func_8006F63C, D_8009D394, MEM_HU(0, D_800928A4), MEM_HU(0, D_800C93B0));
loop_4:;
        goto loop_4;
    }
    var_v0 = arg0 * 6 * 0x10 + S32(D_800D47B0);
    MEM_W(8, var_v0) = arg2;
    MEM_H(0xc, var_v0) = 0;
    MEM_W(0x18, var_v0) = 0;
    MEM_H(0x20, var_v0) = 0;
    temp_a0 = temp_a3 + (arg2 >> 7) * 2;
    MEM_W(0x14, var_v0) = MEM_W(0x80, temp_v1_2);
    MEM_W(0x28, var_v0) = MEM_W(0x84, temp_v1_2);
    temp_t6 = MEM_H(0, temp_a0) << 0x10;
    MEM_W(4, var_v0) = temp_t6;
    MEM_H(0x24, var_v0) = 1;
    MEM_W(0, var_v0) = temp_v1_2;
    MEM_W(4, var_v0) = temp_t6 + (MEM_H(2, temp_a0) & 0xFFFF);
    MEM_W(0x2c, var_v0) = 0;
}

extern "C" void func_80040FE4(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t temp_t0_2 = 0, temp_t2 = 0, temp_t0 = 0, temp_t7 = 0, temp_t8 = 0, temp_t8_2 = 0, var_v0 = 0, temp_a3 = 0, temp_a3_2 = 0, temp_a1 = 0, temp_a1_2 = 0, temp_a2 = 0, var_v1 = 0, var_v1_2 = 0;
    temp_a2 = arg0 & 0xFF;
    temp_a3 = temp_a2 + S32(D_800C947C);
    temp_a1 = MEM_B(0, temp_a3);
    temp_t7 = temp_a1 & 0x1F;
    temp_t8 = MEM_BU(0, S32(D_800C94CC) + temp_a2) & 3;
    switch (temp_t8) {
    default:
        var_v1 = MEM_HU(0, frame.local(0x26));
        break;
    case 0:
        var_v1_2 = S32(D_800927A8) + temp_t7;
block_11:;
        var_v1 = uint16_t(MEM_BU(0, var_v1_2));
        break;
    case 1:
        temp_t0 = (temp_t7 * 8) & 0xFF;
        var_v0 = temp_t0;
        if (temp_a1 < 0) {
            var_v0 = (0xFF - temp_t0) & 0xFF;
        }
        var_v1 = var_v0 & 0xFFFF;
        break;
    case 2:
        var_v1 = 0xFF;
        break;
    case 3:
        var_v1_2 = S32(D_800927A8) + temp_t7;
        goto block_11;
    }
    temp_t8_2 = ((U32((var_v1 * MEM_BU(0, S32(D_800C948C) + temp_a2)) & 0xFFFF) >> 7) * 4) & 0xFFFF;
    if (temp_a1 >= 0) {
        temp_t0_2 = MEM_H(0, S32(D_800C93C8) + temp_a2 * 2);
        arg0 = temp_a2;
        MEM_W(0, frame.local(0x1C)) = temp_a3;
        frame.call(func_80040E18, temp_a2, temp_t0_2 + temp_t8_2);
    } else {
        temp_t2 = MEM_H(0, S32(D_800C93C8) + temp_a2 * 2);
        arg0 = temp_a2;
        MEM_W(0, frame.local(0x1C)) = temp_a3;
        frame.call(func_80040E18, temp_a2, temp_t2 - temp_t8_2);
    }
    temp_a3_2 = MEM_W(0, frame.local(0x1C));
    MEM_B(0, temp_a3_2) += MEM_BU(0, S32(D_800C9484) + uint8_t(arg0));
    temp_a1_2 = MEM_B(0, temp_a3_2);
    if (temp_a1_2 >= 0x20) {
        MEM_B(0, temp_a3_2) = temp_a1_2 - 0x40;
    }
}

extern "C" void func_80041154(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    const int32_t temp_a3 = arg0 & 0xFF;
    const int32_t temp_v1 = temp_a3 * 2;
    const int32_t temp_v0 = temp_v1 + S32(D_800C93C8);
    int32_t var_a1 = MEM_H(0, temp_v0);
    const int32_t temp_a2 = MEM_H(0, S32(D_800C9468) + temp_v1);
    if (var_a1 < temp_a2) {
        MEM_H(0, temp_v0) = var_a1 + MEM_BU(0, S32(D_800C9474) + temp_a3) * 4;
        var_a1 = MEM_H(0, temp_v0);
        if (temp_a2 < var_a1) {
            MEM_H(0, temp_v0) = temp_a2;
            var_a1 = MEM_H(0, temp_v0);
        }
    }
    if (temp_a2 < var_a1) {
        MEM_H(0, temp_v0) = var_a1 - MEM_BU(0, S32(D_800C9474) + temp_a3) * 4;
        var_a1 = MEM_H(0, temp_v0);
        if (var_a1 < temp_a2) {
            MEM_H(0, temp_v0) = temp_a2;
            var_a1 = MEM_H(0, temp_v0);
        }
    }
    frame.call(func_80040E18, temp_a3, var_a1);
}

extern "C" void func_8004120C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x68);
    int32_t sp44 = 0, var_s4 = 0, var_s3 = 0, temp_a2 = 0, var_a2 = 0, temp_s6 = 0, temp_t6 = 0, temp_t7 = 0, var_s1 = 0, var_s5 = 0, temp_v0_2 = 0, temp_v0_3 = 0, var_a1 = 0, temp_s0 = 0, temp_s0_2 = 0, temp_v0 = 0, temp_v1 = 0, temp_v1_3 = 0, temp_v1_2 = 0;
    temp_s6 = arg0 & 0xFF;
    var_s4 = S32(D_800C9390);
    var_s3 = S32(D_800C93C8);
    var_s1 = 0;
    var_s5 = 0;
    do {
        temp_a2 = MEM_H(0, var_s3);
        if (temp_a2 != 0) {
            temp_v0 = MEM_BU(4, var_s4);
            temp_v1 = MEM_BU(3, var_s4);
            temp_t6 = (temp_v0 >> 4) & 0xFF;
            temp_t7 = temp_v0 & 0xF;
            switch (temp_v1) {
            case 1:
                MEM_H(0, var_s3) = temp_a2 - temp_v0 * 4;
                var_a2 = MEM_H(0, var_s3);
                if (var_a2 < 0x38) {
                    MEM_H(0, var_s3) = 0x38;
                    var_a2 = MEM_H(0, var_s3);
                }
                frame.call(func_80040E18, var_s1, var_a2);
                break;
            case 2:
                MEM_H(0, var_s3) = temp_a2 + temp_v0 * 4;
                frame.call(func_80040E18, var_s1, MEM_H(0, var_s3));
                break;
            case 3:
                frame.call(func_80041154, var_s1 & 0xFF);
                break;
            case 4:
                frame.call(func_80040FE4, var_s1 & 0xFF);
                break;
            case 10:
                temp_v0_2 = var_s1 + S32(D_800C93C0);
                MEM_B(0, temp_v0_2) = MEM_B(0, temp_v0_2) + temp_t6 - temp_t7;
                var_a1 = MEM_B(0, temp_v0_2);
                if (var_a1 < 0) {
                    MEM_B(0, temp_v0_2) = 0;
                    var_a1 = MEM_B(0, temp_v0_2);
                }
                if (var_a1 >= 0x41) {
                    MEM_B(0, temp_v0_2) = 0x40;
                    var_a1 = MEM_B(0, temp_v0_2);
                }
                frame.call(func_80040D84, var_s1, var_a1);
                break;
            case 14:
                switch (temp_t6) {
                case 9:
                    if (temp_t7 != 0 && temp_s6 % temp_t7 == 0) {
                        temp_s0 = MEM_BU(-1, S32(D_800C9980) + MEM_B(0, S32(D_800C93E4) + var_s1) * 0x60 + MEM_BU(0, S32(D_800C93EC) + var_s1));
                        if (MEM_BU(0, S32(D_800C943C) + var_s1) != 0) {
                            frame.call(func_80040E80, var_s1, temp_s0, MEM_HU(0, S32(D_800C9430) + var_s5));
                        } else {
                            frame.call(func_80040E80, var_s1, temp_s0, 0);
                        }
                    }
                    break;
                case 12:
                    if (temp_t7 == temp_s6) {
                        MEM_B(0, S32(D_800C93C0) + var_s1) = 0;
                        frame.call(func_80040D84, var_s1, 0);
                    }
                    break;
                case 13:
                    if (temp_t7 == temp_s6) {
                        temp_s0_2 = MEM_BU(-1, S32(D_800C9980) + MEM_B(0, S32(D_800C93E4) + var_s1) * 0x60 + MEM_BU(0, var_s4));
                        temp_v0_3 = var_s1 + S32(D_800C93C0);
                        if (MEM_BU(1, var_s4) != 0) {
                            temp_v1_2 = temp_s0_2 * 0x98 + S32(D_800CAFB0);
                            MEM_B(0, temp_v0_3) = MEM_B(0x90, temp_v1_2);
                            MEM_H(0, S32(D_800C93D8) + var_s5) = MEM_HU(0x8c, temp_v1_2);
                        }
                        temp_v1_3 = MEM_BU(2, var_s4);
                        if (temp_v1_3 < 0x41) {
                            MEM_B(0, temp_v0_3) = int8_t(temp_v1_3);
                        }
                        sp44 = temp_v0_3;
                        frame.call(func_80040E18, var_s1, temp_a2);
                        frame.call(func_80040D84, var_s1, MEM_B(0, temp_v0_3));
                        if (MEM_BU(0, var_s1 + S32(D_800C943C)) != 0) {
                            frame.call(func_80040E80, var_s1, temp_s0_2, MEM_HU(0, S32(D_800C9430) + var_s5));
                        } else {
                            frame.call(func_80040E80, var_s1, temp_s0_2, 0);
                        }
                    }
                    break;
                }
                break;
            }
        }
        ++var_s1;
        var_s5 += 2;
        var_s3 += 2;
        var_s4 += 5;
    } while (var_s1 != 6);
}

extern "C" void func_800415BC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    int32_t temp_t6 = 0, temp_v0 = 0;
    temp_t6 = arg1 & 0xFF;
    temp_v0 = temp_t6 & 0xF0;
    switch (temp_v0) {
    case 0xB0:
        MEM_H(0, S32(D_800C93D8) + arg0 * 2) = (temp_t6 & 0xF) * 0x10;
        frame.call(func_80040D84, arg0, MEM_B(0, S32(D_800C93C0) + arg0));
        return;
    default:
        frame.call(func_8006F63C, D_8009D3A8, temp_t6, temp_t6);
    case 0xF0:
        return;
    }
}

extern "C" void func_8004163C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x70);
    int32_t sp64 = 0, sp60 = 0, sp40 = 0, var_s1 = 0, var_s2 = 0, temp_a1_3 = 0, temp_a2 = 0, temp_t7_2 = 0, temp_v1_2 = 0, temp_v1_3 = 0, temp_v1_4 = 0, temp_v1_5 = 0, var_a1_2 = 0, var_fp = 0, var_s0 = 0, var_s0_2 = 0, var_s6 = 0, temp_s3_2 = 0, temp_t7 = 0, temp_s2 = 0, temp_t9 = 0, var_v0 = 0, temp_v0_3 = 0, var_s4 = 0, var_s4_2 = 0, temp_a1 = 0, temp_a1_2 = 0, temp_a3 = 0, temp_s3 = 0, temp_t0 = 0, temp_t6 = 0, temp_t9_2 = 0, temp_v0_4 = 0, temp_v0_5 = 0, temp_v0_6 = 0, temp_v1 = 0, var_a1 = 0, var_a1_3 = 0, var_a3 = 0, temp_a0 = 0, temp_v0 = 0, temp_v0_2 = 0;
    uint8_t sp57 = 0;
    sp64 = 0;
    sp60 = 0;
    MEM_W(0, D_800C93B4) = frame.call(func_80040C84, MEM_W(0, D_800C93B4));
    var_s1 = S32(D_800C9390);
    var_s4 = S32(D_800C940C);
    var_s6 = S32(D_800C93E4);
    var_s0 = 0;
    var_fp = sp40;
loop_1:;
    temp_s3 = MEM_BU(4, var_s1);
    temp_v1 = MEM_BU(1, var_s1);
    temp_t6 = (temp_s3 >> 4) & 0xFF;
    temp_s3_2 = temp_s3 & 0xF;
    if (temp_v1 != 0) {
        MEM_B(0, var_s6) = temp_v1 - 1;
        var_a1 = MEM_BU(0, var_s1);
        var_a3 = MEM_BU(0, S32(D_800C997F) + (MEM_B(0, var_s6) * 0x60 + var_a1));
        if (MEM_BU(3, var_s1) != 0xE || temp_t6 != 0xD) {
            temp_v0 = var_a3 * 0x98 + S32(D_800CAFB0);
            MEM_B(0, S32(D_800C93C0) + var_s0) = MEM_B(0x90, temp_v0);
            MEM_H(0, S32(D_800C93D8) + var_s0 * 2) = MEM_HU(0x8c, temp_v0);
            var_a1 = MEM_BU(0, var_s1);
        }
    } else {
        var_a1 = MEM_BU(0, var_s1);
        var_a3 = MEM_BU(0, S32(D_800C997F) + (MEM_B(0, var_s6) * 0x60 + var_a1));
    }
    if (var_a1 != 0) {
        MEM_B(0, S32(D_800C93EC) + var_s0) = var_a1;
        temp_v0_2 = var_a3 * 0x98 + S32(D_800CAFB0);
        var_fp = MEM_B(0x8f, temp_v0_2);
        temp_t7 = MEM_B(0x8e, temp_v0_2) + MEM_BU(0, var_s1);
        temp_a2 = temp_t7 & 0xFF;
        MEM_B(0, var_s0 + S32(D_800C93F4)) = temp_t7;
        temp_v1_2 = var_s0 * 2;
        temp_s2 = temp_v1_2 + S32(D_800C9400);
        if (var_fp < 0) {
            var_a1_2 = (-var_fp & 0xF) * -2;
        } else {
            var_a1_2 = (var_fp & 0xF) * 2;
        }
        temp_a0 = (temp_a2 % 12 * 8 + (var_fp >> 4)) * 2 + S32(D_800927D8);
        temp_t0 = MEM_BU(0, var_s0 + S32(D_800C94CC));
        MEM_B(0, var_s0 + S32(D_800C943C)) = 0;
        MEM_B(0, var_s0 + S32(D_800C94BC)) = 0;
        MEM_W(0, var_s0 * 4 + S32(D_800C9418)) = var_a3;
        sp64 = var_s0;
        MEM_B(0, var_s4) = 1;
        MEM_H(0, temp_s2) = uint16_t((MEM_H(2, temp_a0) * var_a1_2 + MEM_H(0, temp_a0) * (0x20 - var_a1_2)) >> (temp_a2 / 12));
        if ((temp_t0 & 0xF) < 4) {
            MEM_B(0, S32(D_800C947C) + var_s0) = 0;
        }
        if (temp_t0 >> 4 < 4) {
            MEM_B(0, S32(D_800C9494) + var_s0) = 0;
        }
        temp_a1 = MEM_BU(3, var_s1);
        if (temp_a1 != 3 && temp_a1 != 5 && temp_a1 != 0x16) {
            MEM_H(0, S32(D_800C93C8) + temp_v1_2) = MEM_HU(0, temp_s2);
        }
    } else {
        MEM_B(0, var_s4) = 0;
    }
    temp_a1_2 = MEM_BU(2, var_s1);
    if (temp_a1_2 < 0x41 && temp_a1_2 >= 0) {
        MEM_B(0, S32(D_800C93C0) + var_s0) = temp_a1_2;
    } else {
        sp57 = temp_t6;
        frame.call(func_800415BC, var_s0, temp_a1_2);
    }
    if (MEM_BU(0, var_s1) == 0x85) {
        MEM_B(0, S32(D_800C93C0) + var_s0) = 0;
    }
    var_a1_3 = MEM_BU(3, var_s1);
    switch (var_a1_3) {
    case 0:
        var_s2 = var_s0 * 2 + S32(D_800C93C8);
block_87:;
        if (var_a1_3 != 7) {
            frame.call(func_80040D84, var_s0, MEM_B(0, S32(D_800C93C0) + var_s0));
        }
        temp_a1_3 = MEM_H(0, var_s2);
        if (temp_a1_3 != 0) {
            frame.call(func_80040E18, var_s0, temp_a1_3);
        }
block_91:;
        ++var_s0;
        var_s6 += 1;
        var_s4 += 1;
        var_s1 += 5;
        if (var_s0 >= 6) {
            sp40 = var_fp;
            var_s0_2 = 0;
            if (sp64 >= 0) {
                var_s4_2 = S32(D_800C940C);
                do {
                    if (MEM_BU(0, var_s4_2) != 0) {
                        temp_a3 = MEM_BU(-1, S32(D_800C9980) + MEM_B(0, S32(D_800C93E4) + var_s0_2 * 1) * 0x60 + MEM_BU(0, S32(D_800C93EC) + var_s0_2));
                        if (MEM_BU(0, S32(D_800C943C) + var_s0_2) != 0) {
                            frame.call(func_80040E80, var_s0_2, temp_a3, MEM_HU(0, S32(D_800C9430) + var_s0_2 * 2));
                        } else {
                            frame.call(func_80040E80, var_s0_2, temp_a3, 0);
                        }
                    }
                    ++var_s0_2;
                    var_s4_2 += 1;
                } while (sp64 + 1 != var_s0_2);
            }
            return;
        }
        goto loop_1;
    case 1:
        var_s2 = var_s0 * 2 + S32(D_800C93C8);
        goto block_87;
    case 2:
        var_s2 = var_s0 * 2 + S32(D_800C93C8);
        goto block_87;
    case 12:
        temp_v0_3 = S32(D_800C93C0) + var_s0;
        MEM_B(0, temp_v0_3) = MEM_BU(4, var_s1);
        var_s2 = var_s0 * 2 + S32(D_800C93C8);
        if (int8_t(MEM_BU(0, temp_v0_3)) >= 0x41) {
            MEM_B(0, temp_v0_3) = 0x40;
        }
block_86:;
        var_a1_3 = MEM_BU(3, var_s1);
        goto block_87;
    case 3:
        temp_v0_4 = MEM_BU(4, var_s1);
        if (temp_v0_4 != 0) {
            MEM_B(0, S32(D_800C9474) + var_s0) = temp_v0_4;
        }
    case 5:
        temp_v1_3 = var_s0 * 2;
        MEM_H(0, S32(D_800C9468) + temp_v1_3) = MEM_HU(0, S32(D_800C9400) + temp_v1_3);
        MEM_B(0, var_s4) = 0;
        var_s2 = temp_v1_3 + S32(D_800C93C8);
        goto block_86;
    case 4:
        var_s2 = var_s0 * 2 + S32(D_800C93C8);
        if (temp_t6 != 0) {
            MEM_B(0, S32(D_800C9484) + var_s0) = temp_t6;
        }
        if (temp_s3_2 != 0) {
            MEM_B(0, S32(D_800C948C) + var_s0) = temp_s3_2;
        }
        goto block_86;
    case 6:
        var_s2 = var_s0 * 2 + S32(D_800C93C8);
        goto block_87;
    case 7:
        var_s2 = var_s0 * 2 + S32(D_800C93C8);
        if (temp_t6 != 0) {
            MEM_B(0, S32(D_800C949C) + var_s0) = temp_t6;
        }
        if (temp_s3_2 != 0) {
            MEM_B(0, S32(D_800C94A4) + var_s0) = temp_s3_2;
        }
        goto block_86;
    case 8:
        temp_v1_4 = var_s0 * 2;
        MEM_H(0, S32(D_800C93D8) + temp_v1_4) = int16_t(MEM_BU(4, var_s1));
        var_s2 = temp_v1_4 + S32(D_800C93C8);
        frame.call(func_80040D84, var_s0, MEM_B(0, S32(D_800C93C0) + var_s0));
        goto block_86;
    case 9:
        temp_v0_5 = MEM_BU(4, var_s1);
        temp_v1_5 = var_s0 * 2;
        var_s2 = temp_v1_5 + S32(D_800C93C8);
        if (temp_v0_5 != 0) {
            MEM_H(0, S32(D_800C9430) + temp_v1_5) = temp_v0_5 << 8;
        }
        MEM_B(0, var_s0 + S32(D_800C943C)) = 1;
        goto block_86;
    case 10:
        var_s2 = var_s0 * 2 + S32(D_800C93C8);
        goto block_87;
    case 11:
        MEM_H(0, D_800928A4) = uint16_t(MEM_BU(4, var_s1));
        MEM_H(0, D_800C93B0) = 0xFFFF;
        MEM_W(0, D_800C93B4) = MEM_W(0, S32(D_803F4470) + MEM_BU(0, S32(D_800C928C) + MEM_HU(0, D_800928A4)) * 4);
        var_a1_3 = MEM_BU(3, var_s1);
        var_s2 = var_s0 * 2 + S32(D_800C93C8);
        goto block_87;
    case 13:
        var_s2 = var_s0 * 2 + S32(D_800C93C8);
        if (temp_t6 != 0 || temp_s3_2 != 0) {
            frame.call(func_8006F63C, D_8009D3C8, (var_fp & 0xF) * 2);
loop_56:;
            goto loop_56;
        }
        MEM_H(0, D_800C93B0) = 0;
        temp_t7_2 = sp60 != 0;
        sp60 = 1;
        var_v0 = MEM_HU(0, D_800928A4);
        if (temp_t7_2 == 0) {
            temp_t9 = var_v0 + 1;
            MEM_H(0, D_800928A4) = temp_t9;
            var_v0 = temp_t9 & 0xFFFF;
        }
        if (MEM_H(0, D_800C9280) < var_v0) {
            MEM_H(0, D_800928A4) = 0;
        }
        goto block_86;
    case 15:
        temp_v0_6 = MEM_BU(4, var_s1);
        var_s2 = var_s0 * 2 + S32(D_800C93C8);
        if (temp_v0_6 < 0x20) {
            MEM_B(0, D_800C93AE) = temp_v0_6;
        } else {
            MEM_B(0, D_8009289C) = temp_v0_6;
            frame.call(func_80040D7C);
        }
        goto block_86;
    case 14:
        switch (temp_t6) {
        case 1:
            frame.call(func_8006F63C, D_8009D3E4, var_a1_3);
block_80:;
            var_a1_3 = MEM_BU(3, var_s1);
        default:
            var_s2 = var_s0 * 2 + S32(D_800C93C8);
            goto block_87;
        case 2:
            frame.call(func_8006F63C, D_8009D3FC, var_a1_3);
            goto block_80;
        case 3:
            frame.call(func_8006F63C, D_8009D414, var_a1_3);
            goto block_80;
        case 4:
            frame.call(func_8006F63C, D_8009D42C, var_a1_3);
            goto block_80;
        case 5:
            frame.call(func_8006F63C, D_8009D444, var_a1_3);
            goto block_80;
        case 6:
            frame.call(func_8006F63C, D_8009D45C, var_a1_3);
            goto block_80;
        case 7:
            frame.call(func_8006F63C, D_8009D474, var_a1_3);
            goto block_80;
        case 8:
            frame.call(func_8006F63C, D_8009D48C, var_a1_3);
            goto block_80;
        case 10:
            frame.call(func_8006F63C, D_8009D4A4, var_a1_3);
            goto block_80;
        case 11:
            frame.call(func_8006F63C, D_8009D4BC, var_a1_3);
            goto block_80;
        case 13:
            MEM_B(0, var_s4) = 0;
            break;
        case 14:
            MEM_B(0, D_800C93AF) = temp_s3_2;
            goto block_80;
        }
        goto block_91;
    case 16:
        var_s2 = var_s0 * 2 + S32(D_800C93C8);
        frame.call(func_8006F63C, D_8009D4D4, var_a1_3);
        temp_t9_2 = MEM_BU(4, var_s1);
        MEM_B(0, D_800928A0) = temp_t9_2;
        if ((temp_t9_2 & 0xFF) >= 0x41) {
            MEM_B(0, D_800928A0) = 0x40;
        }
        goto block_86;
    default:
        var_s2 = var_s0 * 2 + S32(D_800C93C8);
        frame.call(func_8006F63C, D_8009D4F4, var_a1_3, MEM_HU(0, D_800928A4), MEM_HU(0, D_800C93B0));
        goto block_86;
    }
}

extern "C" void func_80041F54(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    int32_t temp_t6 = (MEM_HU(0, D_800CA580) + 1) & 0xFFFF;
    if (temp_t6 >= MEM_BU(0, D_800C93AE)) {
        MEM_H(0, D_800CA580) = 0;
        if (MEM_HU(0, D_800C93B0) == MEM_HU(0, S32(D_803F4870) + MEM_BU(0xc, S32(D_800C9280) + MEM_HU(0, D_800928A4)) * 2)) {
            const int32_t temp_t3 = MEM_HU(0, D_800928A4) + 1;
            int32_t var_v0 = temp_t3 & 0xFFFF;
            MEM_H(0, D_800928A4) = temp_t3;
            if (var_v0 >= MEM_H(0, S32(D_800C9280))) {
                MEM_H(0, D_800928A4) = uint16_t(MEM_H(2, S32(D_800C9280)));
                var_v0 = MEM_H(2, S32(D_800C9280)) & 0xFFFF;
            }
            MEM_H(0, D_800C93B0) = 0;
            MEM_W(0, D_800C93B4) = MEM_W(0, S32(D_803F4470) + MEM_BU(0xc, S32(D_800C9280) + var_v0) * 4);
        }
        if (MEM_BU(0, D_800C93AF) == 0) {
            frame.call(func_8004163C);
            ++MEM_H(0, D_800C93B0);
            return;
        }
        MEM_B(0, D_800C93AF) -= 1;
        return;
    }
    MEM_H(0, D_800CA580) = uint16_t(temp_t6);
    frame.call(func_8004120C, temp_t6 & 0xFF);
}

extern "C" void func_80042070(uint8_t* rdram, recomp_context* ctx) {
    int32_t sp50 = S32(D_800C94A4);
    int32_t sp44 = S32(D_800C94CC);
    int32_t sp40 = S32(D_800C94BC);
    int32_t sp4C = S32(D_800C94AC);
    int32_t sp48 = S32(D_800C94B4);
    MEM_W(0, D_800927A0) = 0;
    int32_t var_ra = S32(D_800C949C);
    int32_t var_fp = S32(D_800C9494);
    int32_t var_s7 = S32(D_800C948C);
    int32_t var_s6 = S32(D_800C9484);
    int32_t var_s5 = S32(D_800C947C);
    int32_t var_s4 = S32(D_800C945C);
    int32_t var_s3 = S32(D_800C9454);
    int32_t var_s2 = S32(D_800C9474);
    int32_t var_s1 = S32(D_800C9468);
    int32_t var_s0 = S32(D_800C944C);
    int32_t var_t5 = S32(D_800C9444);
    int32_t var_t4 = S32(D_800C943C);
    int32_t var_t3 = S32(D_800C9430);
    int32_t var_t2 = S32(D_800C940C);
    int32_t var_t1 = S32(D_800C9400);
    int32_t var_t0 = S32(D_800C93EC);
    int32_t var_a3 = S32(D_800C93E4);
    int32_t var_a2 = S32(D_800C93C8);
    int32_t var_a1 = S32(D_800C93C0);
    int32_t var_a0 = S32(D_800C93B8);
    int32_t sp38 = S32(D_800C93D8);
    int32_t sp3C = S32(D_800C94D4);
    const int32_t sp30 = S32(D_800CAFB0);
    int32_t var_v1 = 0;
    const int32_t sp34 = MEM_W(0, D_800CB030);
    do {
        MEM_B(0, var_a0) = 0;
        MEM_B(0, var_a1) = 0;
        MEM_H(0, var_a2) = 0;
        MEM_B(0, var_a3) = 0;
        MEM_B(0, var_t0) = 0;
        MEM_H(0, var_t1) = 0;
        MEM_B(0, var_t2) = 0;
        MEM_H(0, var_t3) = 0;
        MEM_B(0, var_t4) = 0;
        MEM_B(0, var_t5) = 0;
        MEM_B(0, var_s0) = 0;
        MEM_H(0, var_s1) = 0;
        MEM_B(0, var_s2) = 0;
        MEM_B(0, var_s3) = 0;
        MEM_B(0, var_s4) = 0;
        MEM_B(0, var_s5) = 0;
        MEM_B(0, var_s6) = 0;
        MEM_B(0, var_s7) = 0;
        MEM_B(0, var_fp) = 0;
        MEM_B(0, var_ra) = 0;
        MEM_B(0, sp50) = 0;
        var_a0 += 1;
        MEM_B(0, sp4C) = 0;
        var_a1 += 1;
        var_a2 += 2;
        MEM_B(0, sp48) = 0;
        var_a3 += 1;
        MEM_B(0, sp44) = 0;
        var_t0 += 1;
        var_t1 += 2;
        MEM_B(0, sp40) = 0;
        const int32_t temp_t7 = var_v1 * 2;
        ++var_v1;
        MEM_B(0, sp3C) = 0;
        MEM_H(0, sp38) = 0x80;
        const int32_t temp_v0 = temp_t7 * 0x30 + S32(D_800D47B0);
        MEM_W(0x44, temp_v0) = sp34;
        MEM_W(0x30, temp_v0) = sp30;
        sp50 += 1;
        MEM_H(0x54, temp_v0) = 1;
        sp48 += 1;
        sp4C += 1;
        sp44 += 1;
        sp40 += 1;
        sp38 += 2;
        sp3C += 1;
        var_t2 += 1;
        var_t3 += 2;
        var_t4 += 1;
        var_t5 += 1;
        var_s0 += 1;
        var_s1 += 2;
        var_s2 += 1;
        var_s3 += 1;
        var_s4 += 1;
        var_s5 += 1;
        var_s6 += 1;
        var_s7 += 1;
        var_fp += 1;
        var_ra += 1;
        MEM_H(0x4c, temp_v0) = 0;
        MEM_H(0x4e, temp_v0) = 0;
        MEM_W(0x40, temp_v0) = 0;
        MEM_W(0x38, temp_v0) = 0;
        MEM_H(0x3c, temp_v0) = 0;
        MEM_W(0x48, temp_v0) = 0;
        MEM_H(0x50, temp_v0) = 0;
    } while (var_v1 != 6);
    MEM_H(0, D_800C93B0) = 0;
    MEM_H(0, D_800928A4) = 0;
    MEM_W(0, D_800C93B4) = MEM_W(0, S32(D_803F4470) + MEM_BU(0, S32(D_800C928C) + (0 & 0xFFFF)) * 4);
    MEM_B(0, D_800C93AF) = 0;
}

extern "C" void func_800423B4(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0xb8);
    int32_t sp54 = S32(D_800C94AC);
    int32_t var_v0 = S32(D_800C93D8);
    int32_t var_fp = S32(D_800C94A4);
    int32_t var_s7 = S32(D_800C949C);
    int32_t var_s6 = S32(D_800C9494);
    int32_t var_s5 = S32(D_800C948C);
    int32_t var_s4 = S32(D_800C9484);
    int32_t var_s3 = S32(D_800C947C);
    int32_t var_s2 = S32(D_800C945C);
    int32_t var_s1 = S32(D_800C9454);
    int32_t var_s0 = S32(D_800C9474);
    int32_t var_ra = S32(D_800C9468);
    int32_t var_t5 = S32(D_800C944C);
    int32_t var_t4 = S32(D_800C9444);
    int32_t var_t3 = S32(D_800C943C);
    int32_t var_t2 = S32(D_800C9430);
    int32_t var_t1 = S32(D_800C940C);
    int32_t var_t0 = S32(D_800C9400);
    int32_t var_a3 = S32(D_800C93EC);
    int32_t var_a2 = S32(D_800C93E4);
    int32_t var_a1 = S32(D_800C93C8);
    int32_t var_a0 = S32(D_800C93C0);
    int32_t var_v1 = S32(D_800C93B8);
    int32_t sp44 = S32(D_800C94D4);
    int32_t sp50 = S32(D_800C94B4);
    int32_t sp4C = S32(D_800C94CC);
    int32_t sp48 = S32(D_800C94BC);
    const int32_t spB4 = 0;
    do {
        MEM_B(0, var_v1) = 0;
        MEM_B(0, var_a0) = 0;
        MEM_H(0, var_a1) = 0;
        MEM_B(0, var_a2) = 0;
        MEM_B(0, var_a3) = 0;
        MEM_H(0, var_t0) = 0;
        MEM_B(0, var_t1) = 0;
        MEM_H(0, var_t2) = 0;
        MEM_B(0, var_t3) = 0;
        MEM_B(0, var_t4) = 0;
        MEM_B(0, var_t5) = 0;
        MEM_H(0, var_ra) = 0;
        MEM_B(0, var_s0) = 0;
        MEM_B(0, var_s1) = 0;
        MEM_B(0, var_s2) = 0;
        MEM_B(0, var_s3) = 0;
        MEM_B(0, var_s4) = 0;
        MEM_B(0, var_s5) = 0;
        MEM_B(0, var_s6) = 0;
        MEM_B(0, var_s7) = 0;
        MEM_B(0, var_fp) = 0;
        MEM_B(0, sp54) = 0;
        var_v0 += 2;
        var_v1 += 1;
        MEM_B(0, sp50) = 0;
        var_a0 += 1;
        MEM_B(0, sp4C) = 0;
        var_a1 += 2;
        var_a2 += 1;
        MEM_B(0, sp48) = 0;
        var_a3 += 1;
        var_t0 += 2;
        MEM_B(0, sp44) = 0;
        MEM_H(-2, var_v0) = 0x80;
        sp54 += 1;
        sp50 += 1;
        sp4C += 1;
        sp44 += 1;
        sp48 += 1;
        var_t1 += 1;
        var_t2 += 2;
        var_t3 += 1;
        var_t4 += 1;
        var_t5 += 1;
        var_ra += 2;
        var_s0 += 1;
        var_s1 += 1;
        var_s2 += 1;
        var_s3 += 1;
        var_s4 += 1;
        var_s5 += 1;
        var_s6 += 1;
        var_s7 += 1;
        var_fp += 1;
    } while (var_v0 != S32(D_800C93E4));
    MEM_H(0, D_800C93B0) = 0;
    MEM_H(0, D_800928A4) = 0;
    MEM_W(0, D_800C93B4) = MEM_W(0, S32(D_803F4470) + MEM_BU(0, S32(D_800C928C) + (0 & 0xFFFF)) * 4);
    MEM_B(0, D_800C93AF) = 0;
    frame.call(func_80040D7C);
    MEM_W(0, D_800927A0) = 1;
}

extern "C" void func_80042680(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    MEM_W(0, D_800927A0) = 0;
    frame.call(func_8004072C);
    MEM_W(0, D_800D4E78) = S32(D_803F0400) | 0xA0000000;
    MEM_W(0, D_800D5888) = S32(D_803E0000);
    int32_t var_v0 = S32(D_800D5930);
    int32_t var_v1 = S32(D_800D5910);
    do {
        var_v0 += 0x10;
        MEM_B(1, var_v1) = 0;
        MEM_W(-0xc, var_v0) = 0;
        MEM_B(2, var_v1) = 0;
        MEM_W(-8, var_v0) = 0;
        MEM_B(3, var_v1) = 0;
        MEM_W(-4, var_v0) = 0;
        var_v1 += 4;
        MEM_B(-4, var_v1) = 0;
        MEM_W(-0x10, var_v0) = 0;
    } while (var_v0 != S32(D_800D59B0));
    frame.call(func_80019E28, D_803F0400, 0, 0x4000);
    frame.call(osCreateMesgQueue_recomp, D_800D4EA0, D_800D4EB8, 0x100);
    frame.call(func_80042B10);
    const int32_t result1 = frame.call(wdc_ai_set_buffer, D_803F0400, 0x4000);
    if (result1 == -1) {
        do {
        } while (S32(frame.call(wdc_ai_set_buffer, D_803F0400, 0x4000)) == -1);
    }
    const int32_t result2 = frame.call(wdc_ai_set_buffer, D_803F0400, 0x4000);
    if (result2 == -1) {
        do {
        } while (S32(frame.call(wdc_ai_set_buffer, D_803F0400, 0x4000)) == -1);
    }
    frame.call(wdc_ai_set_frequency, 0x55F0);
}

extern "C" void func_800427B8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t arg2 = ctx->r6;
    int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x40);
    arg2 = 0;
    arg3 = 0;
    frame.call(osPiReadIo_recomp, arg1, S32(frame.local(0x38)));
    const int32_t temp_s0 = uint16_t(arg0) * 0x98 + S32(D_800CAFB0);
    MEM_W(0x80, temp_s0) = arg1 + 0x84;
    MEM_W(0x84, temp_s0) = MEM_W(0, frame.local(0x38));
    frame.call(osInvalDCache_recomp, temp_s0, 0x80);
    frame.call(osPiStartDma_recomp, D_800AA618, 1, 0, arg1 + 4, temp_s0, 0x80, D_800A90E8);
    frame.call(osRecvMesg_recomp, D_800A90E8, 0, 1);
}

extern "C" void func_80042880(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t temp_v0 = (((arg0 & 0xFFFF) * 2 + 1) & 0xFFFF) * 0x30 + S32(D_800D47B0);
    const int32_t temp_v1 = (arg1 & 0xFFFF) * 0x98 + S32(D_800CAFB0);
    MEM_W(0x10, temp_v0) = 0x10000;
    MEM_W(8, temp_v0) = 0;
    MEM_H(0xc, temp_v0) = 0;
    MEM_W(0x18, temp_v0) = 0;
    MEM_H(0x20, temp_v0) = 0;
    MEM_W(0x14, temp_v0) = MEM_W(0x80, temp_v1);
    const int32_t temp_t8 = MEM_W(0, D_8009297C) << 0xE >> 5;
    MEM_H(0x1c, temp_v0) = int16_t(temp_t8);
    MEM_H(0x1e, temp_v0) = int16_t(temp_t8);
    MEM_W(0, temp_v0) = temp_v1;
    MEM_H(0x24, temp_v0) = -1;
    MEM_W(0x2c, temp_v0) = arg2;
    MEM_W(0x28, temp_v0) = MEM_W(0x84, temp_v1);
}

extern "C" void func_80042A00(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    if (MEM_W(0, S32(D_800D47C0) + (arg0 & 0xFFFF) * 6 * 0x10) == 0) {
        ctx->r2 = 1;
        return;
    }
    ctx->r2 = 0;
}

extern "C" void func_80042A44(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t temp_v0 = (((arg0 & 0xFFFF) * 2 + 1) & 0xFFFF) * 0x30 + S32(D_800D47B0);
    MEM_W(0x10, temp_v0) = arg1;
    MEM_H(0x24, temp_v0) |= 1;
}

extern "C" void func_80042A8C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t temp_v0 = (((arg0 & 0xFFFF) * 2 + 1) & 0xFFFF) * 0x30 + S32(D_800D47B0);
    MEM_H(0x1c, temp_v0) = int16_t(((arg1 & 0xFFFF) * MEM_W(0, D_8009297C)) >> 5);
    MEM_H(0x24, temp_v0) |= 2;
    MEM_H(0x1e, temp_v0) = int16_t(((arg2 & 0xFFFF) * MEM_W(0, D_8009297C)) >> 5);
}

extern "C" void func_80042B10(uint8_t* rdram, recomp_context* ctx) {
    int32_t var_v1 = S32(D_800D47B0);
    do {
        var_v1 += 0xC0;
        MEM_W(-0x80, var_v1) = 0;
        MEM_W(-0x88, var_v1) = 0;
        MEM_H(-0x84, var_v1) = 0;
        MEM_W(-0x7c, var_v1) = 0;
        MEM_H(-0x74, var_v1) = 0;
        MEM_H(-0x72, var_v1) = 0;
        MEM_H(-0x70, var_v1) = 0;
        MEM_W(-0x78, var_v1) = 0;
        MEM_H(-0x6e, var_v1) = 0;
        MEM_W(-0x90, var_v1) = 0;
        MEM_H(-0x6c, var_v1) = 0;
        MEM_W(-0x68, var_v1) = 0;
        MEM_W(-0x64, var_v1) = 0;
        MEM_W(-0x50, var_v1) = 0;
        MEM_W(-0x58, var_v1) = 0;
        MEM_H(-0x54, var_v1) = 0;
        MEM_W(-0x4c, var_v1) = 0;
        MEM_H(-0x44, var_v1) = 0;
        MEM_H(-0x42, var_v1) = 0;
        MEM_H(-0x40, var_v1) = 0;
        MEM_W(-0x48, var_v1) = 0;
        MEM_H(-0x3e, var_v1) = 0;
        MEM_W(-0x60, var_v1) = 0;
        MEM_H(-0x3c, var_v1) = 0;
        MEM_W(-0x38, var_v1) = 0;
        MEM_W(-0x34, var_v1) = 0;
        MEM_W(-0x20, var_v1) = 0;
        MEM_W(-0x28, var_v1) = 0;
        MEM_H(-0x24, var_v1) = 0;
        MEM_W(-0x1c, var_v1) = 0;
        MEM_H(-0x14, var_v1) = 0;
        MEM_H(-0x12, var_v1) = 0;
        MEM_H(-0x10, var_v1) = 0;
        MEM_W(-0x18, var_v1) = 0;
        MEM_H(-0xe, var_v1) = 0;
        MEM_W(-0x30, var_v1) = 0;
        MEM_H(-0xc, var_v1) = 0;
        MEM_W(-8, var_v1) = 0;
        MEM_W(-4, var_v1) = 0;
        MEM_W(-0xb0, var_v1) = 0;
        MEM_W(-0xb8, var_v1) = 0;
        MEM_H(-0xb4, var_v1) = 0;
        MEM_W(-0xac, var_v1) = 0;
        MEM_H(-0xa4, var_v1) = 0;
        MEM_H(-0xa2, var_v1) = 0;
        MEM_H(-0xa0, var_v1) = 0;
        MEM_W(-0xa8, var_v1) = 0;
        MEM_H(-0x9e, var_v1) = 0;
        MEM_W(-0xc0, var_v1) = 0;
        MEM_H(-0x9c, var_v1) = 0;
        MEM_W(-0x98, var_v1) = 0;
        MEM_W(-0x94, var_v1) = 0;
    } while (var_v1 != S32(D_800D4B70));
}

extern "C" void func_80042C00(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x30);
    int32_t var_v0 = arg2 & 0x1FFF;
    int32_t var_v1 = (MEM_W(8, arg0) & 0x1FFF) + 0x100000;
    const int32_t sp20 = var_v0;
    int32_t var_a3 = 0;
    if (arg1 > 0) {
        do {
            var_a3 += 2;
            MEM_H(0, var_v0) = MEM_HU(0, var_v1);
            const int32_t temp_t9 = MEM_HU(0, var_v1);
            var_v0 += 4;
            var_v1 += 2;
            MEM_H(-2, var_v0) = temp_t9;
        } while (var_a3 < arg1);
    }
    frame.call(osWritebackDCache_recomp, sp20, arg1 * 2);
}

extern "C" void func_80042C74(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(0, S32(D_800928B8) + (MEM_W(0, D_800928B4) ^ 1) * 4) = 0;
}

extern "C" void func_80042CA0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x38);
    int32_t sp30 = 0, sp28 = 0, temp_a3 = 0, temp_t1 = 0, temp_v1 = 0, var_t2 = 0, var_v0 = 0, temp_a0 = 0, temp_t5 = 0;
    temp_t5 = arg0 * 0x30 + S32(D_800D47B0);
    temp_v1 = (((MEM_W(0x28, temp_t5) + 0x1F) & ~0x1F) >> 4) * 9;
    var_t2 = 0x798;
    if (temp_v1 < arg1 + 0x798) {
        var_t2 = temp_v1 - arg1;
        if (MEM_W(0x2c, temp_t5) & 1) {
            if (var_t2 < arg2) {
                var_t2 = arg2;
            }
            if (var_t2 != 0) {
                goto block_7;
            }
        } else {
            var_t2 = arg2;
            if (arg2 != 0) {
                goto block_7;
            }
        }
    } else {
block_7:;
        var_v0 = MEM_W(0, S32(D_800D5890) + MEM_W(0, D_800D588C) * 4);
        ++MEM_W(0, D_800D588C);
        if (var_v0 < 0) {
            sp30 = var_t2;
            sp28 = temp_t5;
            frame.call(func_8006F63C, D_8009D5D0);
            var_v0 = 0;
        }
        temp_t1 = var_v0 * 4;
        MEM_W(0, S32(D_800D5A58) + temp_t1) = 0;
        if (var_t2 < 0x3E8) {
            var_t2 = 0x3E8;
        }
        MEM_W(0, S32(D_800D5AD8) + temp_t1) = var_t2;
        temp_a3 = MEM_W(0x14, temp_t5) + arg1;
        MEM_W(0, S32(D_800D59D8) + temp_t1) = temp_a3;
        MEM_W(0, S32(D_800D59B0) + (arg0 >> 1) * 4) = var_v0;
        temp_a0 = MEM_W(0, D_800928B0) * 0x18 + S32(D_800D4B78);
        ++MEM_W(0, D_800928B0);
        frame.call(osPiStartDma_recomp, temp_a0, 1, 0, temp_a3, var_v0 * 0x798 + S32(D_803E0000), var_t2, D_800D4EA0);
        MEM_W(0, D_800928B0) &= 0x1F;
        ++MEM_W(0, D_800DE618);
        if (MEM_W(0, D_800D588C) >= 0x20) {
            MEM_W(0, D_800D588C) = 0;
        }
    }
}

extern "C" void func_80042E9C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_t0 = (arg0 >> 1) * 4 + S32(D_800D59B0);
    const int32_t temp_v1_2 = MEM_W(0, temp_t0);
    const int32_t temp_v0 = temp_v1_2 * 4;
    uint32_t temp_t1 = U32(MEM_W(0, S32(D_800D59D8) + temp_v0));
    uint32_t temp_a3 = MEM_W(0, S32(D_800D47C4) + arg0 * 0x30) + arg1;
    if (temp_a3 >= temp_t1 && MEM_W(0, S32(D_800D5AD8) + temp_v0) + temp_t1 >= arg2 + temp_a3) {
        MEM_B(0, S32(D_800D5910) + temp_v1_2) = 1;
        ctx->r2 = S32(S32(temp_a3 - temp_t1 + temp_v1_2 * 0x798) + S32(D_803E0000));
        return;
    }
    const int32_t sp18 = temp_t0;
    frame.call(func_80042CA0, arg0, arg1, arg2);
    const int32_t temp_v1 = MEM_W(0, temp_t0);
    MEM_B(0, S32(D_800D5910) + temp_v1) = 1;
    ctx->r2 = S32(temp_v1 * 0x798 + S32(D_803E0000));
}

extern "C" void func_8004385C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t temp_v0 = MEM_W(0, D_800928B4) * 0x4560 + MEM_W(0, S32(D_800928B8) + MEM_W(0, D_800928B4) * 4) * 0x1BC + S32(D_800D5B58);
    MEM_H(0, temp_v0) = int16_t(arg1);
    MEM_H(2, temp_v0) = int16_t(arg0);
}

extern "C" void func_800438D4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t temp_v0 = MEM_W(0, D_800928B4) * 0x4560 + MEM_W(0, S32(D_800928B8) + MEM_W(0, D_800928B4) * 4) * 0x1BC + S32(D_800D5B58);
    const int32_t temp_v1 = temp_v0 + arg0 * 0x1C;
    MEM_W(0x18, temp_v1) = arg3;
    const int32_t temp_t0 = arg0 * 6 * 0x10 + S32(D_800D47B0);
    MEM_W(4, temp_v1) = arg4;
    MEM_H(0x1c, temp_v1) = MEM_HU(0x1c, temp_t0);
    MEM_H(0x1e, temp_v1) = MEM_HU(0x1e, temp_t0);
    MEM_W(0x10, temp_v1) = arg1;
    MEM_W(0xc, temp_v1) = arg2;
    MEM_W(8, temp_v1) = MEM_W(0x10, temp_t0);
    MEM_W(0x14, temp_v1) = MEM_W(0, temp_t0);
    MEM_H(0x128, temp_v0 + arg0 * 0x10) = 0;
}

extern "C" void func_800439B0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t temp_v1 = MEM_W(0, D_800928B4) * 0x4560 + MEM_W(0, S32(D_800928B8) + MEM_W(0, D_800928B4) * 4) * 0x1BC + S32(D_800D5B58) + arg0 * 0x10;
    MEM_W(0x120, temp_v1) = arg1;
    MEM_W(0x11c, temp_v1) = arg2;
}
