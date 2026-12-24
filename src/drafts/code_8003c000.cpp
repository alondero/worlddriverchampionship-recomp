#include "drafts.h"

extern "C" void func_8003C7A0(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x40);
    arg0 = 0;
    frame.call(osCreateMesgQueue_recomp, S32(frame.local(0x28)), S32(frame.local(0x24)), 1);
    frame.call(wdc_set_event, 0xC, S32(frame.local(0x28)), 0);
loop_1:;
    frame.call(osRecvMesg_recomp, S32(frame.local(0x28)), S32(frame.local(0x20)), 1);
    MEM_W(0, frame.local(0x1C)) = frame.call(func_80074C30);
    if (MEM_W(0, frame.local(0x1C)) != 0) {
        frame.call(func_8003C81C, MEM_W(0, frame.local(0x1C)));
    }
    goto loop_1;
}

extern "C" void func_8003C81C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t sp24 = 0, var_s0 = 0;
    if (arg0 != 0) {
        sp24 = arg0 + 0x20;
    } else {
        sp24 = 0;
    }
    if (arg0 != 0) {
        if (MEM_W(0, D_80092490) != 0) {
            var_s0 = MEM_W(0, D_80092490);
        } else {
            var_s0 = S32(D_8009CF7C);
        }
        frame.call(func_8006F63C, D_8009CF60, MEM_W(0x14, arg0), var_s0);
    }
}

extern "C" void func_8003C8A8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0, D_80092490) = arg0;
    frame.call(func_8003C81C, 0);
}

extern "C" void func_8003C8E0(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    frame.call(osCreateThread_recomp, D_800C7820, 5, S32(0x8003c7a0), 0, S32(D_800C79D0) + 0x800, 0x32);
    frame.call(osStartThread_recomp, D_800C7820);
}

extern "C" void func_8003C940(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = S32(MEM_W(0, D_800924AC) - MEM_W(0, D_800924A8));
}

extern "C" void func_8003C95C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    MEM_W(0, D_800924A8) = ((arg0 * arg1 * arg2 + 0xF) & ~0xF) * arg3;
    ctx->r2 = S32(MEM_W(0, D_800924A0));
}

extern "C" void func_8003C9A4(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_800252D0);
    MEM_W(0, D_800924AC) = MEM_W(0, D_800924A4) - MEM_W(0, D_800924A0);
}

extern "C" void func_8003C9DC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t temp_t9 = MEM_W(0, D_800924AC) - ((arg0 + 0xF) & ~0xF);
    MEM_W(0, D_800924AC) = temp_t9;
    ctx->r2 = S32(MEM_W(0, D_800924A0) + temp_t9);
}

extern "C" void func_8003CA10(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0, D_800924A4) = S32(D_803DFFC0);
    const int32_t temp_v0 = frame.call(func_80003D84, D_803DFFC0);
    MEM_W(0, D_800924A4) = temp_v0;
    const int32_t temp_v0_2 = frame.call(func_80002194, temp_v0);
    const int32_t temp_at = temp_v0_2 - S32(D_800E3880) < 0x248000;
    MEM_W(0, D_800924A4) = temp_v0_2;
    MEM_W(0, D_800924A0) = S32(D_800E3880);
    if (temp_at != 0) {
        frame.call(func_8006F63C, D_8009CF80);
    }
    frame.call(func_800021E8);
}

extern "C" void func_8003CAB0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x20);
    if (MEM_W(0x34, arg0) != 0) {
        MEM_W(0, arg2) = MEM_W(0x38, arg0);
    }
    int32_t var_v0 = MEM_W(0, arg0);
    if (var_v0 == 4 || var_v0 == 5) {
        frame.call(LOOKUP_FUNC(MEM_W(0x24, arg1)), MEM_W(0x28, arg1), MEM_W(0xc, arg0));
        var_v0 = MEM_W(0, arg0);
    }
    if (var_v0 == 6) {
        frame.call(func_8003FC40, MEM_W(0xc, arg0), arg1);
        frame.call(func_8003F1BC, MEM_W(8, arg0), arg1);
        frame.call(func_8003F1BC, MEM_W(4, arg0), arg1);
    }
    const int32_t temp_v0 = MEM_W(0x24, arg0);
    const int32_t temp_v1 = MEM_W(0x34, arg0);
    MEM_W(0, arg0) = 0;
    MEM_W(0x1c, arg0) = 0;
    MEM_W(0x20, arg0) = 0;
    MEM_W(0x30, arg0) = temp_v0;
    MEM_W(0x2c, arg0) = temp_v0;
    if (temp_v1 != 0) {
        const int32_t temp_v0_2 = frame.call(LOOKUP_FUNC(temp_v1), 0, 0, 0);
        MEM_W(0x38, arg0) = temp_v0_2;
        MEM_W(0x30, arg1) = temp_v0_2;
    }
}

extern "C" void func_8003CB84(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_v0 = frame.call(LOOKUP_FUNC(MEM_W(0x20, arg0)), MEM_W(0x28, arg0), 1, 0x3C);
    const int32_t temp_a3 = temp_v0;
    if (temp_v0 == 0) {
        ctx->r2 = temp_v0;
        return;
    }
    int32_t sp24 = temp_a3;
    const int32_t temp_v0_2 = frame.call(LOOKUP_FUNC(MEM_W(0x20, arg0)), MEM_W(0x28, arg0), 1, arg2, temp_a3);
    MEM_W(0x24, temp_a3) = temp_v0_2;
    if (temp_v0_2 == 0) {
        frame.call(LOOKUP_FUNC(MEM_W(0x24, arg0)), MEM_W(0x28, arg0), temp_a3);
        ctx->r2 = 0;
        return;
    }
    MEM_W(0x28, temp_a3) = MEM_W(0x24, temp_a3) + arg2;
    MEM_W(0, temp_a3) = 0;
    MEM_W(0x34, temp_a3) = arg1;
    sp24 = temp_a3;
    frame.call(func_8003CAB0, temp_a3, arg0, temp_a3 + 0x38);
    ctx->r2 = sp24;
}

extern "C" void func_8003CC4C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0xb8);
    int32_t temp_a0 = 0, temp_a2_2 = 0, temp_a3_4 = 0, temp_s0 = 0, temp_s1 = 0, temp_s1_2 = 0, temp_s1_6 = 0, temp_s6 = 0, temp_t5 = 0, temp_t5_2 = 0, temp_t6_5 = 0, temp_t7_2 = 0, temp_t7_5 = 0, temp_t7_6 = 0, temp_v0 = 0, temp_v0_13 = 0, temp_v0_15 = 0, temp_v0_19 = 0, temp_v0_20 = 0, temp_v0_21 = 0, temp_v0_22 = 0, temp_v0_23 = 0, temp_v0_2 = 0, temp_v0_5 = 0, temp_v0_6 = 0, var_a0 = 0, var_a0_2 = 0, var_a0_3 = 0, var_a1 = 0, var_s6 = 0, var_v0 = 0, var_v0_2 = 0, var_v1_5 = 0, temp_t5_3 = 0, temp_t6 = 0, temp_t6_2 = 0, temp_t6_3 = 0, temp_t6_4 = 0, temp_t6_6 = 0, temp_t6_7 = 0, temp_t6_8 = 0, temp_t6_9 = 0, temp_t7_3 = 0, temp_t7_4 = 0, temp_t8 = 0, temp_t8_2 = 0, temp_t8_4 = 0, temp_t8_6 = 0, temp_t8_7 = 0, temp_t8_8 = 0, temp_t8_9 = 0, temp_t9 = 0, temp_t9_2 = 0, temp_t9_3 = 0, temp_t9_4 = 0, var_s2 = 0, temp_s1_4 = 0, temp_v0_11 = 0, temp_v0_14 = 0, temp_v0_16 = 0, temp_v0_18 = 0, temp_v0_3 = 0, temp_v0_7 = 0, temp_v0_17 = 0;
    uint32_t temp_a1 = 0, temp_a2 = 0, temp_a3 = 0, temp_a3_2 = 0, temp_a3_3 = 0, temp_a3_5 = 0, temp_s1_3 = 0, temp_s1_5 = 0, temp_s4 = 0, temp_t7 = 0, temp_t8_3 = 0, temp_t8_5 = 0, temp_v0_10 = 0, temp_v0_12 = 0, temp_v0_4 = 0, temp_v0_8 = 0, temp_v0_9 = 0, temp_v1 = 0, temp_v1_2 = 0, temp_v1_3 = 0, var_a3 = 0, var_a3_2 = 0, var_fp = 0, var_s0 = 0, var_s1 = 0, var_s1_2 = 0, var_s3 = 0, var_s4 = 0, var_t0 = 0, var_t0_2 = 0, var_v1 = 0, var_v1_2 = 0, var_v1_3 = 0, var_v1_4 = 0, var_v1_6 = 0, var_v1_7 = 0;
    var_s6 = arg2;
    var_fp = U32(MEM_W(0x30, arg0));
    temp_a3 = U32(MEM_W(0x2c, arg0));
    var_s2 = MEM_W(0, arg1);
    var_s3 = U32(MEM_W(4, arg1));
    var_s4 = U32(MEM_W(0x20, arg0));
    var_s0 = U32(MEM_W(0x1c, arg0));
    if (var_fp < temp_a3) {
        var_v1 = temp_a3 - var_fp - 1;
    } else {
        var_v1 = MEM_W(0x28, arg0) - var_fp;
    }
    var_t0 = var_v1;
