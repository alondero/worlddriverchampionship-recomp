#include "drafts.h"

extern "C" void osCreatePiManager_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x30);
    if (MEM_W(0, D_80099DE0) == 0) {
        frame.call(osCreateMesgQueue_recomp, arg1, arg2, arg3);
        frame.call(osCreateMesgQueue_recomp, D_800E2220, D_800E2238, 1);
        if (MEM_W(0, D_80099F20) == 0) {
            frame.call(sdk_osPiCreateAccessQueue);
        }
        frame.call(wdc_set_event, 8, D_800E2220, 0x22222222);
        int32_t sp28 = -1;
        const int32_t sp24 = frame.call(osGetThreadPri_recomp, 0);
        if (sp24 < arg0) {
            sp28 = sp24;
            frame.call(osSetThreadPri_recomp, 0, arg0);
        }
        const int32_t temp_v0 = frame.call(__osDisableInt_recomp);
        MEM_W(0, D_80099DE0) = 1;
        MEM_W(0, D_80099DE4) = S32(D_800E1070);
        MEM_W(0, D_80099DEC) = S32(D_800E2220);
        MEM_W(0, D_80099DE8) = arg1;
        const int32_t sp2C = temp_v0;
        MEM_W(0, D_80099DF0) = S32(D_800E2688);
        MEM_W(0, D_80099DF4) = S32(0x80076830);
        MEM_W(0, D_80099DF8) = S32(0x80076910);
        frame.call(osCreateThread_recomp, D_800E1070, 0, S32(0x80076b40), D_80099DE0, S32(D_800E1220) + 0x1000, arg0);
        frame.call(osStartThread_recomp, D_800E1070);
        frame.call(__osRestoreInt_recomp, sp2C);
        if (sp28 != -1) {
            frame.call(osSetThreadPri_recomp, 0, sp28);
        }
    }
}

extern "C" void osSetThreadPri_recomp(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_s0 = frame.call(__osDisableInt_recomp);
    if (arg0 == 0) {
        arg0 = MEM_W(0, D_80099E60);
    }
    if (MEM_W(4, arg0) != arg1) {
        MEM_W(4, arg0) = arg1;
        if (arg0 != MEM_W(0, D_80099E60) && MEM_HU(0x10, arg0) != 1) {
            frame.call(sdk_osDequeueThread, MEM_W(8, arg0), arg0);
            frame.call(sdk_osEnqueueThread, MEM_W(8, arg0), arg0);
        }
        if (MEM_W(4, MEM_W(0, D_80099E60)) < MEM_W(4, MEM_W(0, D_80099E58))) {
            MEM_H(0x10, MEM_W(0, D_80099E60)) = 2;
            frame.call(sdk_osEnqueueAndYield, D_80099E58);
        }
    }
    frame.call(__osRestoreInt_recomp, temp_s0);
}

