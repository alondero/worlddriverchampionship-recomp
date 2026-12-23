#include "drafts.h"

extern "C" void func_80034764(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x38);
    int32_t var_s3 = 0, var_s3_2 = 0, temp_s2 = 0, var_s0 = 0, var_s0_2 = 0, temp_s1 = 0;
    var_s0 = 0;
    if (MEM_W(4, arg0) > 0) {
        do {
            MEM_W(0, MEM_W(0, arg0) + var_s0 * 4) = 0;
            ++var_s0;
        } while (var_s0 < MEM_W(4, arg0));
    }
    var_s3 = 0;
    var_s0_2 = 0;
    if (MEM_W(0, MEM_W(0, MEM_W(8, arg0) + arg2 * 4)) > 0) {
        do {
            temp_s1 = MEM_HU(0, MEM_W(4, MEM_W(0, MEM_W(8, arg0) + arg2 * 4)) + var_s0_2 * 2);
            temp_s2 = frame.call(func_800020B0, MEM_W(0, MEM_W(0x14, arg0) + temp_s1 * 0xC));
            frame.call(func_80002200, arg1, MEM_W(0, MEM_W(0x14, arg0) + temp_s1 * 0xC), 0);
            MEM_W(0, MEM_W(0, arg0) + temp_s1 * 4) = MEM_W(8, MEM_W(0x14, arg0) + temp_s1 * 0xC);
            frame.call(func_8002FD08, MEM_W(0, arg0) + temp_s1 * 4, arg1);
            frame.call(func_80016608, MEM_W(0, MEM_W(0, arg0) + temp_s1 * 4), arg1);
            arg1 += temp_s2;
            if (var_s3 != 0) {
                MEM_W(0, var_s3) = MEM_W(0, MEM_W(0, arg0) + temp_s1 * 4);
                MEM_W(4, MEM_W(0, MEM_W(0, arg0) + temp_s1 * 4)) = var_s3;
            }
            var_s3 = MEM_W(0, MEM_W(0, arg0) + temp_s1 * 4);
            ++var_s0_2;
        } while (var_s0_2 < MEM_W(0, MEM_W(0, MEM_W(8, arg0) + arg2 * 4)));
    }
    MEM_W(0x10, arg0) = MEM_W(0, MEM_W(0, arg0) + MEM_HU(0, MEM_W(4, MEM_W(0, MEM_W(8, arg0) + arg2 * 4))) * 4);
    if (var_s3 != 0) {
        MEM_W(0, var_s3) = MEM_W(0x10, arg0);
        MEM_W(4, MEM_W(0x10, arg0)) = var_s3;
    }
    var_s3_2 = MEM_W(0x10, arg0);
    if (var_s3_2 != 0) {
loop_9:;
        var_s3_2 = MEM_W(0, var_s3_2);
        if (MEM_W(0x10, arg0) == var_s3_2) {
        } else if (var_s3_2 != 0) {
            goto loop_9;
        }
    }
    ctx->r2 = arg1;
}

extern "C" void func_80034A08(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t sp24 = MEM_W(0x10, arg0);
    if (sp24 != 0) {
        const int32_t sp20 = sp24;
        float sp1C = 0.0f;
        do {
            frame.call(func_800164D4, sp24);
            store_float(rdram, sp24, 0x10, sp1C);
            sp1C += load_float(rdram, sp24, 0xc);
            sp24 = MEM_W(0, sp24);
        } while (sp24 != sp20);
        store_float(rdram, arg0, 0x14, sp1C);
    } else {
        store_float(rdram, arg0, 0x14, 1.0f);
    }
}

extern "C" void func_80034AC0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x38);
    int32_t var_s0 = 0;
    if (MEM_W(4, arg0) > 0) {
        do {
            MEM_W(0, MEM_W(0, arg0) + var_s0 * 4) = 0;
            ++var_s0;
        } while (var_s0 < MEM_W(4, arg0));
    }
    int32_t var_s0_2 = 0;
    if (MEM_W(0, MEM_W(0, MEM_W(8, arg0) + arg2 * 4)) > 0) {
        do {
            const int32_t temp_s1 = MEM_HU(0, MEM_W(4, MEM_W(0, MEM_W(8, arg0) + arg2 * 4)) + var_s0_2 * 2);
            const int32_t temp_s2 = frame.call(func_800020B0, MEM_W(0, MEM_W(0x10, arg0) + temp_s1 * 0xC));
            frame.call(func_80002200, arg1, MEM_W(0, MEM_W(0x10, arg0) + temp_s1 * 0xC), 0);
            MEM_W(0, MEM_W(0, arg0) + temp_s1 * 4) = MEM_W(8, MEM_W(0x10, arg0) + temp_s1 * 0xC);
            frame.call(func_8002FD08, MEM_W(0, arg0) + temp_s1 * 4, arg1);
            frame.call(func_80012BEC, MEM_W(0, MEM_W(0, arg0) + temp_s1 * 4), arg1);
            arg1 += temp_s2;
            ++var_s0_2;
        } while (var_s0_2 < MEM_W(0, MEM_W(0, MEM_W(8, arg0) + arg2 * 4)));
    }
    ctx->r2 = arg1;
}