loop_4:;
    temp_t7 = U32(MEM_W(0, arg0));
    switch (temp_t7) {
    case 0:
        if (var_s0 < 3U) {
loop_7:;
            if (var_s3 != 0) {
                var_s6 = 0;
                temp_v0_3 = MEM_BU(0, var_s2);
                var_s3 -= 1;
                var_s2 += 1;
                temp_t7_2 = temp_v0_3 << var_s0;
                var_s0 += 8;
                var_s4 |= temp_t7_2;
                if (var_s0 >= 3U) {
                    goto block_11;
                }
                goto loop_7;
            }
            MEM_W(0x20, arg0) = var_s4;
            MEM_W(0x1c, arg0) = var_s0;
            temp_t9 = MEM_W(0, arg1);
            MEM_W(0, arg1) = var_s2;
            MEM_W(8, arg1) += var_s2 - temp_t9;
            MEM_W(4, arg1) = var_s3;
            MEM_W(0x30, arg0) = var_fp;
            ctx->r2 = frame.call(func_800401B0, arg0, arg1, var_s6);
            return;
        }
block_11:;
        temp_v0_4 = var_s4 & 7;
        temp_v1 = temp_v0_4 >> 1;
        MEM_W(0x18, arg0) = S32(temp_v0_4 & 1);
        switch (temp_v1) {
        case 0:
            temp_s0 = var_s0 - 3;
            temp_v0_5 = temp_s0 & 7;
            var_s4 = var_s4 >> 3 >> temp_v0_5;
            var_s0 = temp_s0 - temp_v0_5;
            MEM_W(0, arg0) = 1U;
            goto loop_4;
        case 1:
            MEM_W(0, frame.local(0x9C)) = var_t0;
            frame.call(func_8003EFC8, S32(frame.local(0x98)), S32(frame.local(0x94)), S32(frame.local(0x90)), S32(frame.local(0x8C)));
            temp_v0_6 = frame.call(func_8003F240, MEM_W(0, frame.local(0x98)), MEM_W(0, frame.local(0x94)), MEM_W(0, frame.local(0x90)), MEM_W(0, frame.local(0x8C)), arg1);
            var_t0 = U32(MEM_W(0, frame.local(0x9C)));
            MEM_W(0xc, arg0) = temp_v0_6;
            if (temp_v0_6 == 0) {
                MEM_W(0x20, arg0) = var_s4;
                MEM_W(0x1c, arg0) = var_s0;
                temp_t7_3 = MEM_W(0, arg1);
                MEM_W(0, arg1) = var_s2;
                MEM_W(8, arg1) += var_s2 - temp_t7_3;
                MEM_W(4, arg1) = var_s3;
                MEM_W(0x30, arg0) = var_fp;
                ctx->r2 = frame.call(func_800401B0, arg0, arg1, -4);
                return;
            }
            MEM_W(4, arg0) = 0U;
            MEM_W(8, arg0) = 0U;
            var_s4 = var_s4 >> 3;
            var_s0 -= 3;
            MEM_W(0, arg0) = 6U;
            goto loop_4;
        case 2:
            var_s4 = var_s4 >> 3;
            var_s0 -= 3;
            MEM_W(0, arg0) = 3U;
            goto loop_4;
        case 3:
            MEM_W(0, arg0) = 9U;
            MEM_W(0x18, arg1) = S32(D_8009CFB0);
            MEM_W(0x1c, arg0) = var_s0 - 3;
            MEM_W(0x20, arg0) = var_s4 >> 3;
            temp_t9_2 = MEM_W(0, arg1);
            MEM_W(0, arg1) = var_s2;
            MEM_W(8, arg1) += var_s2 - temp_t9_2;
            MEM_W(4, arg1) = var_s3;
            MEM_W(0x30, arg0) = var_fp;
            ctx->r2 = frame.call(func_800401B0, arg0, arg1, -3);
            return;
        }
        break;
    case 1:
        if (var_s0 < 0x20U) {
loop_23:;
            if (var_s3 != 0) {
                var_s6 = 0;
                temp_v0_7 = MEM_BU(0, var_s2);
                var_s3 -= 1;
                var_s2 += 1;
                temp_t5 = temp_v0_7 << var_s0;
                var_s0 += 8;
                var_s4 |= temp_t5;
                if (var_s0 >= 0x20U) {
                    goto block_27;
                }
                goto loop_23;
            }
            MEM_W(0x20, arg0) = var_s4;
            MEM_W(0x1c, arg0) = var_s0;
            temp_t9_3 = MEM_W(0, arg1);
            MEM_W(0, arg1) = var_s2;
            MEM_W(8, arg1) += var_s2 - temp_t9_3;
            MEM_W(4, arg1) = var_s3;
            MEM_W(0x30, arg0) = var_fp;
            ctx->r2 = frame.call(func_800401B0, arg0, arg1, var_s6);
            return;
        }
block_27:;
        temp_v0_8 = var_s4 & 0xFFFF;
        if (temp_v0_8 != ((~var_s4 >> 0x10) & 0xFFFF)) {
            MEM_W(0, arg0) = 9U;
            MEM_W(0x18, arg1) = S32(D_8009CFC4);
            MEM_W(0x1c, arg0) = var_s0;
            MEM_W(0x20, arg0) = var_s4;
            temp_t7_4 = MEM_W(0, arg1);
            MEM_W(0, arg1) = var_s2;
            MEM_W(8, arg1) += var_s2 - temp_t7_4;
            MEM_W(4, arg1) = var_s3;
            MEM_W(0x30, arg0) = var_fp;
            ctx->r2 = frame.call(func_800401B0, arg0, arg1, -3);
            return;
        }
        MEM_W(4, arg0) = temp_v0_8;
        var_s0 = 0;
        var_s4 = 0;
        if (temp_v0_8 != 0) {
            MEM_W(0, arg0) = 2U;
        } else {
            var_v1_2 = 0;
            if (MEM_W(0x18, arg0) != 0) {
                var_v1_2 = 7;
            }
            MEM_W(0, arg0) = var_v1_2;
        }
        goto loop_4;
    case 2:
        if (var_s3 == 0) {
            MEM_W(0x20, arg0) = var_s4;
            MEM_W(0x1c, arg0) = var_s0;
            temp_t8 = MEM_W(0, arg1);
            MEM_W(0, arg1) = var_s2;
            MEM_W(8, arg1) += var_s2 - temp_t8;
            MEM_W(4, arg1) = var_s3;
            MEM_W(0x30, arg0) = var_fp;
            ctx->r2 = frame.call(func_800401B0, arg0, arg1, var_s6);
            return;
        }
        if (var_t0 == 0) {
            temp_a0 = MEM_W(0x28, arg0);
            if (S32(var_fp) == temp_a0) {
                temp_v0_9 = U32(MEM_W(0x24, arg0));
                temp_a3_2 = U32(MEM_W(0x2c, arg0));
                if (temp_v0_9 != temp_a3_2) {
                    var_fp = temp_v0_9;
                    if (temp_v0_9 < temp_a3_2) {
                        var_v1_3 = temp_a3_2 - temp_v0_9 - 1;
                    } else {
                        var_v1_3 = temp_a0 - var_fp;
                    }
                    var_t0 = var_v1_3;
                }
            }
            if (var_t0 == 0) {
                MEM_W(0x30, arg0) = var_fp;
                temp_s6 = frame.call(func_800401B0, arg0, arg1, var_s6);
                var_fp = U32(MEM_W(0x30, arg0));
                temp_a3_3 = U32(MEM_W(0x2c, arg0));
                if (var_fp < temp_a3_3) {
                    var_v1_4 = temp_a3_3 - var_fp - 1;
                    var_a0 = MEM_W(0x28, arg0);
                } else {
                    var_a0 = MEM_W(0x28, arg0);
                    var_v1_4 = var_a0 - var_fp;
                }
                var_t0 = var_v1_4;
                if (S32(var_fp) == var_a0) {
                    temp_v0_10 = U32(MEM_W(0x24, arg0));
                    if (temp_v0_10 != temp_a3_3) {
                        var_fp = temp_v0_10;
                        if (temp_v0_10 < temp_a3_3) {
                            var_v1_4 = temp_a3_3 - temp_v0_10 - 1;
                        } else {
                            var_v1_4 = var_a0 - var_fp;
                        }
                        var_t0 = var_v1_4;
                    }
                }
                if (var_v1_4 == 0) {
                    MEM_W(0x20, arg0) = var_s4;
                    MEM_W(0x1c, arg0) = var_s0;
                    temp_t8_2 = MEM_W(0, arg1);
                    MEM_W(0, arg1) = var_s2;
                    MEM_W(8, arg1) += var_s2 - temp_t8_2;
                    MEM_W(4, arg1) = var_s3;
                    MEM_W(0x30, arg0) = var_fp;
                    ctx->r2 = frame.call(func_800401B0, arg0, arg1, temp_s6);
                    return;
                }
                goto block_55;
            }
            goto block_55;
        }
block_55:;
        var_s1 = U32(MEM_W(4, arg0));
        var_s6 = 0;
        if (var_s3 < var_s1) {
            var_s1 = var_s3;
        }
        if (var_t0 < var_s1) {
            var_s1 = var_t0;
        }
        MEM_W(0, frame.local(0x9C)) = var_t0;
        frame.call(func_80019EC4, S32(var_fp), var_s2, S32(var_s1));
        temp_t8_3 = U32(MEM_W(4, arg0)) - var_s1;
        var_s2 += var_s1;
        var_s3 -= var_s1;
        var_fp += var_s1;
        MEM_W(4, arg0) = temp_t8_3;
        var_t0 -= var_s1;
        if (temp_t8_3 == 0) {
            if (MEM_W(0x18, arg0) != 0) {
                MEM_W(0, arg0) = 7U;
            } else {
                MEM_W(0, arg0) = 0U;
            }
        }
        goto loop_4;
    case 3:
        if (var_s0 < 0xEU) {
loop_64:;
            if (var_s3 != 0) {
                var_s6 = 0;
                temp_v0_11 = MEM_BU(0, var_s2);
                var_s3 -= 1;
                var_s2 += 1;
                temp_t5_2 = temp_v0_11 << var_s0;
                var_s0 += 8;
                var_s4 |= temp_t5_2;
                if (var_s0 >= 0xEU) {
                    goto block_68;
                }
                goto loop_64;
            }
            MEM_W(0x20, arg0) = var_s4;
            MEM_W(0x1c, arg0) = var_s0;
            temp_t8_4 = MEM_W(0, arg1);
            MEM_W(0, arg1) = var_s2;
            MEM_W(8, arg1) += var_s2 - temp_t8_4;
            MEM_W(4, arg1) = var_s3;
            MEM_W(0x30, arg0) = var_fp;
            ctx->r2 = frame.call(func_800401B0, arg0, arg1, var_s6);
            return;
        }
block_68:;
        temp_v0_12 = var_s4 & 0x3FFF;
        temp_v1_2 = temp_v0_12 & 0x1F;
        MEM_W(4, arg0) = temp_v0_12;
        if (temp_v1_2 >= 0x1EU || (temp_t8_5 = (temp_v0_12 >> 5) & 0x1F, temp_t8_5 < 0x1EU == 0)) {
            MEM_W(0, arg0) = 9U;
            MEM_W(0x18, arg1) = S32(D_8009CFE4);
            MEM_W(0x1c, arg0) = var_s0;
            MEM_W(0x20, arg0) = var_s4;
            temp_t5_3 = MEM_W(0, arg1);
            MEM_W(0, arg1) = var_s2;
            MEM_W(8, arg1) += var_s2 - temp_t5_3;
            MEM_W(4, arg1) = var_s3;
            MEM_W(0x30, arg0) = var_fp;
            ctx->r2 = frame.call(func_800401B0, arg0, arg1, -3);
            return;
        }
        var_s1_2 = temp_v1_2 + temp_t8_5 + 0x102;
        if (var_s1_2 < 0x13U) {
            var_s1_2 = 0x13;
        }
        temp_v0_13 = frame.call(LOOKUP_FUNC(MEM_W(0x20, arg1)), MEM_W(0x28, arg1), var_s1_2, 4);
        MEM_W(0xc, arg0) = temp_v0_13;
        if (temp_v0_13 == 0) {
            MEM_W(0x20, arg0) = var_s4;
            MEM_W(0x1c, arg0) = var_s0;
            temp_t6 = MEM_W(0, arg1);
            MEM_W(0, arg1) = var_s2;
            MEM_W(8, arg1) += var_s2 - temp_t6;
            MEM_W(4, arg1) = var_s3;
            MEM_W(0x30, arg0) = var_fp;
            ctx->r2 = frame.call(func_800401B0, arg0, arg1, -4);
            return;
        }
        var_s4 = var_s4 >> 0xE;
        var_s0 -= 0xE;
        MEM_W(8, arg0) = 0U;
        MEM_W(0, arg0) = 4U;
    case 4:
        var_a3 = U32(MEM_W(8, arg0));
        if (var_a3 < (U32(MEM_W(4, arg0)) >> 0xA) + 4) {
loop_77:;
            if (var_s0 < 3U) {
loop_78:;
                if (var_s3 != 0) {
                    var_s6 = 0;
                    temp_v0_14 = MEM_BU(0, var_s2);
                    var_s3 -= 1;
                    var_s2 += 1;
                    temp_t7_5 = temp_v0_14 << var_s0;
                    var_s0 += 8;
                    var_s4 |= temp_t7_5;
                    if (var_s0 >= 3U) {
                        goto block_82;
                    }
                    goto loop_78;
                }
                MEM_W(0x20, arg0) = var_s4;
                MEM_W(0x1c, arg0) = var_s0;
                temp_t6_2 = MEM_W(0, arg1);
                MEM_W(0, arg1) = var_s2;
                MEM_W(8, arg1) += var_s2 - temp_t6_2;
                MEM_W(4, arg1) = var_s3;
                MEM_W(0x30, arg0) = var_fp;
                ctx->r2 = frame.call(func_800401B0, arg0, arg1, var_s6);
                return;
            }
block_82:;
            MEM_W(0, MEM_W(0xc, arg0) + MEM_W(0, S32(D_800924B0) + S32(var_a3 * 4)) * 4) = var_s4 & 7;
            var_a3 = U32(MEM_W(8, arg0)) + 1;
            MEM_W(8, arg0) = var_a3;
            var_s4 = var_s4 >> 3;
            var_s0 -= 3;
            if (var_a3 >= (U32(MEM_W(4, arg0)) >> 0xA) + 4) {
                goto block_83;
            }
            goto loop_77;
        }
block_83:;
        if (var_a3 < 0x13U) {
            do {
                MEM_W(0, MEM_W(0xc, arg0) + MEM_W(0, S32(D_800924B0) + S32(var_a3 * 4)) * 4) = 0;
                var_a3 = U32(MEM_W(8, arg0)) + 1;
                MEM_W(8, arg0) = var_a3;
            } while (var_a3 < 0x13U);
        }
        MEM_W(0x10, arg0) = 7U;
        temp_v0_15 = frame.call(func_8003ED90, MEM_W(0xc, arg0), arg0 + 0x10, arg0 + 0x14, arg1);
        temp_s1_2 = temp_v0_15;
        if (temp_v0_15 != 0) {
            if (temp_v0_15 == -3) {
                MEM_W(0, arg0) = 9U;
            }
            MEM_W(0x20, arg0) = var_s4;
            MEM_W(0x1c, arg0) = var_s0;
            temp_t6_3 = MEM_W(0, arg1);
            MEM_W(0, arg1) = var_s2;
            MEM_W(8, arg1) += var_s2 - temp_t6_3;
            MEM_W(4, arg1) = var_s3;
            MEM_W(0x30, arg0) = var_fp;
            ctx->r2 = frame.call(func_800401B0, arg0, arg1, temp_s1_2);
            return;
        }
        MEM_W(8, arg0) = 0U;
        MEM_W(0, arg0) = 5U;
    case 5:
        var_t0_2 = U32(MEM_W(4, arg0));
        var_a3_2 = U32(MEM_W(8, arg0));
        if (var_a3_2 < (var_t0_2 & 0x1F) + ((var_t0_2 >> 5) & 0x1F) + 0x102) {
loop_91:;
            temp_s1_3 = U32(MEM_W(0x10, arg0));
            if (var_s0 < temp_s1_3) {
loop_92:;
                if (var_s3 != 0) {
                    var_s6 = 0;
                    temp_v0_16 = MEM_BU(0, var_s2);
                    var_s3 -= 1;
                    var_s2 += 1;
                    temp_t7_6 = temp_v0_16 << var_s0;
                    var_s0 += 8;
                    var_s4 |= temp_t7_6;
                    if (var_s0 >= temp_s1_3) {
                        goto block_96;
                    }
                    goto loop_92;
                }
                MEM_W(0x20, arg0) = var_s4;
                MEM_W(0x1c, arg0) = var_s0;
                temp_t6_4 = MEM_W(0, arg1);
                MEM_W(0, arg1) = var_s2;
                MEM_W(8, arg1) += var_s2 - temp_t6_4;
                MEM_W(4, arg1) = var_s3;
                MEM_W(0x30, arg0) = var_fp;
                ctx->r2 = frame.call(func_800401B0, arg0, arg1, var_s6);
                return;
            }
block_96:;
            temp_v0_17 = (MEM_W(0, S32(D_80092720) + S32(temp_s1_3 * 4)) & var_s4) * 8 + MEM_W(0x14, arg0);
            temp_a1 = U32(MEM_W(4, temp_v0_17));
            temp_s1_4 = MEM_BU(1, temp_v0_17);
            if (temp_a1 < 0x10U) {
                var_s4 = var_s4 >> temp_s1_4;
                MEM_W(0, S32(MEM_W(0xc, arg0) + var_a3_2 * 4)) = temp_a1;
                var_s0 -= temp_s1_4;
                ++MEM_W(8, arg0);
                goto block_122;
            }
            var_v1_5 = temp_a1 - 0xE;
            if (temp_a1 == 0x12) {
                var_v1_5 = 7;
            }
            temp_a2 = temp_s1_4 + var_v1_5;
            if (temp_a1 == 0x12) {
                var_a0_2 = 0xB;
            } else {
                var_a0_2 = 3;
            }
            if (var_s0 < temp_a2) {
loop_104:;
                if (var_s3 != 0) {
                    var_s6 = 0;
                    temp_v0_18 = MEM_BU(0, var_s2);
                    var_s3 -= 1;
                    var_s2 += 1;
                    temp_t6_5 = temp_v0_18 << var_s0;
                    var_s0 += 8;
                    var_s4 |= temp_t6_5;
                    if (var_s0 >= temp_a2) {
                        goto block_108;
                    }
                    goto loop_104;
                }
                MEM_W(0x20, arg0) = var_s4;
                MEM_W(0x1c, arg0) = var_s0;
                temp_t8_6 = MEM_W(0, arg1);
                MEM_W(0, arg1) = var_s2;
                MEM_W(8, arg1) += var_s2 - temp_t8_6;
                MEM_W(4, arg1) = var_s3;
                MEM_W(0x30, arg0) = var_fp;
                ctx->r2 = frame.call(func_800401B0, arg0, arg1, var_s6);
                return;
            }
block_108:;
            temp_s4 = var_s4 >> temp_s1_4;
            var_a0_3 = var_a0_2 + (temp_s4 & MEM_W(0, S32(D_80092720) + var_v1_5 * 4));
            var_s0 = var_s0 - temp_s1_4 - var_v1_5;
            var_s4 = temp_s4 >> var_v1_5;
            var_v1_6 = var_a3_2;
            if ((var_t0_2 & 0x1F) + ((var_t0_2 >> 5) & 0x1F) + 0x102 < var_a3_2 + var_a0_3 || temp_a1 == 0x10 && var_a3_2 == 0) {
                MEM_W(0, arg0) = 9U;
                MEM_W(0x18, arg1) = S32(D_8009D008);
                MEM_W(0x1c, arg0) = var_s0;
                MEM_W(0x20, arg0) = var_s4;
                temp_t6_6 = MEM_W(0, arg1);
                MEM_W(0, arg1) = var_s2;
                MEM_W(8, arg1) += var_s2 - temp_t6_6;
                MEM_W(4, arg1) = var_s3;
                MEM_W(0x30, arg0) = var_fp;
                ctx->r2 = frame.call(func_800401B0, arg0, arg1, -3);
                return;
            }
            if (temp_a1 == 0x10) {
                var_a1 = MEM_W(-4, S32(MEM_W(0xc, arg0) + var_v1_6 * 4));
            } else {
                var_a1 = 0;
            }
            temp_a3_4 = -(var_a0_3 & 3);
            temp_a2_2 = temp_a3_4 + var_a0_3;
            if (temp_a3_4 != 0) {
                var_v0 = var_v1_6 * 4;
                do {
                    var_a0_3 -= 1;
                    ++var_v1_6;
                    MEM_W(0, MEM_W(0xc, arg0) + var_v0) = var_a1;
                    var_v0 += 4;
                } while (temp_a2_2 != var_a0_3);
                if (var_a0_3 != 0) {
                    goto block_119;
                }
            } else {
block_119:;
                var_v0_2 = var_v1_6 * 4;
                do {
                    var_a0_3 -= 4;
                    var_v1_6 += 4;
                    MEM_W(0, MEM_W(0xc, arg0) + var_v0_2) = var_a1;
                    temp_v0_19 = var_v0_2 + 4;
                    MEM_W(0, MEM_W(0xc, arg0) + temp_v0_19) = var_a1;
                    temp_v0_20 = temp_v0_19 + 4;
                    MEM_W(0, MEM_W(0xc, arg0) + temp_v0_20) = var_a1;
                    temp_v0_21 = temp_v0_20 + 4;
                    MEM_W(0, MEM_W(0xc, arg0) + temp_v0_21) = var_a1;
                    var_v0_2 = temp_v0_21 + 4;
                } while (var_a0_3 != 0);
            }
            MEM_W(8, arg0) = var_v1_6;
block_122:;
            var_t0_2 = U32(MEM_W(4, arg0));
            var_a3_2 = U32(MEM_W(8, arg0));
            if (var_a3_2 >= (var_t0_2 & 0x1F) + ((var_t0_2 >> 5) & 0x1F) + 0x102) {
                goto block_123;
            }
            goto loop_91;
        }
block_123:;
        frame.call(func_8003F1BC, MEM_W(0x14, arg0), arg1);
        MEM_W(0x14, arg0) = 0;
        MEM_W(0, frame.local(0x78)) = 9;
        MEM_W(0, frame.local(0x74)) = 6;
        temp_s1_5 = U32(MEM_W(4, arg0));
        temp_v0_22 = frame.call(func_8003EE30, (temp_s1_5 & 0x1F) + 0x101, ((temp_s1_5 >> 5) & 0x1F) + 1, MEM_W(0xc, arg0), S32(frame.local(0x78)), S32(frame.local(0x74)), S32(frame.local(0x70)), S32(frame.local(0x6C)), arg1);
        temp_s1 = temp_v0_22;
        if (temp_v0_22 != 0) {
            if (temp_v0_22 == -3) {
                MEM_W(0, arg0) = 9U;
            }
            MEM_W(0x20, arg0) = var_s4;
            MEM_W(0x1c, arg0) = var_s0;
            temp_t6_7 = MEM_W(0, arg1);
            MEM_W(0, arg1) = var_s2;
            MEM_W(8, arg1) += var_s2 - temp_t6_7;
            MEM_W(4, arg1) = var_s3;
            MEM_W(0x30, arg0) = var_fp;
            ctx->r2 = frame.call(func_800401B0, arg0, arg1, temp_s1);
            return;
        }
        temp_v0_23 = frame.call(func_8003F240, MEM_W(0, frame.local(0x78)), MEM_W(0, frame.local(0x74)), MEM_W(0, frame.local(0x70)), MEM_W(0, frame.local(0x6C)), arg1);
        temp_s1_6 = temp_v0_23;
        if (temp_v0_23 == 0) {
            frame.call(func_8003F1BC, MEM_W(0, frame.local(0x6C)), arg1);
            frame.call(func_8003F1BC, MEM_W(0, frame.local(0x70)), arg1);
            MEM_W(0x20, arg0) = var_s4;
            MEM_W(0x1c, arg0) = var_s0;
            temp_t6_8 = MEM_W(0, arg1);
            MEM_W(0, arg1) = var_s2;
            MEM_W(8, arg1) += var_s2 - temp_t6_8;
            MEM_W(4, arg1) = var_s3;
            MEM_W(0x30, arg0) = var_fp;
            ctx->r2 = frame.call(func_800401B0, arg0, arg1, -4);
            return;
        }
        frame.call(LOOKUP_FUNC(MEM_W(0x24, arg1)), MEM_W(0x28, arg1), MEM_W(0xc, arg0));
        MEM_W(0xc, arg0) = temp_s1_6;
        MEM_W(4, arg0) = U32(MEM_W(0, frame.local(0x70)));
        MEM_W(8, arg0) = U32(MEM_W(0, frame.local(0x6C)));
        MEM_W(0, arg0) = 6U;
    case 6:
        MEM_W(0x20, arg0) = var_s4;
        MEM_W(0x1c, arg0) = var_s0;
        temp_t9_4 = MEM_W(0, arg1);
        MEM_W(0, arg1) = var_s2;
        MEM_W(8, arg1) += var_s2 - temp_t9_4;
        MEM_W(4, arg1) = var_s3;
        MEM_W(0x30, arg0) = var_fp;
        temp_v0_2 = frame.call(func_8003F2B4, arg0, arg1, var_s6);
        var_s6 = 0;
        if (temp_v0_2 != 1) {
            ctx->r2 = frame.call(func_800401B0, arg0, arg1, temp_v0_2);
            return;
        }
        frame.call(func_8003FC40, MEM_W(0xc, arg0), arg1);
        frame.call(func_8003F1BC, S32(U32(MEM_W(8, arg0))), arg1);
        frame.call(func_8003F1BC, S32(U32(MEM_W(4, arg0))), arg1);
        var_fp = U32(MEM_W(0x30, arg0));
        temp_a3_5 = U32(MEM_W(0x2c, arg0));
        var_s2 = MEM_W(0, arg1);
        var_s3 = U32(MEM_W(4, arg1));
        var_s4 = U32(MEM_W(0x20, arg0));
        var_s0 = U32(MEM_W(0x1c, arg0));
        if (var_fp < temp_a3_5) {
            var_v1_7 = temp_a3_5 - var_fp - 1;
        } else {
            var_v1_7 = MEM_W(0x28, arg0) - var_fp;
        }
        var_t0 = var_v1_7;
        if (MEM_W(0x18, arg0) == 0) {
            MEM_W(0, arg0) = 0U;
            goto loop_4;
        }
        if (var_s0 >= 8U) {
            var_s0 -= 8;
            ++var_s3;
            var_s2 -= 1;
        }
        MEM_W(0, arg0) = 7U;
    case 7:
        MEM_W(0x30, arg0) = var_fp;
        temp_v0 = frame.call(func_800401B0, arg0, arg1, var_s6);
        temp_v1_3 = U32(MEM_W(0x30, arg0));
        var_fp = temp_v1_3;
        if (temp_v1_3 != U32(MEM_W(0x2c, arg0))) {
            MEM_W(0x20, arg0) = var_s4;
            MEM_W(0x1c, arg0) = var_s0;
            temp_t6_9 = MEM_W(0, arg1);
            MEM_W(0, arg1) = var_s2;
            MEM_W(8, arg1) += var_s2 - temp_t6_9;
            MEM_W(4, arg1) = var_s3;
            MEM_W(0x30, arg0) = temp_v1_3;
            ctx->r2 = frame.call(func_800401B0, arg0, arg1, temp_v0);
            return;
        }
        MEM_W(0, arg0) = 8U;
    case 8:
        MEM_W(0x20, arg0) = var_s4;
        MEM_W(0x1c, arg0) = var_s0;
        temp_t8_7 = MEM_W(0, arg1);
        MEM_W(0, arg1) = var_s2;
        MEM_W(8, arg1) += var_s2 - temp_t8_7;
        MEM_W(4, arg1) = var_s3;
        MEM_W(0x30, arg0) = var_fp;
        ctx->r2 = frame.call(func_800401B0, arg0, arg1, 1);
        return;
    case 9:
        MEM_W(0x20, arg0) = var_s4;
        MEM_W(0x1c, arg0) = var_s0;
        temp_t8_8 = MEM_W(0, arg1);
        MEM_W(0, arg1) = var_s2;
        MEM_W(8, arg1) += var_s2 - temp_t8_8;
        MEM_W(4, arg1) = var_s3;
        MEM_W(0x30, arg0) = var_fp;
        ctx->r2 = frame.call(func_800401B0, arg0, arg1, -3);
        return;
    default:
        MEM_W(0x20, arg0) = var_s4;
        MEM_W(0x1c, arg0) = var_s0;
        temp_t8_9 = MEM_W(0, arg1);
        MEM_W(0, arg1) = var_s2;
        MEM_W(8, arg1) += var_s2 - temp_t8_9;
        MEM_W(4, arg1) = var_s3;
        MEM_W(0x30, arg0) = var_fp;
        ctx->r2 = frame.call(func_800401B0, arg0, arg1, -2);
        return;
    }
}