extern "C" void __osInitialize_common_recomp(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    MEM_W(0, frame.local(0x30)) = 0;
    MEM_W(0, D_800E2240) = 1;
    const int32_t result1 = frame.call(sdk_osGetSR);
    frame.call(sdk_osSetSR, result1 | 0x20000000);
    frame.call(sdk_osSetFpcCsr, 0x01000800);
    if (S32(frame.call(sdk_osSiRawReadIo, 0x1FC007FC, S32(frame.local(0x34)))) != 0) {
        do {
        } while (S32(frame.call(sdk_osSiRawReadIo, 0x1FC007FC, S32(frame.local(0x34)))) != 0);
    }
    if (S32(frame.call(sdk_osSiRawWriteIo, 0x1FC007FC, MEM_W(0, frame.local(0x34)) | 8)) != 0) {
        do {
        } while (S32(frame.call(sdk_osSiRawWriteIo, 0x1FC007FC, MEM_W(0, frame.local(0x34)) | 8)) != 0);
    }
    MEM_W(0, D_80000000) = MEM_W(0, S32(D_80074F30));
    MEM_W(0, D_80000004) = MEM_W(4, S32(D_80074F30));
    MEM_W(0, D_80000008) = MEM_W(8, S32(D_80074F30));
    MEM_W(0, D_8000000C) = MEM_W(0xc, S32(D_80074F30));
    MEM_W(0, S32(0x80000080)) = MEM_W(0, S32(D_80074F30));
    MEM_W(4, S32(0x80000080)) = MEM_W(4, S32(D_80074F30));
    MEM_W(8, S32(0x80000080)) = MEM_W(8, S32(D_80074F30));
    MEM_W(0xc, S32(0x80000080)) = MEM_W(0xc, S32(D_80074F30));
    MEM_W(0, S32(0x80000100)) = MEM_W(0, S32(D_80074F30));
    MEM_W(4, S32(0x80000100)) = MEM_W(4, S32(D_80074F30));
    MEM_W(8, S32(0x80000100)) = MEM_W(8, S32(D_80074F30));
    MEM_W(0xc, S32(0x80000100)) = MEM_W(0xc, S32(D_80074F30));
    MEM_W(0, S32(0x80000180)) = MEM_W(0, S32(D_80074F30));
    MEM_W(4, S32(0x80000180)) = MEM_W(4, S32(D_80074F30));
    MEM_W(8, S32(0x80000180)) = MEM_W(8, S32(D_80074F30));
    MEM_W(0xc, S32(0x80000180)) = MEM_W(0xc, S32(D_80074F30));
    frame.call(osWritebackDCache_recomp, 0x80000000, 0x190);
    frame.call(sdk_osInvalICache, 0x80000000, 0x190);
    frame.call(sdk_osMapTLBRdb);
    frame.call(sdk_osPiRawReadIo, 4, S32(frame.local(0x30)));
    const int32_t temp_t9 = MEM_W(0, frame.local(0x30)) & ~0xF;
    MEM_W(0, frame.local(0x30)) = temp_t9;
    if (temp_t9 != 0) {
        MEM_W(0, D_80099E10) = 0;
        MEM_W(0, D_80099E14) = temp_t9;
    }
    const int32_t temp_ret = frame.call(sdk_ll_mul, MEM_W(0, D_80099E10), MEM_W(0, D_80099E14), 0, 3);
    const uint32_t temp_v1 = U32(ctx->r3);
    MEM_W(0, frame.local(0x20)) = temp_ret;
    MEM_W(0, frame.local(0x24)) = temp_v1;
    const int32_t temp_ret_2 = frame.call(sdk_ull_div, MEM_W(0, frame.local(0x20)), S32(U32(MEM_W(0, frame.local(0x24)))), 0, 4);
    const uint32_t temp_v1_2 = U32(ctx->r3);
    MEM_W(0, D_80099E10) = temp_ret_2;
    MEM_W(0, D_80099E14) = S32(temp_v1_2);
    if (MEM_W(0, D_8000030C) == 0) {
        frame.call(sdk_bzero, D_8000031C, 0x40);
    }
    if (MEM_W(0, D_80000300) == 0) {
        MEM_W(0, D_80099E18) = 0x02F5B2D2;
        return;
    }
    if (MEM_W(0, D_80000300) == 2) {
        MEM_W(0, D_80099E18) = 0x02E6025C;
        return;
    }
    MEM_W(0, D_80099E18) = 0x02E6D354;
}

extern "C" void wdc_sp_yield(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(wdc_sp_set_status, 0x400);
}

