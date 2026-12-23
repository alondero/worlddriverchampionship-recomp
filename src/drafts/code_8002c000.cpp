#include "drafts.h"

extern "C" void func_8002C06C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    store_float(rdram, arg0, 8, 0.0f);
}

extern "C" void func_8002C0B8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x48);
    const int32_t temp_t6 = MEM_W(0, D_8007FDF0);
    const uint32_t temp_t7 = U32(MEM_W(0, D_8007FDF4));
    const int32_t sp20 = temp_t6;
    const uint32_t sp24 = temp_t7;
    if (temp_t6 != 0 || temp_t7 != 0) {
        const uint32_t temp_t1 = MEM_W(4, S32(D_8007FDF8)) + temp_t7;
        MEM_W(0, S32(D_8007FDF8)) = (temp_t1 < temp_t7) + U32(MEM_W(0, S32(D_8007FDF8))) + temp_t6;
        MEM_W(4, S32(D_8007FDF8)) = S32(temp_t1);
        MEM_W(0, D_8007FE08) = frame.call(wdc_get_count);
    } else if (U32(MEM_W(0x1f8, arg0)) != 0 || MEM_W(0x1fc, arg0) != 0) {
        const int32_t temp_v0 = frame.call(wdc_get_count);
        const uint32_t temp_t6_2 = temp_v0 - MEM_W(0, D_8007FE08);
        const uint32_t temp_t3 = MEM_W(4, S32(D_8007FDF8)) + temp_t6_2;
        MEM_W(0, S32(D_8007FDF8)) = (temp_t3 < temp_t6_2) + U32(MEM_W(0, S32(D_8007FDF8)));
        MEM_W(4, S32(D_8007FDF8)) = S32(temp_t3);
        MEM_W(0, D_8007FE08) = temp_v0;
    } else {
        const int32_t temp_v0_2 = frame.call(wdc_get_count);
        MEM_W(0, S32(D_8007FDF8)) = 0U;
        MEM_W(0, D_8007FE08) = temp_v0_2;
        MEM_W(4, S32(D_8007FDF8)) = temp_v0_2;
    }
    const int32_t temp_ret = frame.call(func_80071AA8, U32(MEM_W(0, S32(D_8007FDF8))) - MEM_W(0, D_8007FE00) - (U32(MEM_W(4, S32(D_8007FDF8))) < U32(MEM_W(0, D_8007FE04))), MEM_W(4, S32(D_8007FDF8)) - U32(MEM_W(0, D_8007FE04)), 0, 0x40);
    const int32_t temp_v0_3 = temp_ret;
    const uint32_t temp_v1 = U32(ctx->r3);
    const int32_t temp_ret_2 = frame.call(func_800719A8, temp_v0_3, S32(temp_v1), 0, 3);
    const float temp_f0 = frame.call_float(__ull_to_f_recomp, temp_ret_2, S32(U32(ctx->r3)));
    store_float(rdram, arg0, 0x1f0, temp_f0 / load_float(rdram, D_8009AC50));
    const uint32_t temp_t2 = U32(MEM_W(0, S32(D_8007FDF8)));
    MEM_W(0x1fc, arg0) = MEM_W(4, S32(D_8007FDF8));
    MEM_W(0x1f8, arg0) = temp_t2;
    const uint32_t temp_t4 = U32(MEM_W(0, S32(D_8007FDF8)));
    MEM_W(0, D_8007FE04) = U32(MEM_W(4, S32(D_8007FDF8)));
    MEM_W(0, D_8007FE00) = temp_t4;
}

extern "C" void func_8002C250(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8002C0B8, arg0);
    frame.call(func_8002C3B8, arg0);
}

extern "C" void func_8002C27C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_80001384);
    int32_t var_s1 = arg0;
    int32_t var_s0 = 0;
    do {
        frame.call(func_80002F58, var_s1);
        var_s0 += 0x7C;
        var_s1 += 0x7C;
    } while (var_s0 != 0x1F0);
}

extern "C" void func_8002C2D4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s0 = 0;
    int32_t var_s1 = arg0;
    do {
        frame.call(func_800032D8, var_s1);
        var_s0 += 0x7C;
        var_s1 += 0x7C;
    } while (var_s0 != 0x1F0);
}

extern "C" void func_8002C320(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s0 = 0;
    int32_t var_s1 = arg0;
    do {
        frame.call(func_8000322C, var_s1);
        var_s0 += 0x7C;
        var_s1 += 0x7C;
    } while (var_s0 != 0x1F0);
}

extern "C" void func_8002C36C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s0 = 0;
    int32_t var_s1 = arg0;
    do {
        frame.call(func_80002E7C, var_s1);
        var_s0 += 0x7C;
        var_s1 += 0x7C;
    } while (var_s0 != 0x1F0);
}

extern "C" void func_8002C3B8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8002C27C, arg0);
    frame.call(func_8002C320, arg0);
    frame.call(func_8002C36C, arg0);
    frame.call(func_8002C2D4, arg0);
}

extern "C" void func_8002C3F4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x30);
    int32_t var_s0 = 0;
    int32_t var_s1 = arg0;
    int32_t var_s2 = arg1;
    do {
        frame.call(func_80003280, var_s1, var_s2);
        var_s0 += 0x7C;
        var_s1 += 0x7C;
        var_s2 += 0x7C;
    } while (var_s0 != 0x1F0);
    frame.call(func_8002C320, arg0);
    frame.call(func_8002C36C, arg0);
    store_float(rdram, arg0, 0x1f0, load_float(rdram, arg1, 0x1f0));
    MEM_W(0x1f8, arg0) = MEM_W(0x1f8, arg1);
    MEM_W(0x1fc, arg0) = MEM_W(0x1fc, arg1);
}