extern "C" void func_8003DBD8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8003CAB0, arg0, arg1, arg2);
    frame.call(LOOKUP_FUNC(MEM_W(0x24, arg1)), MEM_W(0x28, arg1), MEM_W(0x24, arg0));
    frame.call(LOOKUP_FUNC(MEM_W(0x24, arg1)), MEM_W(0x28, arg1), arg0);
}

extern "C" void func_8003DC40(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80019EC4, MEM_W(0x24, arg0), arg1, arg2);
    const int32_t temp_v0 = MEM_W(0x24, arg0) + arg2;
    MEM_W(0x30, arg0) = temp_v0;
    MEM_W(0x2c, arg0) = temp_v0;
}

extern "C" void func_8003DC90(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_v0 = 0;
    if (arg0 == 0 || (temp_v0 = MEM_W(0x1c, arg0), temp_v0 == 0)) {
        return;
    }
    MEM_W(0x14, arg0) = 0;
    MEM_W(8, arg0) = 0;
    MEM_W(0x18, arg0) = 0;
    if (MEM_W(0xc, temp_v0) != 0) {
        MEM_W(0, temp_v0) = 7;
    } else {
        MEM_W(0, temp_v0) = 0;
    }
    frame.call(func_8003CAB0, MEM_W(0x14, MEM_W(0x1c, arg0)), arg0, S32(frame.local(0x1C)));
}