extern "C" void func_80034C84(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x28);
    int32_t sp24 = 0, sp20 = 0, sp1C = 0, temp_t0 = 0, temp_t4 = 0, temp_t0_2 = 0, temp_t7 = 0;
    arg1 = frame.call(func_800334F8, arg0 + 0x20, arg1, arg2);
    arg1 = frame.call(func_8003373C, arg0 + 0x34, arg1, arg2);
    arg1 = frame.call(func_80033A18, arg0 + 0x4C, arg1, arg2);
    arg1 = frame.call(func_80034764, arg0 + 0x68, arg1, arg2);
    arg1 = frame.call(func_80034764, arg0 + 0x80, arg1, arg2);
    arg1 = frame.call(func_80034764, arg0 + 0x98, arg1, arg2);
    arg1 = frame.call(func_80034764, arg0 + 0xB0, arg1, arg2);
    arg1 = frame.call(func_80034AC0, arg0 + 0xC8, arg1, arg2);
    arg1 = frame.call(func_80032C90, arg0 + 0xDC, arg1, arg2);
    arg1 = frame.call(func_80032D40, arg0 + 0xE8, arg1);
    sp24 = arg1;
    sp20 = 0;
    if (sp20 < MEM_W(0x300, arg0)) {
        do {
            MEM_W(0x20, MEM_W(0x2fc, arg0) + sp20 * 0x28) = 0;
            sp1C = 0;
            if (sp1C < MEM_W(0x18, MEM_W(0x2fc, arg0) + sp20 * 0x28)) {
loop_2:;
                temp_t7 = MEM_W(0x2fc, arg0) + sp20 * 0x28;
                if (MEM_W(0x10, temp_t7) == MEM_W(0x18, MEM_W(0x14, temp_t7) + (sp1C << 5))) {
                    temp_t0_2 = MEM_W(0x2fc, arg0) + sp20 * 0x28;
                    MEM_W(0x20, temp_t0_2) = MEM_W(0x14, temp_t0_2) + (sp1C << 5);
                } else {
                    temp_t4 = sp1C + 1;
                    sp1C = temp_t4;
                    if (temp_t4 < MEM_W(0x18, MEM_W(0x2fc, arg0) + sp20 * 0x28)) {
                        goto loop_2;
                    }
                }
            }
            temp_t0 = sp20 + 1;
            sp20 = temp_t0;
        } while (temp_t0 < MEM_W(0x300, arg0));
    }
    ctx->r2 = arg1;
}

extern "C" void func_80034EEC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8002FD08, arg0 + 4, arg1);
}

extern "C" void func_80034F24(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8002FD08, arg0 + 4, arg1);
}

extern "C" void func_80034F5C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8002FD08, arg0 + 4, arg1);
}

extern "C" void func_80034F94(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8002FD08, arg0 + 4, arg1);
}

extern "C" void func_80034FCC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_80031E50, arg0 + 0x20, arg1);
    frame.call(func_800322B8, arg0 + 0x34, arg1);
    frame.call(func_80032338, arg0 + 0x4C, arg1);
    frame.call(func_800323B8, arg0 + 0x68, arg1);
    frame.call(func_800323B8, arg0 + 0x80, arg1);
    frame.call(func_800323B8, arg0 + 0x98, arg1);
    frame.call(func_800323B8, arg0 + 0xB0, arg1);
    frame.call(func_80032438, arg0 + 0xC8, arg1);
    int32_t var_s0 = 0;
    if (MEM_W(0x170, arg0) > 0) {
        do {
            frame.call(func_800363DC, MEM_W(0x16c, arg0) + var_s0 * 0x30, arg1);
            ++var_s0;
        } while (var_s0 < MEM_W(0x170, arg0));
    }
}