extern "C" void func_8002C494(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s0 = 0;
    int32_t var_s1 = arg0;
    do {
        frame.call(func_800036CC, var_s1, var_s0);
        ++var_s0;
        var_s1 += 0x7C;
        MEM_W(-4, var_s1) = arg0;
    } while (var_s0 != 4);
}

extern "C" void func_8002C500(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x78);
    int32_t result1 = 0, result2 = 0, result3 = 0, temp_a2 = 0, temp_a2_2 = 0, var_s0 = 0, temp_s0 = 0;
    uint32_t temp_t8 = 0;
loop_1:;
    frame.call(func_8002AC60, 1, 0, 0, 0, D_8009AC60);
    var_s0 = MEM_W(0, D_8007FE1C);
loop_2:;
    frame.call(osRecvMesg_recomp, D_800B7600, S32(frame.local(0x74)), 1);
    if (MEM_W(0, frame.local(0x74)) != 0) {
        if (MEM_W(0, D_8007FE14) < 8) {
            frame.call(func_8002AC60, 1, 0, 0, 0xC0, D_8009AC70);
            frame.call(func_80001334);
            frame.call(func_8002AC60, 1, 0, 0, 0, D_8009AC80);
        }
        goto loop_2;
    }
    if (var_s0 != 0) {
        var_s0 -= 1;
        goto loop_2;
    }
    if (MEM_W(0, frame.local(0x74)) != 0) {
        do {
        } while (MEM_W(0, frame.local(0x74)) != 0);
    }
    frame.call(func_8002AC60, 1, 0, 0, 0xC0, D_8009AC90);
    frame.call(osRecvMesg_recomp, D_8007FE44, D_800AAAC8, 1);
    frame.call(osRecvMesg_recomp, D_8007FE28, D_800AAAC8, 1);
    if (MEM_W(0, D_8007FE14) < 8) {
        temp_s0 = (((MEM_W(0, D_8007FE18) + MEM_W(0, D_8007FE14)) % 8) << 9) + S32(D_800B97E8);
        frame.call(func_8002C0B8, temp_s0);
        frame.call(func_8002C27C, temp_s0);
        if (MEM_W(0, D_8007FE24) != 0) {
            frame.call(LOOKUP_FUNC(MEM_W(0, D_8007FE24)), temp_s0);
        }
        ++MEM_W(0, D_8007FE14);
    }
    result1 = frame.call(osSendMesg_recomp, D_8007FE28, 0, 0);
    if (result1 == -1) {
        frame.call(func_8003C8A8, D_8009ACA0);
    }
    frame.call(func_8002AC60, 1, 0, 0, 0x80, D_8009ACC4);
    result2 = frame.call(osRecvMesg_recomp, D_800DF940, D_8007FE60, 0);
    if (result2 != -1) {
        do {
            temp_t8 = U32(MEM_W(0, MEM_W(0, D_8007FE60)));
            switch (temp_t8) {
            case 0:
                temp_a2 = MEM_W(0x14, MEM_W(0, D_8007FE60));
                MEM_W(4, MEM_W(0, D_8007FE60)) = frame.call(wdc_pfs_init, D_800AAAB0, S32(D_800AAC98) + temp_a2 * 0x68, temp_a2);
                frame.call(func_8006F63C, D_8009ACDC, MEM_W(0x14, MEM_W(0, D_8007FE60)) + 1);
                break;
            case 4:
                MEM_W(4, MEM_W(0, D_8007FE60)) = frame.call(func_800720B0, MEM_W(0x14, MEM_W(0, D_8007FE60)) * 0x68 + S32(D_800AAC98), MEM_W(8, MEM_W(0, D_8007FE60)), MEM_W(0x38, MEM_W(0, D_8007FE60)));
                break;
            case 1:
                MEM_W(4, MEM_W(0, D_8007FE60)) = frame.call(wdc_pfs_find_file, MEM_W(0x14, MEM_W(0, D_8007FE60)) * 0x68 + S32(D_800AAC98), MEM_HU(0x10, MEM_W(0, D_8007FE60)), MEM_W(0xc, MEM_W(0, D_8007FE60)), MEM_W(0x28, MEM_W(0, D_8007FE60)), MEM_W(0x2c, MEM_W(0, D_8007FE60)), MEM_W(0, D_8007FE60) + 8);
                break;
            case 2:
                MEM_W(4, MEM_W(0, D_8007FE60)) = frame.call(wdc_pfs_free_blocks, MEM_W(0x14, MEM_W(0, D_8007FE60)) * 0x68 + S32(D_800AAC98), MEM_W(0, D_8007FE60) + 0x18);
                break;
            case 3:
                MEM_W(4, MEM_W(0, D_8007FE60)) = frame.call(wdc_pfs_num_files, MEM_W(0x14, MEM_W(0, D_8007FE60)) * 0x68 + S32(D_800AAC98), MEM_W(0, D_8007FE60) + 0x18, MEM_W(0, D_8007FE60) + 0x1C);
                break;
            case 5:
                MEM_W(4, MEM_W(0, D_8007FE60)) = frame.call(wdc_pfs_allocate_file, MEM_W(0x14, MEM_W(0, D_8007FE60)) * 0x68 + S32(D_800AAC98), MEM_HU(0x10, MEM_W(0, D_8007FE60)), MEM_W(0xc, MEM_W(0, D_8007FE60)), MEM_W(0x28, MEM_W(0, D_8007FE60)), MEM_W(0x2c, MEM_W(0, D_8007FE60)), MEM_W(0x20, MEM_W(0, D_8007FE60)), MEM_W(0, D_8007FE60) + 8);
                break;
            case 6:
            case 7:
                MEM_W(4, MEM_W(0, D_8007FE60)) = frame.call(wdc_pfs_read_write_file, MEM_W(0x14, MEM_W(0, D_8007FE60)) * 0x68 + S32(D_800AAC98), MEM_W(8, MEM_W(0, D_8007FE60)), MEM_BU(0x1b, MEM_W(0, D_8007FE60)), MEM_W(0x1c, MEM_W(0, D_8007FE60)), MEM_W(0x20, MEM_W(0, D_8007FE60)), MEM_W(0x34, MEM_W(0, D_8007FE60)));
                break;
            case 9:
                MEM_W(4, MEM_W(0, D_8007FE60)) = frame.call(func_800734D0, MEM_W(0x14, MEM_W(0, D_8007FE60)) * 0x68 + S32(D_800AAC98));
                break;
            case 8:
                temp_a2_2 = MEM_W(0x14, MEM_W(0, D_8007FE60));
                MEM_W(4, MEM_W(0, D_8007FE60)) = frame.call(wdc_motor_init, D_800AAAB0, S32(D_800AAC98) + temp_a2_2 * 0x68, temp_a2_2);
                break;
            default:
                frame.call(func_8006F63C, D_8009AD00);
                break;
            }
            frame.call(osSendMesg_recomp, MEM_W(0x3c, MEM_W(0, D_8007FE60)), 0, 0);
        } while (S32(frame.call(osRecvMesg_recomp, D_800DF940, D_8007FE60, 0)) != -1);
    }
    frame.call(func_8002AC60, 1, 0, 0, 0x60, D_8009AD20);
    frame.call(func_8004D968, D_800AAAD0);
    frame.call(osContStartQuery_recomp, D_800AAAB0);
    frame.call(osRecvMesg_recomp, D_800AAAB0, 0, 1);
    frame.call(osContGetQuery_recomp, D_800AAAD0);
    frame.call(func_8004D854, D_800AAAD0);
    frame.call(func_8004D450);
    result3 = frame.call(osSendMesg_recomp, D_8007FE44, 0, 0);
    if (result3 != -1) {
        goto loop_1;
    }
    frame.call(func_8003C8A8, D_8009AD34);
    goto loop_1;
}