extern "C" void func_8003DD04(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_v0 = 0, var_a1 = 0;
    if (arg0 == 0 || (var_a1 = MEM_W(0x1c, arg0), var_a1 == 0) || (var_v0 = MEM_W(0x24, arg0), var_v0 == 0)) {
        return;
    }
    const int32_t temp_a0 = MEM_W(0x14, var_a1);
    if (temp_a0 != 0) {
        frame.call(func_8003DBD8, temp_a0, arg0, S32(frame.local(0x24)));
        var_a1 = MEM_W(0x1c, arg0);
        var_v0 = MEM_W(0x24, arg0);
    }
    frame.call(LOOKUP_FUNC(var_v0), MEM_W(0x28, arg0), var_a1);
    MEM_W(0x1c, arg0) = 0;
}

extern "C" void func_8003DD88(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x20);
    if (arg2 == 0 || MEM_BU(0, arg2) != MEM_BU(0, D_8009D050) || arg3 != 0x38) {
        ctx->r2 = -6;
        return;
    }
    if (arg0 == 0) {
        ctx->r2 = -2;
        return;
    }
    MEM_W(0x18, arg0) = 0;
    if (MEM_W(0x20, arg0) == 0) {
        if (MEM_W(0, D_800C81D0) != 0) {
            MEM_W(0, S32(D_800C81D8)) = MEM_W(0, D_800C81D0);
            MEM_W(4, S32(D_800C81D8)) = MEM_W(0, D_800C81D4);
        } else {
            frame.call(osViBlack_recomp, 1);
            MEM_W(0, D_8007D770) = 2;
        }
        MEM_W(0x28, arg0) = S32(D_800C81D8);
        MEM_W(0x20, arg0) = S32(0x80040540);
    }
    if (MEM_W(0x24, arg0) == 0) {
        MEM_W(0x24, arg0) = S32(0x800405a4);
    }
    const int32_t temp_v0 = frame.call(LOOKUP_FUNC(MEM_W(0x20, arg0)), MEM_W(0x28, arg0), 1, 0x18);
    int32_t var_v1 = arg1;
    MEM_W(0x1c, arg0) = temp_v0;
    if (temp_v0 == 0) {
        ctx->r2 = -4;
        return;
    }
    MEM_W(0x14, MEM_W(0x1c, arg0)) = 0;
    MEM_W(0xc, MEM_W(0x1c, arg0)) = 0;
    if (var_v1 < 0) {
        var_v1 = -var_v1;
        MEM_W(0xc, MEM_W(0x1c, arg0)) = 1;
    }
    if (var_v1 < 8 || var_v1 >= 0x10) {
        frame.call(func_8003DD04, arg0);
        ctx->r2 = -2;
        return;
    }
    MEM_W(0x10, MEM_W(0x1c, arg0)) = var_v1;
    const int32_t temp_v0_2 = frame.call(func_8003CB84, arg0, 0, 1 << var_v1);
    MEM_W(0x14, MEM_W(0x1c, arg0)) = temp_v0_2;
    if (temp_v0_2 == 0) {
        frame.call(func_8003DD04, arg0);
        ctx->r2 = -4;
        return;
    }
    frame.call(func_8003DC90, arg0);
    ctx->r2 = 0;
}

