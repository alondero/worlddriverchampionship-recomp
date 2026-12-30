#include "drafts.h"

extern "C" void wdc_pfs_is_plug(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x40);
    int32_t temp_t4 = 0, temp_t5 = 0, temp_t5_2 = 0;
    MEM_W(0, frame.local(0x3C)) = 0;
    MEM_B(0, frame.local(0x1F)) = 0;
    MEM_W(0, frame.local(0x18)) = 3;
    frame.call(sdk_osSiGetAccess);
    do {
        frame.call(sdk_osPfsRequestData, 0);
        MEM_W(0, frame.local(0x3C)) = frame.call(sdk_osSiRawStartDma, 1, D_800E24E0);
        frame.call(osRecvMesg_recomp, arg0, S32(frame.local(0x38)), 1);
        MEM_W(0, frame.local(0x3C)) = frame.call(sdk_osSiRawStartDma, 0, D_800E24E0);
        frame.call(osRecvMesg_recomp, arg0, S32(frame.local(0x38)), 1);
        frame.call(sdk_osPfsGetInitData, S32(frame.local(0x37)), S32(frame.local(0x24)));
        MEM_W(0, frame.local(0x20)) = 0;
        if (MEM_BU(0, D_800DFE01) > 0) {
loop_2:;
            if (!(MEM_BU(0x26, frame.local(0) + MEM_W(0, frame.local(0x20)) * 4) & 4)) {
                MEM_W(0, frame.local(0x18)) -= 1;
            } else {
                temp_t5 = MEM_W(0, frame.local(0x20)) + 1;
                MEM_W(0, frame.local(0x20)) = temp_t5;
                if (temp_t5 < MEM_BU(0, D_800DFE01)) {
                    goto loop_2;
                }
            }
        }
        if (MEM_BU(0, D_800DFE01) == MEM_W(0, frame.local(0x20))) {
            MEM_W(0, frame.local(0x18)) = 0;
        }
    } while (MEM_W(0, frame.local(0x18)) > 0);
    MEM_W(0, frame.local(0x20)) = 0;
    if (MEM_BU(0, D_800DFE01) > 0) {
        do {
            temp_t4 = S32(S32(frame.local(0x24)) + MEM_W(0, frame.local(0x20)) * 4);
            if (MEM_BU(3, temp_t4) == 0 && MEM_BU(2, temp_t4) & 1) {
                MEM_B(0, frame.local(0x1F)) |= 1 << MEM_W(0, frame.local(0x20));
            }
            temp_t5_2 = MEM_W(0, frame.local(0x20)) + 1;
            MEM_W(0, frame.local(0x20)) = temp_t5_2;
        } while (temp_t5_2 < MEM_BU(0, D_800DFE01));
    }
    frame.call(sdk_osSiRelAccess);
    MEM_B(0, arg1) = MEM_BU(0, frame.local(0x1F));
}

extern "C" void osPiReadIo_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(sdk_osPiGetAccess);
    const int32_t temp_s0 = frame.call(sdk_osPiRawReadIo, arg0, arg1);
    frame.call(sdk_osPiRelAccess);
}

extern "C" void wdc_ai_set_buffer(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    int32_t sp1C = arg0;
    if (MEM_BU(0, D_80099E40) != 0) {
        sp1C = arg0 - 0x2000;
    }
    if (!((arg0 + arg1) & 0x1FFF)) {
        MEM_B(0, D_80099E40) = 1;
    } else {
        MEM_B(0, D_80099E40) = 0;
    }
    if (S32(frame.call(sdk_osAiDeviceBusy, arg0, arg1)) != 0) {
        ctx->r2 = -1;
        return;
    }
    MEM_W(0, S32(0xA4500000)) = frame.call(osVirtualToPhysical_recomp, sp1C);
    MEM_W(0, S32(0xA4500004)) = arg1;
    ctx->r2 = 0;
}