extern "C" void func_800350CC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    MEM_W(0xc, arg0) = arg1;
    const int32_t temp_t9 = MEM_W(0, arg0);
    const int32_t sp1C = frame.call(func_80034C84, temp_t9, temp_t9 + MEM_W(0, temp_t9), arg1);
    const int32_t temp_t3 = 1 << arg1;
    MEM_W(0, D_8007EF4C) = (MEM_W(0, D_8007EF4C) & 0xFFF0) | temp_t3;
    const int32_t sp18 = temp_t3;
    MEM_W(8, arg0) = arg1;
    if (MEM_W(0xe780, arg0) != 0) {
        frame.call(func_800360A0, MEM_W(0, arg0));
    }
    store_float(rdram, arg0, 0xe778, load_float(rdram, D_8009C604));
    store_float(rdram, arg0, 0xe77c, load_float(rdram, D_8009C608));
    store_float(rdram, arg0, 0xe770, 0.0f);
    store_float(rdram, arg0, 0xe774, 0.0f);
    frame.call(func_800351D4, arg0);
}

extern "C" void func_800351D4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0xf8);
    float temp_f8 = 0;
    int32_t temp_at = 0, temp_at_10 = 0, temp_at_2 = 0, temp_at_3 = 0, temp_at_4 = 0, temp_at_5 = 0, temp_at_6 = 0, temp_at_7 = 0, temp_at_8 = 0, temp_at_9 = 0, temp_cond = 0, temp_t0 = 0, temp_t1 = 0, temp_t1_2 = 0, temp_t1_3 = 0, temp_t1_4 = 0, temp_t4 = 0, temp_t6 = 0, temp_t6_3 = 0, temp_t7 = 0, temp_t8 = 0, temp_t8_2 = 0, temp_t8_3 = 0, var_s0 = 0, var_s1 = 0, var_s2 = 0, var_t4 = 0, temp_t0_2 = 0, temp_t0_3 = 0, temp_t2 = 0, temp_t2_2 = 0, temp_t2_3 = 0, temp_t3 = 0, temp_t6_2 = 0, temp_t7_2 = 0, temp_t9 = 0, var_at = 0;
    MEM_W(0, frame.local(0xF4)) = MEM_W(0x5c, MEM_W(0, arg0));
    MEM_W(0, frame.local(0xF0)) = MEM_W(0, frame.local(0xF4));
    frame.call(func_80019E28, arg0 + 0xDF70, 0, 0x800);
    if (MEM_W(0, D_800923E4) == 4) {
        MEM_W(0, frame.local(0xEC)) = 0x30;
    } else {
        MEM_W(0, frame.local(0xEC)) = 0x40;
    }
    store_float(rdram, S32(frame.local(0xE4)), 0, 0.0f);
    store_float(rdram, S32(frame.local(0xE4)), 4, 0.0f);
    store_float(rdram, S32(frame.local(0xDC)), 0, 0.0f);
    store_float(rdram, S32(frame.local(0xDC)), 4, 0.0f);
    do {
        MEM_W(0, frame.local(0xD8)) = 0;
        if (MEM_W(0, frame.local(0xD8)) < MEM_W(8, MEM_W(0, frame.local(0xF4)))) {
            do {
                if (MEM_W(0, frame.local(0xD8)) == 0 && MEM_W(0, frame.local(0xF4)) == MEM_W(0, frame.local(0xF0))) {
                    frame.call(func_8001A320, S32(frame.local(0xE4)), MEM_W(0, frame.local(0xF4)) + MEM_W(0, frame.local(0xD8)) * 0x18 + 0x28);
                    frame.call(func_8001A320, S32(frame.local(0xDC)), MEM_W(0, frame.local(0xF4)) + MEM_W(0, frame.local(0xD8)) * 0x18 + 0x28);
                } else {
                    store_float(rdram, frame.local(0xD4), 0, load_float(rdram, MEM_W(0, frame.local(0xF4)) + MEM_W(0, frame.local(0xD8)) * 0x18, 0x28));
                    store_float(rdram, frame.local(0xD0), 0, load_float(rdram, MEM_W(0, frame.local(0xF4)) + MEM_W(0, frame.local(0xD8)) * 0x18, 0x2c));
                    if (load_float(rdram, frame.local(0xD4)) < load_float(rdram, S32(frame.local(0xE4)))) {
                        store_float(rdram, S32(frame.local(0xE4)), 0, load_float(rdram, frame.local(0xD4)));
                    } else if (load_float(rdram, S32(frame.local(0xDC))) < load_float(rdram, frame.local(0xD4))) {
                        store_float(rdram, S32(frame.local(0xDC)), 0, load_float(rdram, frame.local(0xD4)));
                    }
                    if (load_float(rdram, frame.local(0xD0)) < load_float(rdram, S32(frame.local(0xE4)), 4)) {
                        store_float(rdram, S32(frame.local(0xE4)), 4, load_float(rdram, frame.local(0xD0)));
                    } else if (load_float(rdram, S32(frame.local(0xDC)), 4) < load_float(rdram, frame.local(0xD0))) {
                        store_float(rdram, S32(frame.local(0xDC)), 4, load_float(rdram, frame.local(0xD0)));
                    }
                }
                temp_t8 = MEM_W(0, frame.local(0xD8)) + 1;
                MEM_W(0, frame.local(0xD8)) = temp_t8;
            } while (temp_t8 < MEM_W(8, MEM_W(0, frame.local(0xF4))));
        }
        MEM_W(0, frame.local(0xF4)) = MEM_W(0, MEM_W(0, frame.local(0xF4)));
    } while (MEM_W(0, frame.local(0xF4)) != MEM_W(0, frame.local(0xF0)));
    frame.call(func_8001A4C0, arg0 + 0xE770, S32(frame.local(0xE4)), S32(frame.local(0xDC)));
    frame.call(func_8001A340, arg0 + 0xE770);
    frame.call(func_8001A3E8, arg0 + 0xE778, S32(frame.local(0xDC)), S32(frame.local(0xE4)));
    if (load_float(rdram, arg0, 0xe77c) < load_float(rdram, arg0, 0xe778)) {
        store_float(rdram, arg0, 0xe778, float(MEM_W(0, frame.local(0xEC)) * 2 - 6) / load_float(rdram, arg0, 0xe778));
        store_float(rdram, arg0, 0xe77c, load_float(rdram, arg0, 0xe778));
    } else {
        store_float(rdram, arg0, 0xe77c, float(MEM_W(0, frame.local(0xEC)) * 2 - 6) / load_float(rdram, arg0, 0xe77c));
        store_float(rdram, arg0, 0xe778, load_float(rdram, arg0, 0xe77c));
    }
    if (MEM_W(0, D_800923D8) != 0) {
        store_float(rdram, arg0, 0xe778, -load_float(rdram, arg0, 0xe778));
    }
    do {
        MEM_W(0, frame.local(0xCC)) = 0;
        if (MEM_W(0, frame.local(0xCC)) < MEM_W(8, MEM_W(0, frame.local(0xF4)))) {
            do {
                temp_t2 = MEM_W(0, frame.local(0xF4)) + MEM_W(0, frame.local(0xCC)) * 0x18;
                frame.call(func_8001A3E8, S32(frame.local(0xC4)), temp_t2 + 0x40, temp_t2 + 0x28);
                store_float(rdram, frame.local(0xB4), 0, frame.call_float(wdc_length2, S32(frame.local(0xC4))));
                if (load_float(rdram, frame.local(0xB4)) != 0.0f) {
                    frame.call(func_8001A40C, S32(frame.local(0xC4)), std::bit_cast<int32_t>(load_float(rdram, frame.local(0xB4))));
                }
                store_float(rdram, frame.local(0xB8), 0, 0.0f);
                if (load_float(rdram, frame.local(0xB4)) > 0.0f) {
                    do {
                        frame.call(func_8001A3AC, S32(frame.local(0xBC)), MEM_W(0, frame.local(0xF4)) + MEM_W(0, frame.local(0xCC)) * 0x18 + 0x28, S32(frame.local(0xC4)), load_float(rdram, frame.local(0xB8)));
                        MEM_W(0, frame.local(0xB0)) = TRUNC_W_S(load_float(rdram, arg0, 0xe778) * (load_float(rdram, S32(frame.local(0xBC))) + load_float(rdram, arg0, 0xe770)) + 64.0f);
                        MEM_W(0, frame.local(0xAC)) = TRUNC_W_S(load_float(rdram, arg0, 0xe77c) * (load_float(rdram, S32(frame.local(0xBC)), 4) + load_float(rdram, arg0, 0xe774)) + 64.0f);
                        MEM_W(0, frame.local(0xA8)) = -1;
                        if (MEM_W(0, frame.local(0xA8)) < 2) {
                            do {
                                MEM_W(0, frame.local(0xA4)) = -1;
                                if (MEM_W(0, frame.local(0xA4)) < 2) {
                                    do {
                                        MEM_W(0, frame.local(0xA0)) = MEM_W(0, frame.local(0xB0)) + MEM_W(0, frame.local(0xA4));
                                        MEM_W(0, frame.local(0x9C)) = MEM_W(0, frame.local(0xAC)) + MEM_W(0, frame.local(0xA8));
                                        if (U32(MEM_W(0, frame.local(0xA0))) < 0x80U && U32(MEM_W(0, frame.local(0x9C))) < 0x80U) {
                                            if (U32(MEM_W(0, frame.local(0xA0))) & 1) {
                                                var_s2 = 0;
                                            } else {
                                                var_s2 = 1;
                                            }
                                            if (U32(MEM_W(0, frame.local(0x9C))) & 1) {
                                                var_s1 = 0;
                                            } else {
                                                var_s1 = 2;
                                            }
                                            if (U32(MEM_W(0, frame.local(0xA0))) & 2) {
                                                var_s0 = 0;
                                            } else {
                                                var_s0 = 4;
                                            }
                                            temp_t9 = arg0 + (U32(MEM_W(0, frame.local(0x9C))) >> 1 << 5) + (U32(MEM_W(0, frame.local(0xA0))) >> 2);
                                            MEM_B(0xdf70, temp_t9) |= 1 << ((var_s0 + var_s1) | var_s2);
                                        }
                                        temp_t8_2 = MEM_W(0, frame.local(0xA4)) + 1;
                                        temp_at_2 = temp_t8_2 < 2;
                                        MEM_W(0, frame.local(0xA4)) = temp_t8_2;
                                    } while (temp_at_2 != 0);
                                }
                                temp_t1 = MEM_W(0, frame.local(0xA8)) + 1;
                                temp_at = temp_t1 < 2;
                                MEM_W(0, frame.local(0xA8)) = temp_t1;
                            } while (temp_at != 0);
                        }
                        temp_f8 = load_float(rdram, frame.local(0xB8)) + 1.0f;
                        temp_cond = temp_f8 < load_float(rdram, frame.local(0xB4));
                        store_float(rdram, frame.local(0xB8), 0, temp_f8);
                    } while (temp_cond);
                }
                temp_t4 = MEM_W(0, frame.local(0xCC)) + 1;
                MEM_W(0, frame.local(0xCC)) = temp_t4;
            } while (temp_t4 < MEM_W(8, MEM_W(0, frame.local(0xF4))));
        }
        MEM_W(0, frame.local(0xF4)) = MEM_W(0, MEM_W(0, frame.local(0xF4)));
    } while (MEM_W(0, frame.local(0xF4)) != MEM_W(0, frame.local(0xF0)));
    MEM_W(0, frame.local(0x98)) = 0;
    if (MEM_W(0, frame.local(0x98)) < 0x40) {
        do {
            MEM_W(0, frame.local(0x94)) = 0;
            if (MEM_W(0, frame.local(0x94)) < 0x40) {
                do {
                    MEM_W(0, frame.local(0x90)) = MEM_BU(0xdf70, arg0 + (MEM_W(0, frame.local(0x98)) << 5) + (MEM_W(0, frame.local(0x94)) >> 1));
                    MEM_B(0xdf70, arg0 + (MEM_W(0, frame.local(0x98)) << 5) + (MEM_W(0, frame.local(0x94)) >> 1)) = int8_t(MEM_BU(0, (MEM_W(0, frame.local(0x90)) & 0xF) + S32(D_80090940)) | (MEM_BU(0, (MEM_W(0, frame.local(0x90)) >> 4) + S32(D_80090940)) * 0x10));
                    temp_t6 = MEM_W(0, frame.local(0x94)) + 2;
                    temp_at_4 = temp_t6 < 0x40;
                    MEM_W(0, frame.local(0x94)) = temp_t6;
                } while (temp_at_4 != 0);
            }
            temp_t1_2 = MEM_W(0, frame.local(0x98)) + 1;
            temp_at_3 = temp_t1_2 < 0x40;
            MEM_W(0, frame.local(0x98)) = temp_t1_2;
        } while (temp_at_3 != 0);
    }
    MEM_W(0, frame.local(0x8C)) = 0;
    if (MEM_W(0, frame.local(0x8C)) < 0x40) {
        do {
            MEM_W(0, frame.local(0x88)) = 0;
            if (MEM_W(0, frame.local(0x88)) < 0x40) {
                do {
                    MEM_W(0, frame.local(0x84)) = 0;
                    MEM_W(0, frame.local(0x80)) = -1;
                    if (MEM_W(0, frame.local(0x80)) < 2) {
                        do {
                            MEM_W(0, frame.local(0x7C)) = -1;
                            if (MEM_W(0, frame.local(0x7C)) < 2) {
                                do {
                                    MEM_W(0, frame.local(0x78)) = MEM_W(0, frame.local(0x88)) + MEM_W(0, frame.local(0x7C));
                                    MEM_W(0, frame.local(0x74)) = MEM_W(0, frame.local(0x8C)) + MEM_W(0, frame.local(0x80));
                                    if (U32(MEM_W(0, frame.local(0x78))) < 0x40U && U32(MEM_W(0, frame.local(0x74))) < 0x40U) {
                                        if (MEM_W(0, frame.local(0x7C)) * MEM_W(0, frame.local(0x80)) != 0) {
                                            if (U32(MEM_W(0, frame.local(0x78))) & 1) {
                                                MEM_W(0, frame.local(0x84)) |= (MEM_BU(0xdf70, S32(arg0 + (U32(MEM_W(0, frame.local(0x74))) << 5) + (U32(MEM_W(0, frame.local(0x78))) >> 1))) & 0xF) > 9;
                                            } else {
                                                MEM_W(0, frame.local(0x84)) |= MEM_BU(0xdf70, S32(arg0 + (U32(MEM_W(0, frame.local(0x74))) << 5) + (U32(MEM_W(0, frame.local(0x78))) >> 1))) >> 4 > 9;
                                            }
                                        } else if (U32(MEM_W(0, frame.local(0x78))) & 1) {
                                            MEM_W(0, frame.local(0x84)) |= (MEM_BU(0xdf70, S32(arg0 + (U32(MEM_W(0, frame.local(0x74))) << 5) + (U32(MEM_W(0, frame.local(0x78))) >> 1))) & 0xF) > 1;
                                        } else {
                                            MEM_W(0, frame.local(0x84)) |= MEM_BU(0xdf70, S32(arg0 + (U32(MEM_W(0, frame.local(0x74))) << 5) + (U32(MEM_W(0, frame.local(0x78))) >> 1))) >> 4 > 1;
                                        }
                                    }
                                    temp_t1_3 = MEM_W(0, frame.local(0x7C)) + 1;
                                    temp_at_8 = temp_t1_3 < 2;
                                    MEM_W(0, frame.local(0x7C)) = temp_t1_3;
                                } while (temp_at_8 != 0);
                            }
                            temp_t0 = MEM_W(0, frame.local(0x80)) + 1;
                            temp_at_7 = temp_t0 < 2;
                            MEM_W(0, frame.local(0x80)) = temp_t0;
                        } while (temp_at_7 != 0);
                    }
                    if (MEM_W(0, frame.local(0x88)) & 1) {
                        temp_t2_2 = arg0 + (MEM_W(0, frame.local(0x8C)) << 5) + (MEM_W(0, frame.local(0x88)) >> 1);
                        MEM_B(0xdf70, temp_t2_2) |= MEM_W(0, frame.local(0x84));
                    } else {
                        temp_t0_2 = arg0 + (MEM_W(0, frame.local(0x8C)) << 5) + (MEM_W(0, frame.local(0x88)) >> 1);
                        MEM_B(0xdf70, temp_t0_2) |= MEM_W(0, frame.local(0x84)) * 0x10;
                    }
                    temp_t8_3 = MEM_W(0, frame.local(0x88)) + 1;
                    temp_at_6 = temp_t8_3 < 0x40;
                    MEM_W(0, frame.local(0x88)) = temp_t8_3;
                } while (temp_at_6 != 0);
            }
            temp_t7 = MEM_W(0, frame.local(0x8C)) + 1;
            temp_at_5 = temp_t7 < 0x40;
            MEM_W(0, frame.local(0x8C)) = temp_t7;
        } while (temp_at_5 != 0);
    }
    MEM_W(0, frame.local(0x70)) = MEM_W(0xdc, MEM_W(0, D_800821B0));
    frame.call(func_8001A3E8, S32(frame.local(0x68)), MEM_W(0, frame.local(0x70)) + 0x14, MEM_W(0, frame.local(0x70)) + 8);
    store_float(rdram, frame.local(0x58), 0, frame.call_float(wdc_length2, S32(frame.local(0x68))));
    if (load_float(rdram, frame.local(0x58)) != 0.0f) {
        frame.call(func_8001A40C, S32(frame.local(0x68)), std::bit_cast<int32_t>(load_float(rdram, frame.local(0x58))));
    }
    store_float(rdram, frame.local(0x58), 0, load_float(rdram, frame.local(0x58)) + 2.0f);
    store_float(rdram, frame.local(0x5C), 0, -2.0f);