extern "C" void func_8003DF18(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = frame.call(func_8003DD88, arg0, 0xF, arg1, arg2);
}

extern "C" void func_8003DF44(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x30);
    int32_t temp_t4 = 0, temp_v0_3 = 0, temp_v1 = 0, temp_v1_10 = 0, temp_v1_2 = 0, temp_v1_3 = 0, temp_v1_4 = 0, temp_v1_5 = 0, temp_v1_6 = 0, temp_v1_7 = 0, temp_v1_8 = 0, temp_v1_9 = 0, var_s2 = 0, temp_v0_2 = 0, temp_a0 = 0, temp_v0 = 0, temp_s1 = 0, temp_s1_10 = 0, temp_s1_11 = 0, temp_s1_12 = 0, temp_s1_2 = 0, temp_s1_3 = 0, temp_s1_4 = 0, temp_s1_5 = 0, temp_s1_6 = 0, temp_s1_7 = 0, temp_s1_8 = 0, temp_s1_9 = 0, var_s1 = 0;
    uint32_t temp_t7 = 0;
    if (arg0 == 0 || (var_s1 = MEM_W(0x1c, arg0), var_s1 == 0) || MEM_W(0, arg0) == 0 || (var_s2 = -5, arg1 < 0)) {
        ctx->r2 = -2;
        return;
    }
loop_6:;
    temp_t7 = U32(MEM_W(0, var_s1));
    switch (temp_t7) {
    case 0:
        temp_v1 = MEM_W(4, arg0);
        if (temp_v1 == 0) {
            ctx->r2 = var_s2;
            return;
        }
        MEM_W(4, arg0) = temp_v1 - 1;
        ++MEM_W(8, arg0);
        temp_v0 = MEM_BU(0, MEM_W(0, arg0));
        var_s2 = 0;
        MEM_W(4, var_s1) = temp_v0;
        temp_t4 = temp_v0 & 0xF;
        ++MEM_W(0, arg0);
        if (temp_t4 != 8) {
            MEM_W(0, MEM_W(0x1c, arg0)) = 0xD;
            MEM_W(0x18, arg0) = S32(D_8009D058);
            MEM_W(4, MEM_W(0x1c, arg0)) = 5U;
            goto block_59;
        }
        temp_s1 = MEM_W(0x1c, arg0);
        if (U32(MEM_W(0x10, temp_s1)) < (U32(MEM_W(4, temp_s1)) >> 4) + 8) {
            MEM_W(0, temp_s1) = 0xD;
            MEM_W(0x18, arg0) = S32(D_8009D074);
            MEM_W(4, MEM_W(0x1c, arg0)) = 5U;
            goto block_59;
        }
        MEM_W(0, temp_s1) = 1;
    case 1:
        temp_v1_2 = MEM_W(4, arg0);
        if (temp_v1_2 == 0) {
            ctx->r2 = var_s2;
            return;
        }
        temp_v0_2 = MEM_W(0, arg0);
        temp_s1_2 = MEM_W(0x1c, arg0);
        ++MEM_W(8, arg0);
        MEM_W(4, arg0) = temp_v1_2 - 1;
        temp_a0 = MEM_BU(0, temp_v0_2);
        MEM_W(0, arg0) = temp_v0_2 + 1;
        var_s2 = 0;
        if (((U32(MEM_W(4, temp_s1_2)) << 8) + temp_a0) % 31U != 0) {
            MEM_W(0, temp_s1_2) = 0xD;
            MEM_W(0x18, arg0) = S32(D_8009D088);
            MEM_W(4, MEM_W(0x1c, arg0)) = 5U;
            goto block_59;
        }
        if (!(temp_a0 & 0x20)) {
            MEM_W(0, temp_s1_2) = 7;
block_59:;
            var_s1 = MEM_W(0x1c, arg0);
            goto loop_6;
        }
        MEM_W(0, temp_s1_2) = 2;
    case 2:
        temp_v1_3 = MEM_W(4, arg0);
        if (temp_v1_3 == 0) {
            ctx->r2 = var_s2;
            return;
        }
        MEM_W(4, arg0) = temp_v1_3 - 1;
        ++MEM_W(8, arg0);
        MEM_W(8, MEM_W(0x1c, arg0)) = MEM_BU(0, MEM_W(0, arg0)) << 0x18;
        var_s2 = 0;
        ++MEM_W(0, arg0);
        MEM_W(0, MEM_W(0x1c, arg0)) = 3;
    case 3:
        temp_v1_4 = MEM_W(4, arg0);
        if (temp_v1_4 == 0) {
            ctx->r2 = var_s2;
            return;
        }
        temp_s1_3 = MEM_W(0x1c, arg0);
        ++MEM_W(8, arg0);
        MEM_W(4, arg0) = temp_v1_4 - 1;
        MEM_W(8, temp_s1_3) += MEM_BU(0, MEM_W(0, arg0)) << 0x10;
        var_s2 = 0;
        ++MEM_W(0, arg0);
        MEM_W(0, MEM_W(0x1c, arg0)) = 4;
    case 4:
        temp_v1_5 = MEM_W(4, arg0);
        if (temp_v1_5 == 0) {
            ctx->r2 = var_s2;
            return;
        }
        temp_s1_4 = MEM_W(0x1c, arg0);
        ++MEM_W(8, arg0);
        MEM_W(4, arg0) = temp_v1_5 - 1;
        MEM_W(8, temp_s1_4) += MEM_BU(0, MEM_W(0, arg0)) << 8;
        var_s2 = 0;
        ++MEM_W(0, arg0);
        MEM_W(0, MEM_W(0x1c, arg0)) = 5;
    case 5:
        temp_v1_6 = MEM_W(4, arg0);
        if (temp_v1_6 == 0) {
            ctx->r2 = var_s2;
            return;
        }
        temp_s1_5 = MEM_W(0x1c, arg0);
        ++MEM_W(8, arg0);
        MEM_W(4, arg0) = temp_v1_6 - 1;
        MEM_W(8, temp_s1_5) += MEM_BU(0, MEM_W(0, arg0));
        temp_s1_6 = MEM_W(0x1c, arg0);
        ++MEM_W(0, arg0);
        MEM_W(0x30, arg0) = MEM_W(8, temp_s1_6);
        MEM_W(0, temp_s1_6) = 6;
        ctx->r2 = 2;
        return;
    case 6:
        MEM_W(0, var_s1) = 0xDU;
        MEM_W(0x18, arg0) = S32(D_8009D0A0);
        MEM_W(4, MEM_W(0x1c, arg0)) = 0U;
        ctx->r2 = -2;
        return;
    case 7:
        temp_v0_3 = frame.call(func_8003CC4C, MEM_W(0x14, var_s1), arg0, var_s2);
        var_s2 = temp_v0_3;
        if (temp_v0_3 == -3) {
            MEM_W(0, MEM_W(0x1c, arg0)) = 0xD;
            MEM_W(4, MEM_W(0x1c, arg0)) = 0U;
            goto block_59;
        }
        if (temp_v0_3 != 1) {
            ctx->r2 = var_s2;
            return;
        }
        temp_s1_7 = MEM_W(0x1c, arg0);
        var_s2 = 0;
        frame.call(func_8003CAB0, MEM_W(0x14, temp_s1_7), arg0, temp_s1_7 + 4);
        temp_s1_8 = MEM_W(0x1c, arg0);
        if (MEM_W(0xc, temp_s1_8) != 0) {
            MEM_W(0, temp_s1_8) = 0xC;
            goto block_59;
        }
        MEM_W(0, temp_s1_8) = 8;
    case 8:
        temp_v1_7 = MEM_W(4, arg0);
        if (temp_v1_7 == 0) {
            ctx->r2 = var_s2;
            return;
        }
        MEM_W(4, arg0) = temp_v1_7 - 1;
        ++MEM_W(8, arg0);
        MEM_W(8, MEM_W(0x1c, arg0)) = MEM_BU(0, MEM_W(0, arg0)) << 0x18;
        var_s2 = 0;
        ++MEM_W(0, arg0);
        MEM_W(0, MEM_W(0x1c, arg0)) = 9;
    case 9:
        temp_v1_8 = MEM_W(4, arg0);
        if (temp_v1_8 == 0) {
            ctx->r2 = var_s2;
            return;
        }
        temp_s1_9 = MEM_W(0x1c, arg0);
        ++MEM_W(8, arg0);
        MEM_W(4, arg0) = temp_v1_8 - 1;
        MEM_W(8, temp_s1_9) += MEM_BU(0, MEM_W(0, arg0)) << 0x10;
        var_s2 = 0;
        ++MEM_W(0, arg0);
        MEM_W(0, MEM_W(0x1c, arg0)) = 0xA;
    case 10:
        temp_v1_9 = MEM_W(4, arg0);
        if (temp_v1_9 == 0) {
            ctx->r2 = var_s2;
            return;
        }
        temp_s1_10 = MEM_W(0x1c, arg0);
        ++MEM_W(8, arg0);
        MEM_W(4, arg0) = temp_v1_9 - 1;
        MEM_W(8, temp_s1_10) += MEM_BU(0, MEM_W(0, arg0)) << 8;
        var_s2 = 0;
        ++MEM_W(0, arg0);
        MEM_W(0, MEM_W(0x1c, arg0)) = 0xB;
    case 11:
        temp_v1_10 = MEM_W(4, arg0);
        if (temp_v1_10 == 0) {
            ctx->r2 = var_s2;
            return;
        }
        temp_s1_11 = MEM_W(0x1c, arg0);
        ++MEM_W(8, arg0);
        MEM_W(4, arg0) = temp_v1_10 - 1;
        var_s2 = 0;
        MEM_W(8, temp_s1_11) += MEM_BU(0, MEM_W(0, arg0));
        temp_s1_12 = MEM_W(0x1c, arg0);
        ++MEM_W(0, arg0);
        if (MEM_W(8, temp_s1_12) != S32(U32(MEM_W(4, temp_s1_12)))) {
            MEM_W(0, temp_s1_12) = 0xD;
            MEM_W(0x18, arg0) = S32(D_8009D0B0);
            MEM_W(4, MEM_W(0x1c, arg0)) = 5U;
            goto block_59;
        }
        MEM_W(0, temp_s1_12) = 0xC;
    case 12:
        ctx->r2 = 1;
        return;
    case 13:
        ctx->r2 = -3;
        return;
    default:
        ctx->r2 = -2;
        return;
    }
}