extern "C" void func_8002CA3C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0, D_8007FE14) != 0) {
        frame.call(osRecvMesg_recomp, D_8007FE28, D_800AAAC8, 1);
        frame.call(func_8002C3F4, D_800B7400, (MEM_W(0, D_8007FE18) << 9) + S32(D_800B97E8));
        MEM_W(0, D_8007FE18) = (MEM_W(0, D_8007FE18) + 1) % 8;
        MEM_W(0, D_8007FE14) -= 1;
        const int32_t result1 = frame.call(osSendMesg_recomp, D_8007FE28, 0, 0);
        if (result1 == -1) {
            frame.call(func_8003C8A8, D_8009AD58);
        }
        ctx->r2 = 1;
        return;
    }
    ctx->r2 = 0;
}

extern "C" void func_8002CD34(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0, D_8007FE10) = 0;
    frame.call(osRecvMesg_recomp, D_8007FE44, D_800AAAC8, 1);
    frame.call(osSendMesg_recomp, D_800B7600, 0, 0);
    frame.call(osRecvMesg_recomp, D_8007FE28, D_800AAAC8, 1);
    frame.call(func_80074090, D_800B7620);
    frame.call(func_80073F80, D_800B7620);
    const int32_t result1 = frame.call(osSendMesg_recomp, D_8007FE28, 0, 0);
    if (result1 == -1) {
        frame.call(func_8003C8A8, D_8009AD7C);
    }
    const int32_t result2 = frame.call(osSendMesg_recomp, D_8007FE44, 0, 0);
    if (result2 == -1) {
        frame.call(func_8003C8A8, D_8009ADA0);
    }
}

extern "C" void func_8002CE10(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    uint32_t var_v1 = (U32(MEM_W(0, D_8007FE70)) - arg0) & ~0xF;
    MEM_W(0, D_8007FE70) = var_v1;
    if (U32(MEM_W(0, D_8007ED40)) >= var_v1) {
        frame.call(func_8006F63C, D_8009ADF0);
        var_v1 = U32(MEM_W(0, D_8007FE70));
    }
    ctx->r2 = S32(S32(var_v1));
}

extern "C" void func_8002CE70(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const uint32_t temp_v1 = U32(MEM_W(0, D_8007FE70)) - 0x10;
    MEM_W(0, D_8007FE70) = temp_v1;
    if (U32(MEM_W(0, D_8007ED40)) >= temp_v1) {
        frame.call(func_8006F63C, D_8009AE18);
    }
}

extern "C" void func_8002CEC8(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    uint32_t var_v1 = U32(MEM_W(0, D_8007FE70)) - 0x40;
    MEM_W(0, D_8007FE70) = var_v1;
    if (U32(MEM_W(0, D_8007ED40)) >= var_v1) {
        frame.call(func_8006F63C, D_8009AE3C);
        var_v1 = U32(MEM_W(0, D_8007FE70));
    }
    ++MEM_W(0, D_8007FE78);
    ctx->r2 = S32(S32(var_v1));
}