extern "C" void osSpTaskLoad_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    const int32_t sp1C = frame.call(sdk_VirtualToPhysicalTask, arg0);
    if (MEM_W(4, sp1C) & 1) {
        MEM_W(0x18, sp1C) = MEM_W(0x38, sp1C);
        MEM_W(0x1c, sp1C) = MEM_W(0x3c, sp1C);
        MEM_W(4, arg0) &= ~1;
        if (MEM_W(4, sp1C) & 4) {
            MEM_W(0x10, sp1C) = MEM_W(0, (MEM_W(0x38, arg0) + 0xBFC) | 0xA0000000);
        }
    }
    frame.call(osWritebackDCache_recomp, sp1C, 0x40);
    frame.call(wdc_sp_set_status, 0x2B00);
    const int32_t result1 = frame.call(sdk_osSpSetPc, 0x04001000);
    if (result1 == -1) {
        do {
        } while (S32(frame.call(sdk_osSpSetPc, 0x04001000)) == -1);
    }
    const int32_t result2 = frame.call(sdk_osSpRawStartDma, 1, 0x04000FC0, sp1C, 0x40);
    if (result2 == -1) {
        do {
        } while (S32(frame.call(sdk_osSpRawStartDma, 1, 0x04000FC0, sp1C, 0x40)) == -1);
    }
    if (S32(frame.call(sdk_osSpDeviceBusy)) != 0) {
        do {
        } while (S32(frame.call(sdk_osSpDeviceBusy)) != 0);
    }
    const int32_t result3 = frame.call(sdk_osSpRawStartDma, 1, 0x04001000, MEM_W(8, sp1C), MEM_W(0xc, sp1C));
    if (result3 == -1) {
        do {
        } while (S32(frame.call(sdk_osSpRawStartDma, 1, 0x04001000, MEM_W(8, sp1C), MEM_W(0xc, sp1C))) == -1);
    }
}

extern "C" void wdc_sp_start_task(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    if (S32(frame.call(sdk_osSpDeviceBusy)) != 0) {
        do {
        } while (S32(frame.call(sdk_osSpDeviceBusy)) != 0);
    }
    frame.call(wdc_sp_set_status, 0x125);
}

extern "C" void wdc_motor_stop(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x50);
    int32_t result1 = 0, temp_t5 = 0;
    MEM_W(0, frame.local(0x44)) = S32(D_800E24E0);
    if (MEM_W(0, S32(D_80099E30) + MEM_W(8, arg0) * 4) == 0) {
        return;
    }
    frame.call(sdk_osSiGetAccess);
    MEM_B(0, D_800DFE00) = 3;
    frame.call(sdk_osSiRawStartDma, 1, (MEM_W(8, arg0) << 6) + S32(D_800E22A0));
    frame.call(osRecvMesg_recomp, MEM_W(4, arg0), 0, 1);
    MEM_W(0, frame.local(0x48)) = frame.call(sdk_osSiRawStartDma, 0, D_800E24E0);
    frame.call(osRecvMesg_recomp, MEM_W(4, arg0), 0, 1);
    MEM_W(0, frame.local(0x44)) = S32(D_800E24E0);
    if (MEM_W(8, arg0) != 0) {
        MEM_W(0, frame.local(0x4C)) = 0;
        if (MEM_W(8, arg0) > 0) {
            do {
                temp_t5 = MEM_W(0, frame.local(0x4C)) + 1;
                MEM_W(0, frame.local(0x4C)) = temp_t5;
                ++MEM_W(0, frame.local(0x44));
            } while (temp_t5 < MEM_W(8, arg0));
        }
    }
    int32_t var_t0 = MEM_W(0, frame.local(0x44));
    int32_t var_t8 = S32(frame.local(0x1C));
    const int32_t temp_t1 = var_t0 + 0x24;
    do {
        const int32_t temp_at = S32(load_unaligned(rdram, var_t0, 0));
        var_t0 += 0xC;
        var_t8 += 0xC;
        MEM_W(-0xc, var_t8) = temp_at;
        MEM_W(-8, var_t8) = S32(load_unaligned(rdram, var_t0, -8));
        MEM_W(-4, var_t8) = S32(load_unaligned(rdram, var_t0, -4));
    } while (var_t0 != temp_t1);
    MEM_W(0, var_t8) = S32(load_unaligned(rdram, var_t0, 0));
    const int32_t temp_t4 = (MEM_BU(0, frame.local(0x1E)) & 0xC0) >> 4;
    MEM_W(0, frame.local(0x48)) = temp_t4;
    if (temp_t4 == 0 && (result1 = frame.call(sdk_osContDataCrc, D_800E24A0), result1 != MEM_BU(0, frame.local(0x42)))) {
        MEM_W(0, frame.local(0x48)) = 4;
    }
    frame.call(sdk_osSiRelAccess);
}