extern "C" void func_8003E4EC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    int32_t temp_v0 = 0;
    int32_t var_a1 = arg1;
    int32_t var_a3 = arg2;
    if (arg0 == 0 || (temp_v0 = MEM_W(0x1c, arg0), temp_v0 == 0) || MEM_W(0, temp_v0) != 6) {
        return;
    }
    MEM_W(0x30, arg0) = 1;
    const int32_t temp_v1 = MEM_W(0x10, temp_v0);
    if (U32(arg2) >= U32(1 << temp_v1)) {
        var_a3 = (1 << temp_v1) - 1;
        var_a1 = var_a1 + arg2 - var_a3;
    }
    frame.call(func_8003DC40, MEM_W(0x14, temp_v0), var_a1, var_a3);
    MEM_W(0, MEM_W(0x1c, arg0)) = 7;
}

extern "C" void func_8003E590(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    int32_t sp28 = 0, sp24 = 0, var_a1 = 0, var_v0 = 0, temp_t1 = 0, var_a2 = 0, temp_v1 = 0, temp_t0 = 0, temp_t0_2 = 0;
    uint32_t var_a0 = 0;
    if (arg0 == 0 || (temp_t0 = MEM_W(0x1c, arg0), temp_t0 == 0)) {
        return;
    }
    if (MEM_W(0, temp_t0) != 0xD) {
        MEM_W(0, temp_t0) = 0xD;
        MEM_W(4, MEM_W(0x1c, arg0)) = 0U;
    }
    var_a1 = MEM_W(4, arg0);
    if (var_a1 == 0) {
        return;
    }
    temp_t1 = MEM_W(0, arg0);
    temp_t0_2 = MEM_W(0x1c, arg0);
    var_a2 = temp_t1;
    var_a0 = U32(MEM_W(4, temp_t0_2));
    if (var_a1 != 0 && var_a0 < 4U) {
loop_9:;
        var_a1 -= 1;
        if (var_a0 < 2U) {
            var_v0 = 0;
        } else {
            var_v0 = 0xFF;
        }
        temp_v1 = MEM_BU(0, var_a2);
        if (temp_v1 == (var_v0 & 0xFF)) {
            ++var_a0;
        } else {
            var_a0 = 4 - var_a0;
            if (temp_v1 != 0) {
                var_a0 = 0;
            }
        }
        var_a2 += 1;
        if (var_a1 != 0 && var_a0 < 4U) {
            goto loop_9;
        }
    }
    MEM_W(8, arg0) += var_a2 - temp_t1;
    MEM_W(0, arg0) = var_a2;
    MEM_W(4, arg0) = var_a1;
    MEM_W(4, temp_t0_2) = var_a0;
    if (var_a0 != 4) {
        return;
    }
    sp28 = MEM_W(8, arg0);
    sp24 = MEM_W(0x14, arg0);
    frame.call(func_8003DC90, arg0);
    MEM_W(8, arg0) = sp28;
    MEM_W(0x14, arg0) = sp24;
    MEM_W(0, MEM_W(0x1c, arg0)) = 7;
}

extern "C" void func_8003ED90(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_v0 = frame.call(func_8003E6E0, arg0, 0x13, 0x13, 0, 0, arg2, arg1, arg3);
    int32_t var_v1 = temp_v0;
    if (temp_v0 == -3) {
        MEM_W(0x18, arg3) = S32(D_8009D100);
    } else if (temp_v0 == -5) {
        frame.call(func_8003F1BC, MEM_W(0, arg2), arg3);
        var_v1 = -3;
        MEM_W(0x18, arg3) = S32(D_8009D128);
    }
    ctx->r2 = var_v1;
}

extern "C" void func_8003EE30(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const int32_t arg6 = MEM_W(0x18, ctx->r29);
    const int32_t arg7 = MEM_W(0x1c, ctx->r29);
    const Frame frame(rdram, ctx, 0x38);
    const int32_t temp_v0 = frame.call(func_8003E6E0, arg2, arg0, 0x101, D_80092530, D_800925AC, arg5, arg3, arg7);
    int32_t var_v1 = temp_v0;
    if (temp_v0 != 0) {
        if (temp_v0 == -3) {
            MEM_W(0x18, arg7) = S32(D_8009D14C);
            ctx->r2 = var_v1;
            return;
        }
        if (temp_v0 == -5) {
            frame.call(func_8003F1BC, MEM_W(0, arg5), arg7);
            MEM_W(0x18, arg7) = S32(D_8009D170);
            var_v1 = -3;
        }
        ctx->r2 = var_v1;
        return;
    }
    const int32_t temp_v0_2 = frame.call(func_8003E6E0, arg0 * 4 + arg2, arg1, 0, D_80092628, D_800926A0, arg6, arg4, arg7);
    int32_t var_v1_2 = temp_v0_2;
    if (temp_v0_2 != 0) {
        if (temp_v0_2 == -3) {
            MEM_W(0x18, arg7) = S32(D_8009D190);
        } else if (temp_v0_2 == -5) {
            frame.call(func_8003F1BC, MEM_W(0, arg6), arg7);
            MEM_W(0x18, arg7) = S32(D_8009D1B4);
            var_v1_2 = -3;
        }
        const int32_t sp34 = var_v1_2;
        frame.call(func_8003F1BC, MEM_W(0, arg5), arg7);
        ctx->r2 = sp34;
        return;
    }
    ctx->r2 = 0;
}

extern "C" void func_8003EF9C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t temp_t9 = MEM_W(0, arg0) - arg1 - arg2 + arg2;
    const int32_t temp_t1 = temp_t9 * 8;
    MEM_W(0, arg0) = temp_t9;
}

extern "C" void func_8003EFC8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x4f0);
    if (MEM_W(0, D_80092718) == 0) {
        MEM_W(0, frame.local(0x30)) = 0x212;
        MEM_W(0, frame.local(0x54)) = S32(0x8003ef9c);
        MEM_W(0, frame.local(0x58)) = 0;
        MEM_W(0, frame.local(0x5C)) = S32(frame.local(0x30));
        int32_t var_v0 = S32(frame.local(0x6C));
        do {
            var_v0 += 0x10;
            MEM_W(-0xc, var_v0) = 8;
            MEM_W(-8, var_v0) = 8;
            MEM_W(-4, var_v0) = 8;
            MEM_W(-0x10, var_v0) = 8;
        } while (var_v0 != S32(frame.local(0x2AC)));
        if (U32(var_v0) < U32(S32(frame.local(0x46C)))) {
            do {
                var_v0 += 4;
                MEM_W(-4, var_v0) = 9;
            } while (U32(var_v0) < U32(S32(frame.local(0x46C))));
        }
        if (U32(var_v0) < U32(S32(frame.local(0x4CC)))) {
            do {
                var_v0 += 4;
                MEM_W(-4, var_v0) = 7;
            } while (U32(var_v0) < U32(S32(frame.local(0x4CC))));
        }
        if (U32(var_v0) < U32(S32(frame.local(0x4EC)))) {
            do {
                var_v0 += 4;
                MEM_W(-4, var_v0) = 8;
            } while (U32(var_v0) < U32(S32(frame.local(0x4EC))));
        }
        MEM_W(0, D_800C9270) = 7;
        frame.call(func_8003E6E0, S32(frame.local(0x6C)), 0x120, 0x101, D_80092530, D_800925AC, D_800C9278, D_800C9270, S32(frame.local(0x34)));
        MEM_W(0, frame.local(0x70)) = 5;
        MEM_W(0, frame.local(0x6C)) = 5;
        int32_t var_v0_2 = S32(frame.local(0x74));
        do {
            var_v0_2 += 0x10;
            MEM_W(-0xc, var_v0_2) = 5;
            MEM_W(-8, var_v0_2) = 5;
            MEM_W(-4, var_v0_2) = 5;
            MEM_W(-0x10, var_v0_2) = 5;
        } while (var_v0_2 != S32(frame.local(0xE4)));
        MEM_W(0, D_800C9274) = 5;
        frame.call(func_8003E6E0, S32(frame.local(0x6C)), 0x1E, 0, D_80092628, D_800926A0, D_800C927C, D_800C9274, S32(frame.local(0x34)));
        MEM_W(0, D_80092718) = 1;
    }
    MEM_W(0, arg0) = MEM_W(0, D_800C9270);
    MEM_W(0, arg1) = MEM_W(0, D_800C9274);
    MEM_W(0, arg2) = MEM_W(0, D_800C9278);
    MEM_W(0, arg3) = MEM_W(0, D_800C927C);
}

extern "C" void func_8003F1BC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    int32_t temp_s0 = 0, temp_v0 = 0;
    int32_t var_s1 = 0;
    int32_t var_s0 = arg0;
    if (arg0 != 0) {
        do {
            temp_v0 = MEM_W(-4, var_s0);
            MEM_W(-4, var_s0) = var_s1;
            var_s1 = var_s0;
            var_s0 = temp_v0;
        } while (temp_v0 != 0);
    }
    if (var_s1 != 0) {
        do {
            const int32_t temp_a1 = var_s1 - 8;
            temp_s0 = MEM_W(4, temp_a1);
            frame.call(LOOKUP_FUNC(MEM_W(0x24, arg1)), MEM_W(0x28, arg1), temp_a1);
            var_s1 = temp_s0;
        } while (temp_s0 != 0);
    }
}

extern "C" void func_8003F240(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const Frame frame(rdram, ctx, 0x18);
    const int32_t temp_v0 = frame.call(LOOKUP_FUNC(MEM_W(0x20, arg4)), MEM_W(0x28, arg4), 1, 0x1C);
    if (temp_v0 != 0) {
        MEM_W(0, temp_v0) = 0;
        MEM_B(0x10, temp_v0) = int8_t(arg0);
        MEM_B(0x11, temp_v0) = int8_t(arg1);
        MEM_W(0x14, temp_v0) = arg2;
        MEM_W(0x18, temp_v0) = arg3;
    }
    ctx->r2 = temp_v0;
}