extern "C" void func_8002CF30(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    uint32_t var_a1 = U32(MEM_W(0, D_8007FE70)) - 0x40;
    MEM_W(0, D_8007FE70) = var_a1;
    if (U32(MEM_W(0, D_8007ED40)) >= var_a1) {
        frame.call(func_8006F63C, D_8009AE5C, var_a1);
        var_a1 = U32(MEM_W(0, D_8007FE70));
    }
    ++MEM_W(0, D_8007FE78);
    frame.call(func_8001A6E4, arg0, S32(var_a1));
    ctx->r2 = S32(S32(U32(MEM_W(0, D_8007FE70))));
}

extern "C" void func_8002CFB4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    uint32_t var_v1 = U32(MEM_W(0, D_8007FE70)) - (arg0 << 6);
    MEM_W(0, D_8007FE70) = var_v1;
    if (U32(MEM_W(0, D_8007ED40)) >= var_v1) {
        frame.call(func_8006F63C, D_8009AE7C, arg0);
        var_v1 = U32(MEM_W(0, D_8007FE70));
    }
    MEM_W(0, D_8007FE78) += arg0;
    ctx->r2 = S32(S32(var_v1));
}

extern "C" void func_8002D02C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const uint32_t temp_v1 = U32(MEM_W(0, D_8007FE70)) - 0x10;
    MEM_W(0, D_8007FE70) = temp_v1;
    if (U32(MEM_W(0, D_8007ED40)) >= temp_v1) {
        frame.call(func_8006F63C, D_8009AE9C);
    }
}

extern "C" void func_8002D084(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    uint32_t var_v1 = U32(MEM_W(0, D_8007FE70)) - 0x20;
    MEM_W(0, D_8007FE70) = var_v1;
    if (U32(MEM_W(0, D_8007ED40)) >= var_v1) {
        frame.call(func_8006F63C, D_8009AEC0);
        var_v1 = U32(MEM_W(0, D_8007FE70));
    }
    ctx->r2 = S32(S32(var_v1));
}

extern "C" void func_8002D0DC(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    uint32_t var_v1 = U32(MEM_W(0, D_8007FE70)) - 0x10;
    MEM_W(0, D_8007FE70) = var_v1;
    if (U32(MEM_W(0, D_8007ED40)) >= var_v1) {
        frame.call(func_8006F63C, D_8009AEE4);
        var_v1 = U32(MEM_W(0, D_8007FE70));
    }
    ctx->r2 = S32(S32(var_v1));
}

extern "C" void func_8002D134(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    const uint32_t temp_v1 = U32(MEM_W(0, D_8007FE70)) - ((arg0 + 1) & 0xFFFE) * 8;
    MEM_W(0, D_8007FE70) = temp_v1;
    if (U32(MEM_W(0, D_8007ED40)) >= temp_v1) {
        frame.call(func_8006F63C, D_8009AF04);
    }
}

extern "C" void func_8002D198(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    uint32_t var_v1 = U32(MEM_W(0, D_8007FE74)) - ((arg0 + 1) & 0xFFFE) * 8;
    MEM_W(0, D_8007FE74) = var_v1;
    if (U32(MEM_W(0, D_8007ED84)) >= var_v1) {
        frame.call(func_8006F63C, D_8009AF30);
        var_v1 = U32(MEM_W(0, D_8007FE74));
    }
    ctx->r2 = S32(S32(var_v1));
}

extern "C" void func_8002D1FC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_a3 = arg0 * 8;
    uint32_t var_v0 = (U32(MEM_W(0, D_8007FE70)) - temp_a3) & ~0xF;
    MEM_W(0, D_8007FE70) = var_v0;
    if (U32(MEM_W(0, D_8007ED40)) >= var_v0) {
        const int32_t sp18 = temp_a3;
        frame.call(func_8006F63C, D_8009AF5C, arg0, temp_a3);
        var_v0 = U32(MEM_W(0, D_8007FE70));
    }
    int32_t var_a2 = arg0 - 1;
    if (arg0 != 0) {
        int32_t var_v0_2 = var_v0 + (temp_a3 - 8);
        do {
            MEM_W(0, var_v0_2) = var_a2 * 0x10 + arg1;
            var_v0_2 -= 8;
            var_a2 -= 1;
        } while (var_a2 != 0);
    }
    ctx->r2 = S32(S32(var_v0));
}

extern "C" void func_8002D2B0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    uint32_t var_v1 = U32(MEM_W(0, D_8007FE70)) - 0x10;
    MEM_W(0, D_8007FE70) = var_v1;
    if (U32(MEM_W(0, D_8007ED40)) >= var_v1) {
        frame.call(func_8006F63C, D_8009AF88, D_8007FE70);
        var_v1 = U32(MEM_W(0, D_8007FE70));
    }
    MEM_W(0, S32(var_v1)) = arg0;
    ctx->r2 = S32(S32(U32(MEM_W(0, D_8007FE70))));
}

extern "C" void func_8002D314(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    uint32_t var_v1 = U32(MEM_W(0, D_8007FE70)) - 0x10;
    MEM_W(0, D_8007FE70) = var_v1;
    if (U32(MEM_W(0, D_8007ED40)) >= var_v1) {
        frame.call(func_8006F63C, D_8009AFB0, D_8007FE70);
        var_v1 = U32(MEM_W(0, D_8007FE70));
    }
    MEM_W(0, S32(var_v1)) = arg0;
    ctx->r2 = S32(S32(U32(MEM_W(0, D_8007FE70))));
}