extern "C" void wdc_motor_start(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x50);
    int32_t result1 = 0, temp_t5 = 0;
    MEM_W(0, frame.local(0x44)) = S32(D_800E24E0);
    if (MEM_W(0, S32(D_80099E30) + MEM_W(8, arg0) * 4) == 0) {
        return;
    }
    frame.call(sdk_osSiGetAccess);
    MEM_B(0, D_800DFE00) = 3;
    frame.call(sdk_osSiRawStartDma, 1, (MEM_W(8, arg0) << 6) + S32(D_800E23A0));
    frame.call(osRecvMesg_recomp, MEM_W(4, arg0), 0, 1);
    MEM_W(0, frame.local(0x48)) = frame.call(sdk_osSiRawStartDma, 0, D_800E24E0);
    frame.call(osRecvMesg_recomp, MEM_W(4, arg0), 0, 1);
    MEM_W(0, frame.local(0x44)) = S32(D_800E24E0);
    if (MEM_W(8, arg0) != 0) {
        MEM_W(0, frame.local(0x4C)) = 0;
        if (MEM_W(8, arg0) > 0) {
            do {
                temp_t5 = MEM_W(0, frame.local(0x4C)) + 1;
                MEM_W(0, frame.local(0x4C)) = temp_t5;
                ++MEM_W(0, frame.local(0x44));
            } while (temp_t5 < MEM_W(8, arg0));
        }
    }
    int32_t var_t0 = MEM_W(0, frame.local(0x44));
    int32_t var_t8 = S32(frame.local(0x1C));
    const int32_t temp_t1 = var_t0 + 0x24;
    do {
        const int32_t temp_at = S32(load_unaligned(rdram, var_t0, 0));
        var_t0 += 0xC;
        var_t8 += 0xC;
        MEM_W(-0xc, var_t8) = temp_at;
        MEM_W(-8, var_t8) = S32(load_unaligned(rdram, var_t0, -8));
        MEM_W(-4, var_t8) = S32(load_unaligned(rdram, var_t0, -4));
    } while (var_t0 != temp_t1);
    MEM_W(0, var_t8) = S32(load_unaligned(rdram, var_t0, 0));
    const int32_t temp_t4 = (MEM_BU(0, frame.local(0x1E)) & 0xC0) >> 4;
    MEM_W(0, frame.local(0x48)) = temp_t4;
    if (temp_t4 == 0 && (result1 = frame.call(sdk_osContDataCrc, D_800E24C0), result1 != MEM_BU(0, frame.local(0x42)))) {
        MEM_W(0, frame.local(0x48)) = 4;
    }
    frame.call(sdk_osSiRelAccess);
}