extern "C" void func_8003F2B4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x48);
    int32_t temp_fp = 0, temp_fp_2 = 0, temp_t2 = 0, temp_t2_2 = 0, temp_t5 = 0, temp_t5_3 = 0, temp_t6 = 0, temp_t6_2 = 0, temp_v0 = 0, temp_v0_2 = 0, temp_v1_2 = 0, temp_v1_4 = 0, temp_v1_6 = 0, temp_v1_7 = 0, var_fp = 0, var_v1 = 0, var_v1_2 = 0, temp_t0 = 0, temp_t1 = 0, temp_t1_2 = 0, temp_t2_3 = 0, temp_t3 = 0, temp_t3_2 = 0, temp_t4 = 0, temp_t5_2 = 0, temp_t7 = 0, temp_t8_2 = 0, temp_t8_3 = 0, temp_t9 = 0, temp_t9_2 = 0, var_s0 = 0, var_s4 = 0, temp_a0 = 0, temp_a0_2 = 0, temp_t1_3 = 0, temp_v0_3 = 0, temp_v0_4 = 0, temp_v0_5 = 0, temp_v0_6 = 0, temp_v0_7 = 0, temp_v0_8 = 0, temp_a2 = 0, temp_a2_2 = 0, temp_s7 = 0;
    uint32_t temp_a3 = 0, temp_a3_2 = 0, temp_a3_3 = 0, temp_a3_4 = 0, temp_a3_5 = 0, temp_a3_6 = 0, temp_t8 = 0, temp_v0_10 = 0, temp_v0_11 = 0, temp_v0_12 = 0, temp_v0_13 = 0, temp_v0_9 = 0, temp_v1 = 0, temp_v1_3 = 0, temp_v1_5 = 0, temp_v1_8 = 0, var_a0 = 0, var_a0_2 = 0, var_a0_3 = 0, var_a0_4 = 0, var_a0_5 = 0, var_a0_6 = 0, var_a1 = 0, var_s1 = 0, var_s2 = 0, var_s5 = 0, var_s6 = 0;
    var_fp = arg2;
    var_s1 = U32(MEM_W(0x30, arg0));
    temp_a3 = U32(MEM_W(0x2c, arg0));
    temp_s7 = MEM_W(0xc, arg0);
    var_s6 = U32(MEM_W(0x20, arg0));
    var_s2 = U32(MEM_W(0x1c, arg0));
    var_s4 = MEM_W(0, arg1);
    var_s5 = U32(MEM_W(4, arg1));
    if (var_s1 < temp_a3) {
        var_a0 = temp_a3 - var_s1 - 1;
    } else {
        var_a0 = MEM_W(0x28, arg0) - var_s1;
    }
    var_a1 = var_a0;