loop_74:;
    frame.call(func_8001A3AC, S32(frame.local(0x60)), MEM_W(0, frame.local(0x70)) + 8, S32(frame.local(0x68)), load_float(rdram, frame.local(0x5C)));
    MEM_W(0, frame.local(0x54)) = TRUNC_W_S(load_float(rdram, arg0, 0xe778) * (load_float(rdram, S32(frame.local(0x60))) + load_float(rdram, arg0, 0xe770)) + 64.0f) >> 1;
    MEM_W(0, frame.local(0x50)) = TRUNC_W_S(load_float(rdram, arg0, 0xe77c) * (load_float(rdram, S32(frame.local(0x60)), 4) + load_float(rdram, arg0, 0xe774)) + 64.0f) >> 1;
    MEM_W(0, frame.local(0x4C)) = 0;
    MEM_W(0, frame.local(0x48)) = 0;
    MEM_W(0, frame.local(0x44)) = MEM_W(0, frame.local(0x54)) + MEM_W(0, frame.local(0x48));
    MEM_W(0, frame.local(0x40)) = MEM_W(0, frame.local(0x50)) + MEM_W(0, frame.local(0x4C));
    if (U32(MEM_W(0, frame.local(0x44))) < 0x80U && U32(MEM_W(0, frame.local(0x40))) < 0x80U) {
        if (U32(MEM_W(0, frame.local(0x44))) & 1) {
            temp_t7_2 = arg0 + (U32(MEM_W(0, frame.local(0x40))) << 5) + (U32(MEM_W(0, frame.local(0x44))) >> 1);
            MEM_B(0xdf70, temp_t7_2) &= 0xF0;
            temp_t6_2 = arg0 + (U32(MEM_W(0, frame.local(0x40))) << 5) + (U32(MEM_W(0, frame.local(0x44))) >> 1);
            var_at = temp_t6_2 + 0x7FFF;
            var_t4 = MEM_BU(0xdf70, temp_t6_2) | 1;
        } else {
            temp_t3 = arg0 + (U32(MEM_W(0, frame.local(0x40))) << 5) + (U32(MEM_W(0, frame.local(0x44))) >> 1);
            MEM_B(0xdf70, temp_t3) &= 0xF;
            temp_t0_3 = arg0 + (U32(MEM_W(0, frame.local(0x40))) << 5) + (U32(MEM_W(0, frame.local(0x44))) >> 1);
            var_at = temp_t0_3 + 0x7FFF;
            var_t4 = MEM_BU(0xdf70, temp_t0_3) | 0x10;
        }
        MEM_B(0x5f71, var_at) = var_t4;
    }
    if (!(load_float(rdram, frame.local(0x58)) < load_float(rdram, frame.local(0x5C)))) {
        store_float(rdram, frame.local(0x5C), 0, load_float(rdram, frame.local(0x5C)) + 1.0f);
        goto loop_74;
    }
    MEM_W(0, frame.local(0x98)) = 0;
    do {
        if (MEM_W(0, frame.local(0x98)) & 1) {
            MEM_W(0, frame.local(0x3C)) = arg0 + (MEM_W(0, frame.local(0x98)) << 5) + 0xDF70;
            MEM_W(0, frame.local(0x38)) = 0;
            if (MEM_W(0, frame.local(0x38)) < 8) {
                do {
                    MEM_W(0, frame.local(0x34)) = MEM_W(0, MEM_W(0, frame.local(0x3C)) + MEM_W(0, frame.local(0x38)) * 4);
                    temp_t2_3 = MEM_W(0, frame.local(0x3C)) + MEM_W(0, frame.local(0x38)) * 4;
                    MEM_W(0, temp_t2_3) = MEM_W(4, temp_t2_3);
                    MEM_W(4, MEM_W(0, frame.local(0x3C)) + MEM_W(0, frame.local(0x38)) * 4) = MEM_W(0, frame.local(0x34));
                    temp_t6_3 = MEM_W(0, frame.local(0x38)) + 2;
                    temp_at_10 = temp_t6_3 < 8;
                    MEM_W(0, frame.local(0x38)) = temp_t6_3;
                } while (temp_at_10 != 0);
            }
        }
        temp_t1_4 = MEM_W(0, frame.local(0x98)) + 1;
        temp_at_9 = temp_t1_4 < 0x40;
        MEM_W(0, frame.local(0x98)) = temp_t1_4;
    } while (temp_at_9 != 0);
}