extern "C" void func_8002D378(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    uint32_t var_v1 = U32(MEM_W(0, D_8007FE70)) - 0x10;
    MEM_W(0, D_8007FE70) = var_v1;
    if (U32(MEM_W(0, D_8007ED40)) >= var_v1) {
        frame.call(func_8006F63C, D_8009AFDC, D_8007FE70);
        var_v1 = U32(MEM_W(0, D_8007FE70));
    }
    MEM_W(0, S32(var_v1)) = arg0;
    ctx->r2 = S32(S32(U32(MEM_W(0, D_8007FE70))));
}

extern "C" void func_8002D3DC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    uint32_t var_v1 = U32(MEM_W(0, D_8007FE70)) - 0x10;
    MEM_W(0, D_8007FE70) = var_v1;
    if (U32(MEM_W(0, D_8007ED40)) >= var_v1) {
        frame.call(func_8006F63C, D_8009B008, D_8007FE70);
        var_v1 = U32(MEM_W(0, D_8007FE70));
    }
    MEM_W(0, S32(var_v1)) = arg0;
    ctx->r2 = S32(S32(U32(MEM_W(0, D_8007FE70))));
}

extern "C" void func_8002D440(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_a3 = arg0 * 0x30;
    uint32_t var_v0 = (U32(MEM_W(0, D_8007FE70)) - temp_a3) & ~0xF;
    MEM_W(0, D_8007FE70) = var_v0;
    if (U32(MEM_W(0, D_8007ED40)) >= var_v0) {
        const int32_t sp18 = temp_a3;
        frame.call(func_8006F63C, D_8009B034, arg0, temp_a3);
        var_v0 = U32(MEM_W(0, D_8007FE70));
    }
    int32_t var_a2 = arg0 - 1;
    if (arg0 != 0) {
        int32_t var_v0_2 = var_v0 + (temp_a3 - 0x30);
        do {
            MEM_W(4, var_v0_2) = arg1;
            var_v0_2 -= 0x30;
            var_a2 -= 1;
        } while (var_a2 != 0);
    }
}

extern "C" void func_8002D4F4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    uint32_t var_v1 = U32(MEM_W(0, D_8007FE70)) - 0x30;
    MEM_W(0, D_8007FE70) = var_v1;
    if (U32(MEM_W(0, D_8007ED40)) >= var_v1) {
        frame.call(func_8006F63C, D_8009B060, D_8007FE70);
        var_v1 = U32(MEM_W(0, D_8007FE70));
    }
    MEM_W(4, S32(var_v1)) = arg0;
    ctx->r2 = S32(S32(U32(MEM_W(0, D_8007FE70))));
}

extern "C" void func_8002D558(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    uint32_t var_v1 = U32(MEM_W(0, D_8007FE74)) - (arg0 << 6);
    MEM_W(0, D_8007FE74) = var_v1;
    if (U32(MEM_W(0, D_8007ED84)) >= var_v1) {
        frame.call(func_8006F63C, D_8009B088);
        var_v1 = U32(MEM_W(0, D_8007FE74));
    }
    ctx->r2 = S32(S32(var_v1));
}

extern "C" void func_8002D5B4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    uint32_t var_v1 = U32(MEM_W(0, D_8007FE74)) - arg0 * 0x50;
    MEM_W(0, D_8007FE74) = var_v1;
    if (U32(MEM_W(0, D_8007ED84)) >= var_v1) {
        frame.call(func_8006F63C, D_8009B0B0);
        var_v1 = U32(MEM_W(0, D_8007FE74));
    }
    ctx->r2 = S32(S32(var_v1));
}

extern "C" void func_8002D618(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    uint32_t var_v1 = U32(MEM_W(0, D_8007FE74)) - 0x10;
    MEM_W(0, D_8007FE74) = var_v1;
    if (U32(MEM_W(0, D_8007ED84)) >= var_v1) {
        frame.call(func_8006F63C, D_8009B0D8);
        var_v1 = U32(MEM_W(0, D_8007FE74));
    }
    ctx->r2 = S32(S32(var_v1));
}

extern "C" void func_8002D670(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    uint32_t var_v1 = U32(MEM_W(0, D_8007FE70)) - arg0 * 0x10;
    MEM_W(0, D_8007FE70) = var_v1;
    if (U32(MEM_W(0, D_8007ED40)) >= var_v1) {
        frame.call(func_8006F63C, D_8009B0FC);
        var_v1 = U32(MEM_W(0, D_8007FE70));
    }
    ctx->r2 = S32(S32(var_v1));
}

extern "C" void func_8002D6CC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    uint32_t var_v1 = U32(MEM_W(0, D_8007FE70)) - ((arg0 + 7) & 0xFFF8) * 4;
    MEM_W(0, D_8007FE70) = var_v1;
    if (U32(MEM_W(0, D_8007ED40)) >= var_v1) {
        frame.call(func_8006F63C, D_8009B128);
        var_v1 = U32(MEM_W(0, D_8007FE70));
    }
    ctx->r2 = S32(S32(var_v1));
}

extern "C" void func_8002D730(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(0, D_8007FE78) = 0;
    MEM_W(0, D_8007FE70) = (MEM_W(0, D_8007ED54) * 8 + MEM_W(0, D_8007ED50)) & ~0xF;
}

extern "C" void func_8002D768(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(0, D_8007FE74) = (MEM_W(0, S32(D_800B3830) + MEM_W(0, D_8007ED94) * 4) + MEM_W(0, D_8007ED90) * 8) & ~0xF;
}