loop_4:;
    temp_t8 = U32(MEM_W(0, temp_s7));
    switch (temp_t8) {
    case 0:
        if (var_a1 >= 0x102U && var_s5 >= 0xAU) {
            MEM_W(0x20, arg0) = var_s6;
            MEM_W(0x1c, arg0) = var_s2;
            temp_t1 = MEM_W(0, arg1);
            MEM_W(0, arg1) = var_s4;
            MEM_W(8, arg1) += var_s4 - temp_t1;
            MEM_W(4, arg1) = var_s5;
            MEM_W(0x30, arg0) = var_s1;
            temp_v0_2 = frame.call(func_8003FC80, MEM_BU(0x10, temp_s7), MEM_BU(0x11, temp_s7), MEM_W(0x14, temp_s7), MEM_W(0x18, temp_s7), arg0, arg1);
            var_s1 = U32(MEM_W(0x30, arg0));
            temp_a3_2 = U32(MEM_W(0x2c, arg0));
            var_fp = temp_v0_2;
            var_s6 = U32(MEM_W(0x20, arg0));
            var_s2 = U32(MEM_W(0x1c, arg0));
            var_s4 = MEM_W(0, arg1);
            var_s5 = U32(MEM_W(4, arg1));
            if (var_s1 < temp_a3_2) {
                var_a0_2 = temp_a3_2 - var_s1 - 1;
            } else {
                var_a0_2 = MEM_W(0x28, arg0) - var_s1;
            }
            var_a1 = var_a0_2;
            if (temp_v0_2 != 0) {
                if (temp_v0_2 == 1) {
                    MEM_W(0, temp_s7) = 7U;
                } else {
                    MEM_W(0, temp_s7) = 9U;
                }
                goto loop_4;
            }
            goto block_15;
        }
block_15:;
        MEM_W(0, temp_s7) = 1U;
        MEM_W(0xc, temp_s7) = U32(MEM_BU(0x10, temp_s7));
        MEM_W(8, temp_s7) = MEM_W(0x14, temp_s7);
    case 1:
        temp_v1 = U32(MEM_W(0xc, temp_s7));
        if (var_s2 < temp_v1) {
loop_17:;
            if (var_s5 != 0) {
                var_fp = 0;
                temp_v0_3 = MEM_BU(0, var_s4);
                var_s5 -= 1;
                var_s4 += 1;
                temp_t5 = temp_v0_3 << var_s2;
                var_s2 += 8;
                var_s6 |= temp_t5;
                if (var_s2 >= temp_v1) {
                    goto block_21;
                }
                goto loop_17;
            }
            MEM_W(0x1c, arg0) = var_s2;
            MEM_W(0x20, arg0) = var_s6;
            temp_t3 = MEM_W(0, arg1);
            MEM_W(0, arg1) = var_s4;
            MEM_W(8, arg1) += var_s4 - temp_t3;
            MEM_W(4, arg1) = var_s5;
            MEM_W(0x30, arg0) = var_s1;
            ctx->r2 = frame.call(func_800401B0, arg0, arg1, var_fp);
            return;
        }
block_21:;
        temp_a2 = (MEM_W(0, S32(D_80092720) + S32(temp_v1 * 4)) & var_s6) * 8 + MEM_W(8, temp_s7);
        temp_v0_4 = MEM_BU(1, temp_a2);
        temp_a0 = MEM_BU(0, temp_a2);
        var_s6 = var_s6 >> temp_v0_4;
        var_s2 -= temp_v0_4;
        if (temp_a0 == 0) {
            MEM_W(0, temp_s7) = 6U;
            MEM_W(8, temp_s7) = MEM_W(4, temp_a2);
            goto loop_4;
        }
        if (temp_a0 & 0x10) {
            MEM_W(8, temp_s7) = temp_a0 & 0xF;
            MEM_W(0, temp_s7) = 2U;
            MEM_W(4, temp_s7) = MEM_W(4, temp_a2);
            goto loop_4;
        }
        if (!(temp_a0 & 0x40)) {
            MEM_W(0xc, temp_s7) = U32(temp_a0);
            MEM_W(8, temp_s7) = MEM_W(4, temp_a2);
            goto loop_4;
        }
        if (temp_a0 & 0x20) {
            MEM_W(0, temp_s7) = 7U;
            goto loop_4;
        }
        MEM_W(0, temp_s7) = 9U;
        MEM_W(0x18, arg1) = S32(D_8009D1E0);
        MEM_W(0x1c, arg0) = var_s2;
        MEM_W(0x20, arg0) = var_s6;
        temp_t4 = MEM_W(0, arg1);
        MEM_W(0, arg1) = var_s4;
        MEM_W(8, arg1) += var_s4 - temp_t4;
        MEM_W(4, arg1) = var_s5;
        MEM_W(0x30, arg0) = var_s1;
        ctx->r2 = frame.call(func_800401B0, arg0, arg1, -3);
        return;
    case 2:
        temp_v1_2 = MEM_W(8, temp_s7);
        if (var_s2 < U32(temp_v1_2)) {
loop_31:;
            if (var_s5 != 0) {
                var_fp = 0;
                temp_v0_5 = MEM_BU(0, var_s4);
                var_s5 -= 1;
                var_s4 += 1;
                temp_t2 = temp_v0_5 << var_s2;
                var_s2 += 8;
                var_s6 |= temp_t2;
                if (var_s2 >= U32(temp_v1_2)) {
                    goto block_35;
                }
                goto loop_31;
            }
            MEM_W(0x20, arg0) = var_s6;
            MEM_W(0x1c, arg0) = var_s2;
            temp_t1_2 = MEM_W(0, arg1);
            MEM_W(0, arg1) = var_s4;
            MEM_W(8, arg1) += var_s4 - temp_t1_2;
            MEM_W(4, arg1) = var_s5;
            MEM_W(0x30, arg0) = var_s1;
            ctx->r2 = frame.call(func_800401B0, arg0, arg1, var_fp);
            return;
        }
block_35:;
        MEM_W(4, temp_s7) += var_s6 & MEM_W(0, S32(D_80092720) + temp_v1_2 * 4);
        var_s6 = var_s6 >> temp_v1_2;
        var_s2 -= temp_v1_2;
        MEM_W(0, temp_s7) = 3U;
        MEM_W(0xc, temp_s7) = U32(MEM_BU(0x11, temp_s7));
        MEM_W(8, temp_s7) = MEM_W(0x18, temp_s7);
    case 3:
        temp_v1_3 = U32(MEM_W(0xc, temp_s7));
        if (var_s2 < temp_v1_3) {
loop_37:;
            if (var_s5 != 0) {
                var_fp = 0;
                temp_v0_6 = MEM_BU(0, var_s4);
                var_s5 -= 1;
                var_s4 += 1;
                temp_t6 = temp_v0_6 << var_s2;
                var_s2 += 8;
                var_s6 |= temp_t6;
                if (var_s2 >= temp_v1_3) {
                    goto block_41;
                }
                goto loop_37;
            }
            MEM_W(0x20, arg0) = var_s6;
            MEM_W(0x1c, arg0) = var_s2;
            temp_t9 = MEM_W(0, arg1);
            MEM_W(0, arg1) = var_s4;
            MEM_W(8, arg1) += var_s4 - temp_t9;
            MEM_W(4, arg1) = var_s5;
            MEM_W(0x30, arg0) = var_s1;
            ctx->r2 = frame.call(func_800401B0, arg0, arg1, var_fp);
            return;
        }
block_41:;
        temp_a2_2 = (MEM_W(0, S32(D_80092720) + S32(temp_v1_3 * 4)) & var_s6) * 8 + MEM_W(8, temp_s7);
        temp_a0_2 = MEM_BU(0, temp_a2_2);
        temp_v0_7 = MEM_BU(1, temp_a2_2);
        temp_t2_2 = temp_a0_2 & 0x10;
        var_s6 = var_s6 >> temp_v0_7;
        var_s2 -= temp_v0_7;
        if (temp_t2_2 != 0) {
            MEM_W(8, temp_s7) = temp_a0_2 & 0xF;
            MEM_W(0, temp_s7) = 4U;
            MEM_W(0xc, temp_s7) = U32(MEM_W(4, temp_a2_2));
            goto loop_4;
        }
        if (!(temp_a0_2 & 0x40)) {
            MEM_W(0xc, temp_s7) = U32(temp_a0_2);
            MEM_W(8, temp_s7) = S32(U32(MEM_W(4, temp_a2_2)));
            goto loop_4;
        }
        MEM_W(0, temp_s7) = 9U;
        MEM_W(0x18, arg1) = S32(D_8009D1FC);
        MEM_W(0x1c, arg0) = var_s2;
        MEM_W(0x20, arg0) = var_s6;
        temp_t5_2 = MEM_W(0, arg1);
        MEM_W(0, arg1) = var_s4;
        MEM_W(8, arg1) += var_s4 - temp_t5_2;
        MEM_W(4, arg1) = var_s5;
        MEM_W(0x30, arg0) = var_s1;
        ctx->r2 = frame.call(func_800401B0, arg0, arg1, -3);
        return;
    case 4:
        temp_v1_4 = MEM_W(8, temp_s7);
        if (var_s2 < U32(temp_v1_4)) {
loop_47:;
            if (var_s5 != 0) {
                var_fp = 0;
                temp_v0_8 = MEM_BU(0, var_s4);
                var_s5 -= 1;
                var_s4 += 1;
                temp_t5_3 = temp_v0_8 << var_s2;
                var_s2 += 8;
                var_s6 |= temp_t5_3;
                if (var_s2 >= U32(temp_v1_4)) {
                    goto block_51;
                }
                goto loop_47;
            }
            MEM_W(0x20, arg0) = var_s6;
            MEM_W(0x1c, arg0) = var_s2;
            temp_t8_2 = MEM_W(0, arg1);
            MEM_W(0, arg1) = var_s4;
            MEM_W(8, arg1) += var_s4 - temp_t8_2;
            MEM_W(4, arg1) = var_s5;
            MEM_W(0x30, arg0) = var_s1;
            ctx->r2 = frame.call(func_800401B0, arg0, arg1, var_fp);
            return;
        }
block_51:;
        var_s2 -= temp_v1_4;
        MEM_W(0xc, temp_s7) += var_s6 & MEM_W(0, S32(D_80092720) + temp_v1_4 * 4);
        var_s6 = var_s6 >> temp_v1_4;
        MEM_W(0, temp_s7) = 5U;
    case 5:
        temp_v0_9 = U32(MEM_W(0xc, temp_s7));
        temp_v1_5 = var_s1 - U32(MEM_W(0x24, arg0));
        var_s0 = var_s1 - temp_v0_9;
        if (temp_v1_5 < temp_v0_9) {
            var_s0 = MEM_W(0x28, arg0) - temp_v0_9 + temp_v1_5;
        }
        if (MEM_W(4, temp_s7) != 0) {
loop_55:;
            if (var_a1 == 0) {
                temp_v1_6 = MEM_W(0x28, arg0);
                if (S32(var_s1) == temp_v1_6) {
                    temp_v0_10 = U32(MEM_W(0x24, arg0));
                    temp_a3_3 = U32(MEM_W(0x2c, arg0));
                    if (temp_v0_10 != temp_a3_3) {
                        var_s1 = temp_v0_10;
                        if (temp_v0_10 < temp_a3_3) {
                            var_a0_3 = temp_a3_3 - temp_v0_10 - 1;
                        } else {
                            var_a0_3 = temp_v1_6 - var_s1;
                        }
                        var_a1 = var_a0_3;
                    }
                }
                if (var_a1 == 0) {
                    MEM_W(0x30, arg0) = var_s1;
                    temp_fp = frame.call(func_800401B0, arg0, arg1, var_fp);
                    var_s1 = U32(MEM_W(0x30, arg0));
                    temp_a3_4 = U32(MEM_W(0x2c, arg0));
                    if (var_s1 < temp_a3_4) {
                        var_a0_4 = temp_a3_4 - var_s1 - 1;
                        var_v1 = MEM_W(0x28, arg0);
                    } else {
                        var_v1 = MEM_W(0x28, arg0);
                        var_a0_4 = var_v1 - var_s1;
                    }
                    var_a1 = var_a0_4;
                    if (S32(var_s1) == var_v1) {
                        temp_v0_11 = U32(MEM_W(0x24, arg0));
                        if (temp_v0_11 != temp_a3_4) {
                            var_s1 = temp_v0_11;
                            if (temp_v0_11 < temp_a3_4) {
                                var_a0_4 = temp_a3_4 - temp_v0_11 - 1;
                            } else {
                                var_a0_4 = var_v1 - var_s1;
                            }
                            var_a1 = var_a0_4;
                        }
                    }
                    if (var_a0_4 == 0) {
                        MEM_W(0x20, arg0) = var_s6;
                        MEM_W(0x1c, arg0) = var_s2;
                        temp_t2_3 = MEM_W(0, arg1);
                        MEM_W(0, arg1) = var_s4;
                        MEM_W(8, arg1) += var_s4 - temp_t2_3;
                        MEM_W(4, arg1) = var_s5;
                        MEM_W(0x30, arg0) = var_s1;
                        ctx->r2 = frame.call(func_800401B0, arg0, arg1, temp_fp);
                        return;
                    }
                    goto block_74;
                }
                goto block_74;
            }
block_74:;
            temp_t1_3 = MEM_BU(0, var_s0);
            var_s0 += 1;
            var_fp = 0;
            MEM_B(0, S32(var_s1)) = temp_t1_3;
            ++var_s1;
            var_a1 -= 1;
            if (var_s0 == MEM_W(0x28, arg0)) {
                var_s0 = S32(U32(MEM_W(0x24, arg0)));
            }
            temp_t6_2 = MEM_W(4, temp_s7) - 1;
            MEM_W(4, temp_s7) = temp_t6_2;
            if (temp_t6_2 == 0) {
                goto block_77;
            }
            goto loop_55;
        }
block_77:;
        MEM_W(0, temp_s7) = 0U;
        goto loop_4;
    case 6:
        if (var_a1 == 0) {
            temp_v1_7 = MEM_W(0x28, arg0);
            if (S32(var_s1) == temp_v1_7) {
                temp_v0_12 = U32(MEM_W(0x24, arg0));
                temp_a3_5 = U32(MEM_W(0x2c, arg0));
                if (temp_v0_12 != temp_a3_5) {
                    var_s1 = temp_v0_12;
                    if (temp_v0_12 < temp_a3_5) {
                        var_a0_5 = temp_a3_5 - temp_v0_12 - 1;
                    } else {
                        var_a0_5 = temp_v1_7 - var_s1;
                    }
                    var_a1 = var_a0_5;
                }
            }
            if (var_a1 == 0) {
                MEM_W(0x30, arg0) = var_s1;
                temp_fp_2 = frame.call(func_800401B0, arg0, arg1, var_fp);
                var_s1 = U32(MEM_W(0x30, arg0));
                temp_a3_6 = U32(MEM_W(0x2c, arg0));
                if (var_s1 < temp_a3_6) {
                    var_a0_6 = temp_a3_6 - var_s1 - 1;
                    var_v1_2 = MEM_W(0x28, arg0);
                } else {
                    var_v1_2 = MEM_W(0x28, arg0);
                    var_a0_6 = var_v1_2 - var_s1;
                }
                var_a1 = var_a0_6;
                if (S32(var_s1) == var_v1_2) {
                    temp_v0_13 = U32(MEM_W(0x24, arg0));
                    if (temp_v0_13 != temp_a3_6) {
                        var_s1 = temp_v0_13;
                        if (temp_v0_13 < temp_a3_6) {
                            var_a0_6 = temp_a3_6 - temp_v0_13 - 1;
                        } else {
                            var_a0_6 = var_v1_2 - var_s1;
                        }
                        var_a1 = var_a0_6;
                    }
                }
                if (var_a0_6 == 0) {
                    MEM_W(0x1c, arg0) = var_s2;
                    MEM_W(0x20, arg0) = var_s6;
                    temp_t7 = MEM_W(0, arg1);
                    MEM_W(0, arg1) = var_s4;
                    MEM_W(8, arg1) += var_s4 - temp_t7;
                    MEM_W(4, arg1) = var_s5;
                    MEM_W(0x30, arg0) = var_s1;
                    ctx->r2 = frame.call(func_800401B0, arg0, arg1, temp_fp_2);
                    return;
                }
                goto block_97;
            }
            goto block_97;
        }
block_97:;
        var_fp = 0;
        ++var_s1;
        MEM_B(-1, S32(var_s1)) = int8_t(MEM_W(8, temp_s7));
        var_a1 -= 1;
        MEM_W(0, temp_s7) = 0U;
        goto loop_4;
    case 7:
        MEM_W(0x30, arg0) = var_s1;
        temp_v0 = frame.call(func_800401B0, arg0, arg1, var_fp);
        temp_v1_8 = U32(MEM_W(0x30, arg0));
        var_s1 = temp_v1_8;
        if (temp_v1_8 != U32(MEM_W(0x2c, arg0))) {
            MEM_W(0x1c, arg0) = var_s2;
            MEM_W(0x20, arg0) = var_s6;
            temp_t0 = MEM_W(0, arg1);
            MEM_W(0, arg1) = var_s4;
            MEM_W(8, arg1) += var_s4 - temp_t0;
            MEM_W(4, arg1) = var_s5;
            MEM_W(0x30, arg0) = temp_v1_8;
            ctx->r2 = frame.call(func_800401B0, arg0, arg1, temp_v0);
            return;
        }
        MEM_W(0, temp_s7) = 8U;
    case 8:
        MEM_W(0x20, arg0) = var_s6;
        MEM_W(0x1c, arg0) = var_s2;
        temp_t9_2 = MEM_W(0, arg1);
        MEM_W(0, arg1) = var_s4;
        MEM_W(8, arg1) += var_s4 - temp_t9_2;
        MEM_W(4, arg1) = var_s5;
        MEM_W(0x30, arg0) = var_s1;
        ctx->r2 = frame.call(func_800401B0, arg0, arg1, 1);
        return;
    case 9:
        MEM_W(0x20, arg0) = var_s6;
        MEM_W(0x1c, arg0) = var_s2;
        temp_t3_2 = MEM_W(0, arg1);
        MEM_W(0, arg1) = var_s4;
        MEM_W(8, arg1) += var_s4 - temp_t3_2;
        MEM_W(4, arg1) = var_s5;
        MEM_W(0x30, arg0) = var_s1;
        ctx->r2 = frame.call(func_800401B0, arg0, arg1, -3);
        return;
    default:
        MEM_W(0x20, arg0) = var_s6;
        MEM_W(0x1c, arg0) = var_s2;
        temp_t8_3 = MEM_W(0, arg1);
        MEM_W(0, arg1) = var_s4;
        MEM_W(8, arg1) += var_s4 - temp_t8_3;
        MEM_W(4, arg1) = var_s5;
        MEM_W(0x30, arg0) = var_s1;
        ctx->r2 = frame.call(func_800401B0, arg0, arg1, -2);
        return;
    }
}

extern "C" void func_8003FC40(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(LOOKUP_FUNC(MEM_W(0x24, arg1)), MEM_W(0x28, arg1), arg0, arg1);
}