extern "C" void func_80035EF0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    MEM_W(8, arg0) = -1;
    MEM_W(0xc, arg0) = -1;
    frame.call(func_80002168, MEM_W(0, D_8007ED50), 0x20000);
    const int32_t temp_t2 = MEM_W(0x14, arg1);
    frame.call(func_80002060, MEM_W(0, arg0), temp_t2, temp_t2 + 8, 8);
    const int32_t sp1C = MEM_W(0x14, arg1) + ((MEM_W(0, MEM_W(0, arg0)) + 1) & ~1);
    frame.call(func_80002200, MEM_W(0, arg0), MEM_W(0x14, arg1), 0);
    const int32_t temp_t5 = MEM_W(0, arg0);
    frame.call(func_800324FC, temp_t5, temp_t5);
    frame.call(func_80034FCC, MEM_W(0, arg0), sp1C);
    frame.call(func_8001A148, D_800B3840, MEM_W(0x2f4, MEM_W(0, arg0)) + 0x10, -500.0f);
    frame.call(func_8001A2B0, arg0 + 0xDF58, MEM_W(0x2f4, MEM_W(0, arg0)) + 0x10);
    store_float(rdram, arg0, 0xdf60, load_float(rdram, arg0, 0xdf60) - load_float(rdram, D_8009C60C));
    frame.call(func_8001A2AC, arg0 + 0xDF58);
    MEM_W(0xe780, arg0) = 0;
}