extern "C" void func_8002D7B0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t temp_a1 = 0, var_a0 = 0;
    var_a0 = arg0;
    temp_a1 = arg1 + var_a0;
loop_2:;
    if (var_a0 != temp_a1) {
        var_a0 += 0x10;
        goto loop_2;
    }
}

extern "C" void func_8002D7D0(uint8_t* rdram, recomp_context* ctx) {
}

extern "C" void func_8002D890(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0x20, arg0) = arg1;
    MEM_W(4, MEM_W(0x18, arg0)) = arg1;
}

extern "C" void func_8002D8A4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    int32_t result1 = 0, temp_v0 = 0, var_v0 = 0;
    temp_v0 = MEM_W(8, arg0);
    switch (temp_v0) {
    case 0:
        var_v0 = ((MEM_W(0xc, arg0) + 0xF) >> 4) * 8;
        break;
    case 1:
        var_v0 = ((MEM_W(0xc, arg0) + 7) >> 3) * 8;
        break;
    default:
    case 2:
        var_v0 = ((MEM_W(0xc, arg0) + 3) >> 2) * 8;
        break;
    }
    result1 = frame.call(func_8003C9DC, MEM_W(0x10, arg0) * var_v0);
    frame.call(func_8002D890, arg0, result1);
}

extern "C" void func_8002D944(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80002200, MEM_W(0x20, arg0), MEM_W(0, arg0), 0);
}

extern "C" void func_8002D970(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8002D8A4, arg0);
    frame.call(func_8002D944, arg0);
}

extern "C" void func_8002DAD0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const int32_t arg6 = MEM_W(0x18, ctx->r29);
    const int32_t arg7 = MEM_W(0x1c, ctx->r29);
    const Frame frame(rdram, ctx, 0x18);
    int32_t var_v1 = MEM_W(0, D_8007ED84);
    if (MEM_W(0, D_8007FE88) != var_v1 || MEM_W(0, D_8007FE8C) != MEM_W(0x14, arg0)) {
        MEM_W(0, D_8007ED84) = var_v1 + 8;
        MEM_W(0, var_v1) = 0x0E000000;
        MEM_W(4, var_v1) = MEM_W(0x14, arg0) & 0xFFFFFF;
        MEM_W(0, D_8007FE8C) = MEM_W(0x14, arg0);
        var_v1 = MEM_W(0, D_8007ED84);
    }
    if (MEM_W(0, D_8007FE88) != var_v1 || MEM_W(0, D_8007FE90) != MEM_W(0x18, arg0)) {
        MEM_W(0, D_8007ED84) = var_v1 + 8;
        MEM_W(0, var_v1) = 0x0E000000;
        MEM_W(4, var_v1) = MEM_W(0x18, arg0) & 0xFFFFFF;
        MEM_W(0, D_8007FE90) = MEM_W(0x18, arg0);
        var_v1 = MEM_W(0, D_8007ED84);
    }
    if (MEM_W(0, D_8007FE88) != var_v1 || MEM_W(0, D_8007FE94) != MEM_W(0x1c, arg0)) {
        MEM_W(0, D_8007ED84) = var_v1 + 8;
        MEM_W(0, var_v1) = 0x0E000000;
        MEM_W(4, var_v1) = MEM_W(0x1c, arg0) & 0xFFFFFF;
        MEM_W(0, D_8007FE94) = MEM_W(0x1c, arg0);
        var_v1 = MEM_W(0, D_8007ED84);
    }
    if (MEM_W(0, D_8007FE88) != var_v1) {
        MEM_W(0, D_8007ED84) = var_v1 + 8;
        MEM_W(4, var_v1) = S32(D_8007FE98) & 0xFFFFFF;
        MEM_W(0, var_v1) = 0x0E000000;
    }
    const int32_t temp_v0 = frame.call(func_8002D198, 4);
    const int32_t temp_v1 = MEM_W(0, D_8007ED84);
    MEM_W(0, D_8007ED84) = temp_v1 + 8;
    MEM_W(0, temp_v1) = 0x0E000000;
    MEM_W(4, temp_v1) = temp_v0 & 0xFFFFFF;
    const int32_t temp_t8 = arg1 << (MEM_W(0, D_8007FE80) + 2);
    const int32_t temp_t7 = arg2 << (MEM_W(0, D_8007FE84) + 2);
    arg1 = temp_t8;
    arg2 = temp_t7;
    MEM_W(0, temp_v0) = ((((((arg5 << MEM_W(0, D_8007FE80)) * arg7) >> 6) + temp_t8) & 0xFFF) << 0xC) | 0xE4000000 | (((((arg6 << MEM_W(0, D_8007FE84)) * arg7) >> 6) + temp_t7) & 0xFFF);
    MEM_W(4, temp_v0) = ((arg1 & 0xFFF) << 0xC) | (arg2 & 0xFFF);
    MEM_W(8, temp_v0) = 0xE1000000;
    MEM_W(0xc, temp_v0) = (arg3 << 0x14) | (((arg4 + arg6) * 0x10 - 1) & 0xFFFF);
    MEM_W(0x10, temp_v0) = 0xF1000000;
    MEM_W(0x14, temp_v0) = (1 << (9 - MEM_W(0, D_8007FE80)) << 0x10) | ((-1 << (9 - MEM_W(0, D_8007FE84))) & 0xFFFF);
    MEM_W(0x18, temp_v0) = 0xDF000000;
    MEM_W(0x1c, temp_v0) = 0;
    MEM_W(0, D_8007FE88) = MEM_W(0, D_8007ED84);
}