extern "C" void wdc_motor_init(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x48);
    int32_t temp_at = 0, temp_at_2 = 0, temp_at_3 = 0;
    MEM_W(4, arg1) = arg0;
    MEM_W(8, arg1) = arg2;
    MEM_W(0, arg1) = 0;
    MEM_B(0x65, arg1) = 0x80;
    MEM_W(0, frame.local(0x44)) = 0;
    do {
        MEM_B(0x20, frame.local(0) + MEM_W(0, frame.local(0x44))) = 0xFE;
        const int32_t temp_t7 = MEM_W(0, frame.local(0x44)) + 1;
        temp_at = temp_t7 < 0x20;
        MEM_W(0, frame.local(0x44)) = temp_t7;
    } while (temp_at != 0);
    MEM_W(0, frame.local(0x40)) = frame.call(wdc_pak_write, arg0, arg2, 0x400, S32(frame.local(0x20)), 0);
    if (MEM_W(0, frame.local(0x40)) == 2) {
        MEM_W(0, frame.local(0x40)) = frame.call(wdc_pak_write, arg0, arg2, 0x400, S32(frame.local(0x20)), 0);
    }
    if (MEM_W(0, frame.local(0x40)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x40));
        return;
    }
    MEM_W(0, frame.local(0x40)) = frame.call(wdc_pak_read, arg0, arg2, 0x400, S32(frame.local(0x20)));
    if (MEM_W(0, frame.local(0x40)) == 2) {
        MEM_W(0, frame.local(0x40)) = 4;
    }
    if (MEM_W(0, frame.local(0x40)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x40));
        return;
    }
    if (MEM_BU(0x1f, S32(frame.local(0x20))) == 0xFE) {
        ctx->r2 = 0xB;
        return;
    }
    MEM_W(0, frame.local(0x44)) = 0;
    do {
        MEM_B(0x20, frame.local(0) + MEM_W(0, frame.local(0x44))) = 0x80;
        const int32_t temp_t9 = MEM_W(0, frame.local(0x44)) + 1;
        temp_at_2 = temp_t9 < 0x20;
        MEM_W(0, frame.local(0x44)) = temp_t9;
    } while (temp_at_2 != 0);
    MEM_W(0, frame.local(0x40)) = frame.call(wdc_pak_write, arg0, arg2, 0x400, S32(frame.local(0x20)), 0);
    if (MEM_W(0, frame.local(0x40)) == 2) {
        MEM_W(0, frame.local(0x40)) = frame.call(wdc_pak_write, arg0, arg2, 0x400, S32(frame.local(0x20)), 0);
    }
    if (MEM_W(0, frame.local(0x40)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x40));
        return;
    }
    MEM_W(0, frame.local(0x40)) = frame.call(wdc_pak_read, arg0, arg2, 0x400, S32(frame.local(0x20)));
    if (MEM_W(0, frame.local(0x40)) == 2) {
        MEM_W(0, frame.local(0x40)) = 4;
    }
    if (MEM_W(0, frame.local(0x40)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x40));
        return;
    }
    if (MEM_BU(0x1f, S32(frame.local(0x20))) != 0x80) {
        ctx->r2 = 0xB;
        return;
    }
    if (MEM_W(0, S32(D_80099E30) + arg2 * 4) == 0) {
        MEM_W(0, frame.local(0x44)) = 0;
        do {
            MEM_B(0, S32(D_800E24C0) + MEM_W(0, frame.local(0x44))) = 1;
            MEM_B(0, S32(D_800E24A0) + MEM_W(0, frame.local(0x44))) = 0;
            const int32_t temp_t4 = MEM_W(0, frame.local(0x44)) + 1;
            temp_at_3 = temp_t4 < 0x20;
            MEM_W(0, frame.local(0x44)) = temp_t4;
        } while (temp_at_3 != 0);
        frame.call(sdk_MakeMotorData, arg2, 0x600, D_800E24C0, (arg2 << 6) + S32(D_800E23A0));
        frame.call(sdk_MakeMotorData, arg2, 0x600, D_800E24A0, (arg2 << 6) + S32(D_800E22A0));
        MEM_W(0, S32(D_80099E30) + arg2 * 4) = 1;
    }
    ctx->r2 = 0;
}

extern "C" void osContStartQuery_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t sp1C = 0;
    frame.call(sdk_osSiGetAccess);
    if (MEM_BU(0, D_800DFE00) != 0) {
        frame.call(sdk_osPackRequestData, 0);
        sp1C = frame.call(sdk_osSiRawStartDma, 1, D_800DFDC0);
        frame.call(osRecvMesg_recomp, arg0, 0, 1);
    }
    const int32_t temp_v0 = frame.call(sdk_osSiRawStartDma, 0, D_800DFDC0);
    sp1C = temp_v0;
    MEM_B(0, D_800DFE00) = 0;
    frame.call(sdk_osSiRelAccess);
}

extern "C" void osContGetQuery_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(sdk_osContGetInitData, S32(frame.local(0x1F)), arg0);
}