extern "C" void func_8003604C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80035EF0, arg0, arg1 * 0x44 + S32(D_80090950));
}

extern "C" void func_800360A0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    frame.call(func_80033470, arg0 + 0x20);
    frame.call(func_80033034, arg0 + 0x4C);
    frame.call(func_800330BC, arg0 + 0x68);
    frame.call(func_800330BC, arg0 + 0x80);
    frame.call(func_800330BC, arg0 + 0x98);
    frame.call(func_800330BC, arg0 + 0xB0);
    frame.call(func_800332C4, arg0 + 0xC8);
    frame.call(func_80032C04, arg0 + 0xDC);
    frame.call(func_800329D0, arg0 + 0xE8);
    frame.call(func_80019EC4, S32(frame.local(0x18)), arg0 + 0x68, 0x18);
    frame.call(func_80019EC4, arg0 + 0x68, arg0 + 0x80, 0x18);
    frame.call(func_80019EC4, arg0 + 0x80, S32(frame.local(0x18)), 0x18);
}

extern "C" void func_8003616C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t temp_at = 0;
    frame.call(func_800360A0, arg0);
    MEM_W(0, frame.local(0x18)) = 0;
    if (MEM_W(0, frame.local(0x18)) < 8) {
        do {
            frame.call(func_80019F60, S32(frame.local(0x1C)), arg0 + MEM_W(0, frame.local(0x18)) * 0x18 + 0x174);
            const int32_t temp_t3 = arg0 + MEM_W(0, frame.local(0x18)) * 0x18;
            frame.call(func_80019F60, temp_t3 + 0x174, temp_t3 + 0x234);
            frame.call(func_80019F60, arg0 + MEM_W(0, frame.local(0x18)) * 0x18 + 0x234, S32(frame.local(0x1C)));
            frame.call(func_80019F60, S32(frame.local(0x1C)), arg0 + MEM_W(0, frame.local(0x18)) * 0x18 + 0x180);
            const int32_t temp_t3_2 = arg0 + MEM_W(0, frame.local(0x18)) * 0x18;
            frame.call(func_80019F60, temp_t3_2 + 0x180, temp_t3_2 + 0x240);
            frame.call(func_80019F60, arg0 + MEM_W(0, frame.local(0x18)) * 0x18 + 0x240, S32(frame.local(0x1C)));
            const int32_t temp_t8 = MEM_W(0, frame.local(0x18)) + 1;
            temp_at = temp_t8 < 8;
            MEM_W(0, frame.local(0x18)) = temp_t8;
        } while (temp_at != 0);
    }
}