extern "C" void func_8002DD48(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_8002DAD0, arg0, arg1, arg2, 0, 0, MEM_W(0xc, arg0), MEM_W(0x10, arg0), arg3);
}

extern "C" void func_8002DD88(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    arg0 = 0;
    const int32_t temp_v1 = MEM_W(0, D_8007ED84);
    MEM_W(0, D_8007ED84) = temp_v1 + 8;
    MEM_W(0, temp_v1) = 0x0E000000;
    MEM_W(4, temp_v1) = S32(D_8007FEB0) & 0xFFFFFF;
}

extern "C" void func_8002DDC8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const float arg4 = std::bit_cast<float>(S32(MEM_W(0x10, ctx->r29)));
    const Frame frame(rdram, ctx, 0x68);
    float var_f20 = 0;
    int32_t var_v0 = 0, var_s0 = 0, var_v0_2 = 0;
    if (MEM_W(0, D_80080640) != 0) {
        var_s0 = 4;
    } else {
        var_s0 = 7;
    }
    const int32_t temp_s2 = var_s0 * 3 + arg2;
    frame.call(func_8002E01C, arg0, arg1 + 0x330, temp_s2, arg3);
    frame.call(func_8002E01C, arg0, arg1 + 0x340, temp_s2 + MEM_W(0x168, arg1) + var_s0 * 2 - 3, arg3);
    int32_t var_s1 = 0;
    if (load_float(rdram, D_8009B150) < arg4) {
        var_f20 = load_float(rdram, D_8009B154);
    } else {
        var_f20 = arg4 * 100.0f;
    }
    if (MEM_W(0, D_80080640) != 0) {
        var_v0 = S32(D_80080D40);
    } else {
        var_v0 = S32(D_80080D24);
    }
    const float temp_f24 = load_float(rdram, D_8009B158);
    int32_t var_s0_2 = TRUNC_W_S(var_f20);
    const float temp_f22 = load_float(rdram, D_8009B15C);
    int32_t var_s2 = var_v0;
    do {
        const int32_t temp_v0 = var_s0_2;
        if (var_s1 == 0xC) {
            var_f20 *= temp_f22;
            var_s0_2 = TRUNC_W_S(var_f20);
            var_v0_2 = temp_v0 - var_s0_2 * 6;
        } else {
            var_f20 *= temp_f24;
            var_s0_2 = TRUNC_W_S(var_f20);
            var_v0_2 = temp_v0 - var_s0_2 * 0xA;
        }
        const int32_t temp_v1 = S32(D_800805A0) + var_v0_2 * 8;
        frame.call(func_8002DAD0, arg0, MEM_W(0, var_s2) + arg2, arg3, MEM_W(0, temp_v1), MEM_W(4, temp_v1), 0xA, 0xB, 0x100);
        var_s1 += 4;
        var_s2 += 4;
    } while (var_s1 != 0x1C);
}

extern "C" void func_8002DFD0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t var_v0 = MEM_W(0, arg0);
    int32_t var_v1 = 2;
    int32_t var_a0 = arg0 + 4;
    if (var_v0 != 0) {
        do {
            if (var_v0 == 1) {
                var_v1 += 2;
            } else {
                var_v1 = var_v1 + MEM_W(8, var_v0) - 2;
            }
            var_v0 = MEM_W(0, var_a0);
            var_a0 += 4;
        } while (var_v0 != 0);
    }
    ctx->r2 = var_v1;
}

extern "C" void func_8002E01C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x48);
    int32_t var_s1 = arg2;
    const int32_t sp40 = var_s1 - 2;
    int32_t var_s0 = MEM_W(0, arg1);
    int32_t var_s2 = arg1 + 4;
    if (var_s0 != 0) {
        do {
            if (var_s0 == 1) {
                var_s1 += 2;
            } else {
                frame.call(func_8002DAD0, arg0, var_s1, arg3, MEM_W(0, var_s0), MEM_W(4, var_s0), MEM_W(8, var_s0), MEM_W(0xc, var_s0), 0x100);
                var_s1 = var_s1 + MEM_W(8, var_s0) - 2;
            }
            var_s0 = MEM_W(0, var_s2);
            var_s2 += 4;
        } while (var_s0 != 0);
    }
}

extern "C" void func_8002E0F0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    const int32_t result1 = frame.call(func_8002DFD0, arg1);
    frame.call(func_8002E01C, arg0, arg1, arg2 - (result1 >> 1), arg3);
}