extern "C" void sdk_osDequeueThread(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t var_a2 = 0, var_a3 = 0;
    var_a2 = arg0;
    var_a3 = MEM_W(0, var_a2);
    if (var_a3 != 0) {
loop_1:;
        if (var_a3 == arg1) {
            MEM_W(0, var_a2) = MEM_W(0, arg1);
            return;
        }
        var_a2 = var_a3;
        var_a3 = MEM_W(0, var_a2);
        if (var_a3 == 0) {
        } else {
            goto loop_1;
        }
    }
}

extern "C" void sdk_osSiRawStartDma(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    if (S32(frame.call(sdk_osSiDeviceBusy)) != 0) {
        ctx->r2 = -1;
        return;
    }
    if (arg0 == 1) {
        frame.call(osWritebackDCache_recomp, arg1, 0x40);
    }
    MEM_W(0, S32(0xA4800000)) = frame.call(osVirtualToPhysical_recomp, arg1);
    if (arg0 == 0) {
        MEM_W(0, S32(0xA4800004)) = 0x1FC007C0;
    } else {
        MEM_W(0, S32(0xA4800010)) = 0x1FC007C0;
    }
    if (arg0 == 0) {
        frame.call(osInvalDCache_recomp, arg1, 0x40);
    }
    ctx->r2 = 0;
}

extern "C" void osGetTime_recomp(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    const int32_t temp_s0 = frame.call(__osDisableInt_recomp);
    const int32_t sp34 = frame.call(wdc_get_count);
    const int32_t sp30 = sp34 - MEM_W(0, D_800E2568);
    const uint32_t sp2C = U32(MEM_W(0, D_800E2564));
    const int32_t sp28 = MEM_W(0, D_800E2560);
    frame.call(__osRestoreInt_recomp, temp_s0);
    ctx->r3 = S32(sp30 + sp2C);
    ctx->r2 = S32((sp30 + sp2C < sp2C) + sp28);
}

extern "C" void osSetTimer_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const int32_t arg6 = MEM_W(0x18, ctx->r29);
    const int32_t arg7 = MEM_W(0x1c, ctx->r29);
    const Frame frame(rdram, ctx, 0x20);
    MEM_W(0, arg0) = 0;
    MEM_W(4, arg0) = 0;
    MEM_W(0xc, arg0) = arg5;
    MEM_W(8, arg0) = arg4;
    if (arg2 != 0 || arg3 != 0) {
        MEM_W(0x10, arg0) = arg2;
        MEM_W(0x14, arg0) = arg3;
    } else {
        MEM_W(0x10, arg0) = arg4;
        MEM_W(0x14, arg0) = arg5;
    }
    MEM_W(0x18, arg0) = arg6;
    MEM_W(0x1c, arg0) = arg7;
    const int32_t temp_ret = frame.call(sdk_osInsertTimer, arg0);
    const uint32_t temp_v1 = U32(ctx->r3);
    const int32_t sp18 = temp_ret;
    const uint32_t sp1C = temp_v1;
    if (MEM_W(0, MEM_W(0, D_80099F10)) == arg0) {
        frame.call(osSetTime_recomp, sp18, S32(sp1C));
    }
}

extern "C" void osJamMesg_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x28);
    int32_t result1 = 0, temp_s0 = 0, temp_t7 = 0;
    temp_s0 = frame.call(__osDisableInt_recomp);
    if (MEM_W(8, arg0) >= MEM_W(0x10, arg0)) {
loop_1:;
        if (arg2 == 1) {
            MEM_H(0x10, MEM_W(0, D_80099E60)) = 8;
            frame.call(sdk_osEnqueueAndYield, arg0 + 4);
            if (MEM_W(8, arg0) < MEM_W(0x10, arg0)) {
                goto block_5;
            }
            goto loop_1;
        }
        frame.call(__osRestoreInt_recomp, temp_s0);
        ctx->r2 = -1;
        return;
    }