extern "C" void func_80036298(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_8003616C, MEM_W(0, arg0));
    MEM_W(0xe780, arg0) = MEM_W(0xe780, arg0) == 0;
}

extern "C" void func_800362EC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0, arg0) = frame.call(func_8003C9DC, arg1);
    MEM_W(4, arg0) = arg1;
}

extern "C" void func_80036330(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8002FCF0, arg0 + 0x14, arg1);
    int32_t var_v0 = 0;
    const int32_t temp_v1 = MEM_W(0, arg0);
    if (temp_v1 > 0) {
        do {
            ++var_v0;
        } while (var_v0 < temp_v1);
    }
}

extern "C" void func_80036374(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_80036330, arg0, arg1);
    frame.call(func_8002FCF0, arg0 + 0x20, arg1);
    frame.call(func_8002FCF0, arg0 + 0x24, arg1);
    frame.call(func_8002FCF0, arg0 + 0x28, arg1);
    frame.call(func_8002FCF0, arg0 + 0x2C, arg1);
}

extern "C" void func_800363DC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    if (MEM_W(0x28, arg0) != 0) {
        int32_t var_s0 = 0;
        if (MEM_W(0, arg0) > 0) {
            do {
                frame.call(func_8002FD08, MEM_W(0x28, arg0) + var_s0 * 4, arg1);
                ++var_s0;
            } while (var_s0 < MEM_W(0, arg0));
        }
    }
    if (MEM_W(0x2c, arg0) != 0) {
        int32_t var_s0_2 = 0;
        if (MEM_W(0, arg0) > 0) {
            do {
                frame.call(func_8002FD08, MEM_W(0x2c, arg0) + var_s0_2 * 4, arg1);
                ++var_s0_2;
            } while (var_s0_2 < MEM_W(0, arg0));
        }
    }
}