extern "C" void func_8002FA98(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8002D970, D_800803D8);
    frame.call(func_8002D970, D_80080440);
    frame.call(func_8002D970, D_800804A8);
    frame.call(func_8002D970, D_80080510);
    frame.call(func_8002D970, D_80080578);
    frame.call(func_8002D970, D_80080308);
    frame.call(func_8002D970, D_80080370);
    frame.call(func_8002D970, D_80080030);
    if (MEM_W(0, D_800923E4) == 1) {
        MEM_W(0, S32(D_800801D0)) = 0x999450;
        MEM_W(4, S32(D_800801D0)) = 0x999A00;
        MEM_W(0, S32(D_80080238)) = 0x999A00;
        MEM_W(4, S32(D_80080238)) = 0x999F30;
    } else {
        MEM_W(0, S32(D_800801D0)) = 0x998990;
        MEM_W(4, S32(D_800801D0)) = 0x998F30;
        MEM_W(0, S32(D_80080238)) = 0x998F30;
        MEM_W(4, S32(D_80080238)) = 0x999450;
    }
    frame.call(func_8002D970, D_800801D0);
    frame.call(func_8002D970, D_80080238);
    if (MEM_BU(0, D_80099980) == 0x4B) {
        MEM_W(0, S32(D_80080098)) = 0x998610;
        MEM_W(4, S32(D_80080098)) = 0x998650;
        MEM_W(0, S32(D_80080100)) = 0x998690;
        MEM_W(4, S32(D_80080100)) = 0x998710;
        MEM_W(0, S32(D_80080168)) = 0x998790;
        MEM_W(4, S32(D_80080168)) = 0x998820;
    } else {
        MEM_W(0, S32(D_80080098)) = 0x998650;
        MEM_W(4, S32(D_80080098)) = 0x998690;
        MEM_W(0, S32(D_80080100)) = 0x998710;
        MEM_W(4, S32(D_80080100)) = 0x998790;
        MEM_W(0, S32(D_80080168)) = 0x998820;
        MEM_W(4, S32(D_80080168)) = 0x9988B0;
    }
    frame.call(func_8002D970, D_80080098);
    frame.call(func_8002D970, D_80080100);
    frame.call(func_8002D970, D_80080168);
    frame.call(func_8002D890, D_800802A0, D_80090120);
}

extern "C" void func_8002FCC0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t var_v1 = 0;
    if (MEM_W(0x2ec, arg0) != 0) {
        var_v1 = MEM_W(0x2f0, arg0);
    } else {
        var_v1 = MEM_W(0x2e8, arg0);
    }
    ctx->r2 = var_v1;
}

extern "C" void func_8002FCF0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t temp_v0 = MEM_W(0, arg0);
    if (temp_v0 != 0) {
        MEM_W(0, arg0) = temp_v0 + arg1;
    }
}

extern "C" void func_8002FD08(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0, arg0) += arg1;
}

extern "C" void func_8002FD1C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t temp_t7 = 0, var_a0 = 0;
    var_a0 = arg0;
    if (var_a0 != 0) {
loop_2:;
        temp_t7 = (U32(MEM_W(0, var_a0)) >> 0x18) & 0xFF;
        if (temp_t7 == 4) {
block_6:;
            MEM_W(4, var_a0) += arg1;
block_7:;
            var_a0 += 8;
            goto loop_2;
        }
        if (temp_t7 != 0xB8 && temp_t7 != 0xDF) {
            if (temp_t7 == 0xFD) {
                goto block_6;
            }
            goto block_7;
        }
    }
}

extern "C" void func_8002FD78(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x28);
    if (arg0 != 0) {
        int32_t var_s0 = 0;
        if (arg2 > 0) {
            do {
                frame.call(func_8002FCF0, arg0 + var_s0 * 4, arg1);
                ++var_s0;
            } while (var_s0 != arg2);
        }
    }
}

extern "C" void func_8002FDE4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x30);
    if (arg0 != 0) {
        int32_t var_s0 = 0;
        if (arg2 > 0) {
            int32_t var_s1 = arg0;
            do {
                frame.call(func_8002FCF0, var_s0 * 4 + arg0, arg1);
                frame.call(func_8002FD1C, MEM_W(0, var_s1), arg1);
                ++var_s0;
                var_s1 += 4;
            } while (var_s0 != arg2);
        }
    }
}

extern "C" void func_8002FE70(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_8002FD08, arg0 + 8, arg1);
    frame.call(func_8002FD08, arg0, arg1);
    frame.call(func_8002FD08, arg0 + 0x18, arg1);
    frame.call(func_8002FD08, arg0 + 0x20, arg1);
    frame.call(func_8002FD08, arg0 + 0x10, arg1);
}

extern "C" void func_8002FED8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    if (arg0 != 0) {
        frame.call(func_8002FD08, arg0, arg1);
        frame.call(func_8002FE70, MEM_W(0, arg0), arg1);
    }
}

extern "C" void func_8002FF20(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8001AA70, arg0);
}

extern "C" void func_8002FF40(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    frame.call(func_8001AA70, arg0 + 0x14);
    frame.call(func_8001AA70, arg0 + 0x5E4);
    frame.call(func_8001AA70, arg0 + 0x54);
    int32_t var_s1 = 0;
    int32_t var_s0 = arg0;
    int32_t var_s2 = arg0 + 0x94;
    do {
        MEM_W(0x110, var_s0) = arg0;
        frame.call(func_8002FF20, var_s2);
        var_s1 += 0x84;
        var_s0 += 0x84;
        var_s2 += 0x84;
    } while (var_s1 != 0x210);
    MEM_W(0xb68, arg0) = 0;
    MEM_B(0x189c, arg0) &= 0xFFFE;
}

extern "C" void func_8002FFD4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0x70, arg0) = 0;
    MEM_W(0x74, arg0) = 0;
    MEM_W(0x78, arg0) = 0;
}

extern "C" void func_8002FFE8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0x40, arg0) = 0;
    MEM_W(0x44, arg0) = 0;
    MEM_W(0x48, arg0) = 0;
    MEM_W(0x4c, arg0) = 0;
    MEM_W(0x50, arg0) = 0;
    MEM_W(0x54, arg0) = 0;
    MEM_W(0x58, arg0) = 0;
    MEM_W(0x5c, arg0) = 0;
    MEM_W(0x60, arg0) = 0;
    MEM_W(0x64, arg0) = 0;
    MEM_W(0x68, arg0) = 0;
    MEM_W(0x6c, arg0) = 0;
    MEM_W(0x80, arg0) = 0;
    frame.call(func_8002FFD4, arg0);
}