block_5:;
    temp_t7 = MEM_W(0x10, arg0);
    MEM_W(0xc, arg0) = (MEM_W(0xc, arg0) + temp_t7 - 1) % temp_t7;
    MEM_W(0, MEM_W(0x14, arg0) + MEM_W(0xc, arg0) * 4) = arg1;
    ++MEM_W(8, arg0);
    if (MEM_W(0, MEM_W(0, arg0)) != 0) {
        result1 = frame.call(sdk_osPopThread, arg0);
        frame.call(osStartThread_recomp, result1);
    }
    frame.call(__osRestoreInt_recomp, temp_s0);
    ctx->r2 = 0;
}

extern "C" void osSetTime_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t sp1C = frame.call(__osDisableInt_recomp);
    MEM_W(0, D_800E2570) = frame.call(wdc_get_count);
    const uint32_t temp_t3 = MEM_W(0, D_800E2570) + arg1;
    const int32_t sp20 = (temp_t3 < U32(arg1)) + arg0;
    const uint32_t sp24 = temp_t3;
    frame.call(sdk_osSetCompare, S32(temp_t3));
    frame.call(__osRestoreInt_recomp, sp1C);
}

extern "C" void osGetThreadPri_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t var_a0 = arg0;
    if (var_a0 == 0) {
        var_a0 = MEM_W(0, D_80099E60);
    }
    ctx->r2 = MEM_W(4, var_a0);
}

extern "C" void sdk_osSetFpcCsr(uint8_t* rdram, recomp_context* ctx) {
}

extern "C" void osVirtualToPhysical_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    if (U32(arg0) >= 0x80000000U && U32(arg0) < 0xA0000000U) {
        ctx->r2 = arg0 & 0x1FFFFFFF;
        return;
    }
    if (U32(arg0) >= 0xA0000000U && U32(arg0) < 0xC0000000U) {
        ctx->r2 = arg0 & 0x1FFFFFFF;
        return;
    }
    ctx->r2 = frame.call(sdk_osProbeTLB, arg0);
}

extern "C" void sdk_osSpRawStartDma(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    if (S32(frame.call(sdk_osSpDeviceBusy)) != 0) {
        ctx->r2 = -1;
        return;
    }
    MEM_W(0, S32(0xA4040000)) = arg1;
    MEM_W(0, S32(0xA4040004)) = frame.call(osVirtualToPhysical_recomp, arg2);
    if (arg0 == 0) {
        MEM_W(0, S32(0xA404000C)) = arg3 - 1;
    } else {
        MEM_W(0, S32(0xA4040008)) = arg3 - 1;
    }
    ctx->r2 = 0;
}

extern "C" void wdc_pak_status(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(0, frame.local(0x24)) = 0;
    frame.call(sdk_osPfsRequestOneChannel, arg1);
    MEM_W(0, frame.local(0x24)) = frame.call(sdk_osSiRawStartDma, 1, D_800E24E0);
    frame.call(osRecvMesg_recomp, arg0, S32(frame.local(0x20)), 1);
    MEM_W(0, frame.local(0x24)) = frame.call(sdk_osSiRawStartDma, 0, D_800E24E0);
    frame.call(osRecvMesg_recomp, arg0, S32(frame.local(0x20)), 1);
    frame.call(sdk_osPfsGetOneChannelData, arg1, S32(frame.local(0x1C)));
    if (MEM_BU(0, frame.local(0x1E)) & 1 && MEM_BU(0, frame.local(0x1E)) & 2) {
        ctx->r2 = 2;
        return;
    }
    if (MEM_BU(0, frame.local(0x1F)) != 0 || !(MEM_BU(0, frame.local(0x1E)) & 1)) {
        ctx->r2 = 1;
        return;
    }
    if (MEM_BU(0, frame.local(0x1E)) & 4) {
        ctx->r2 = 4;
        return;
    }
    ctx->r2 = MEM_W(0, frame.local(0x24));
}
