#include "drafts.h"

extern "C" void osRecvMesg_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x28);
    int32_t result1 = 0, temp_s0 = 0;
    temp_s0 = frame.call(__osDisableInt_recomp);
    if (MEM_W(8, arg0) == 0) {
loop_1:;
        if (arg2 == 0) {
            frame.call(__osRestoreInt_recomp, temp_s0);
            ctx->r2 = -1;
            return;
        }
        MEM_H(0x10, MEM_W(0, D_80099E60)) = 8;
        frame.call(sdk_osEnqueueAndYield, arg0);
        if (MEM_W(8, arg0) != 0) {
            goto block_4;
        }
        goto loop_1;
    }
block_4:;
    if (arg1 != 0) {
        MEM_W(0, arg1) = MEM_W(0, MEM_W(0x14, arg0) + MEM_W(0xc, arg0) * 4);
    }
    MEM_W(0xc, arg0) = (MEM_W(0xc, arg0) + 1) % MEM_W(0x10, arg0);
    MEM_W(8, arg0) -= 1;
    if (MEM_W(0, MEM_W(4, arg0)) != 0) {
        result1 = frame.call(sdk_osPopThread, arg0 + 4);
        frame.call(osStartThread_recomp, result1);
    }
    frame.call(__osRestoreInt_recomp, temp_s0);
    ctx->r2 = 0;
}

extern "C" void osCreateMesgQueue_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    MEM_W(0, arg0) = S32(D_80099E50);
    MEM_W(4, arg0) = S32(D_80099E50);
    MEM_W(8, arg0) = 0;
    MEM_W(0xc, arg0) = 0;
    MEM_W(0x10, arg0) = arg2;
    MEM_W(0x14, arg0) = arg1;
}

extern "C" void wdc_set_event(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_v0 = frame.call(__osDisableInt_recomp);
    const int32_t temp_t9 = arg0 * 8 + S32(D_800DFD40);
    const int32_t sp20 = temp_t9;
    MEM_W(0, temp_t9) = arg1;
    MEM_W(4, sp20) = arg2;
    frame.call(__osRestoreInt_recomp, temp_v0);
}

extern "C" void osViBlack_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_s0 = frame.call(__osDisableInt_recomp);
    if (uint8_t(arg0) != 0) {
        MEM_H(0, MEM_W(0, D_80099EF4)) |= 0x20;
    } else {
        MEM_H(0, MEM_W(0, D_80099EF4)) &= ~0x20;
    }
    frame.call(__osRestoreInt_recomp, temp_s0);
}

extern "C" void osContStartReadData_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t sp1C = 0;
    frame.call(sdk_osSiGetAccess);
    if (MEM_BU(0, D_800DFE00) != 1) {
        frame.call(sdk_osPackReadData);
        sp1C = frame.call(sdk_osSiRawStartDma, 1, D_800DFDC0);
        frame.call(osRecvMesg_recomp, arg0, 0, 1);
    }
    const int32_t temp_v0 = frame.call(sdk_osSiRawStartDma, 0, D_800DFDC0);
    sp1C = temp_v0;
    MEM_B(0, D_800DFE00) = 1;
    frame.call(sdk_osSiRelAccess);
}

extern "C" void osContGetReadData_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x10);
    int32_t temp_at = 0;
    int32_t var_a0 = arg0;
    MEM_W(0, frame.local(0xC)) = S32(D_800DFDC0);
    MEM_W(0, frame.local(0x0)) = 0;
    if (MEM_BU(0, D_800DFE01) > 0) {
        do {
            MEM_W(0, S32(frame.local(0x4))) = S32(load_unaligned(rdram, MEM_W(0, frame.local(0xC)), 0));
            MEM_W(4, S32(frame.local(0x4))) = S32(load_unaligned(rdram, MEM_W(0, frame.local(0xC)), 4));
            MEM_B(4, var_a0) = uint8_t((MEM_BU(0, frame.local(0x6)) & 0xC0) >> 4);
            if (MEM_BU(4, var_a0) == 0) {
                MEM_H(0, var_a0) = MEM_HU(0, frame.local(0x8));
                MEM_B(2, var_a0) = MEM_B(0, frame.local(0xA));
                MEM_B(3, var_a0) = MEM_B(0, frame.local(0xB));
            }
            const int32_t temp_t9 = MEM_W(0, frame.local(0x0)) + 1;
            temp_at = temp_t9 < MEM_BU(0, D_800DFE01);
            MEM_W(0, frame.local(0xC)) += 8;
            MEM_W(0, frame.local(0x0)) = temp_t9;
            var_a0 += 6;
        } while (temp_at != 0);
    }
}

extern "C" void osSendMesg_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x38);
    int32_t result1 = 0, temp_s0 = 0;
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
    MEM_W(0, MEM_W(0x14, arg0) + (MEM_W(0xc, arg0) + MEM_W(8, arg0)) % MEM_W(0x10, arg0) * 4) = arg1;
    ++MEM_W(8, arg0);
    if (MEM_W(0, MEM_W(0, arg0)) != 0) {
        result1 = frame.call(sdk_osPopThread, arg0);
        frame.call(osStartThread_recomp, result1);
    }
    frame.call(__osRestoreInt_recomp, temp_s0);
    ctx->r2 = 0;
}

extern "C" void osViSetMode_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_v0 = frame.call(__osDisableInt_recomp);
    MEM_W(8, MEM_W(0, D_80099EF4)) = arg0;
    MEM_H(0, MEM_W(0, D_80099EF4)) = 1;
    MEM_W(0xc, MEM_W(0, D_80099EF4)) = MEM_W(4, MEM_W(8, MEM_W(0, D_80099EF4)));
    frame.call(__osRestoreInt_recomp, temp_v0);
}

extern "C" void osViSetSpecialFeatures_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_s0 = frame.call(__osDisableInt_recomp);
    if (arg0 & 1) {
        MEM_W(0xc, MEM_W(0, D_80099EF4)) |= 8;
    }
    if (arg0 & 2) {
        MEM_W(0xc, MEM_W(0, D_80099EF4)) &= ~8;
    }
    if (arg0 & 4) {
        MEM_W(0xc, MEM_W(0, D_80099EF4)) |= 4;
    }
    if (arg0 & 8) {
        MEM_W(0xc, MEM_W(0, D_80099EF4)) &= ~4;
    }
    if (arg0 & 0x10) {
        MEM_W(0xc, MEM_W(0, D_80099EF4)) |= 0x10;
    }
    if (arg0 & 0x20) {
        MEM_W(0xc, MEM_W(0, D_80099EF4)) &= ~0x10;
    }
    if (arg0 & 0x40) {
        MEM_W(0xc, MEM_W(0, D_80099EF4)) |= 0x10000;
        MEM_W(0xc, MEM_W(0, D_80099EF4)) &= ~0x300;
    }
    if (arg0 & 0x80) {
        MEM_W(0xc, MEM_W(0, D_80099EF4)) &= 0xFFFEFFFF;
        MEM_W(0xc, MEM_W(0, D_80099EF4)) |= MEM_W(4, MEM_W(8, MEM_W(0, D_80099EF4))) & 0x300;
    }
    MEM_H(0, MEM_W(0, D_80099EF4)) |= 8;
    frame.call(__osRestoreInt_recomp, temp_s0);
}

extern "C" void osViSwapBuffer_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    const int32_t sp1C = frame.call(__osDisableInt_recomp);
    MEM_W(4, MEM_W(0, D_80099EF4)) = arg0;
    MEM_H(0, MEM_W(0, D_80099EF4)) |= 0x10;
    frame.call(__osRestoreInt_recomp, sp1C);
}

extern "C" void osViGetCurrentFramebuffer_recomp(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_a0 = frame.call(__osDisableInt_recomp);
    const int32_t sp20 = MEM_W(4, MEM_W(0, D_80099EF0));
    frame.call(__osRestoreInt_recomp, temp_a0);
    ctx->r2 = sp20;
}

extern "C" void osViSetEvent_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_v0 = frame.call(__osDisableInt_recomp);
    MEM_W(0x10, MEM_W(0, D_80099EF4)) = arg0;
    MEM_W(0x14, MEM_W(0, D_80099EF4)) = arg1;
    MEM_H(2, MEM_W(0, D_80099EF4)) = int16_t(arg2);
    frame.call(__osRestoreInt_recomp, temp_v0);
}

extern "C" void osCreateThread_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(0x14, arg0) = arg1;
    MEM_W(4, arg0) = arg5;
    MEM_W(0, arg0) = 0;
    MEM_W(8, arg0) = 0;
    MEM_W(0x11c, arg0) = arg2;
    MEM_W(0x38, arg0) = arg3 >> 0x1F;
    MEM_W(0x3c, arg0) = arg3;
    MEM_W(0xf4, arg0) = arg4 - 0x10;
    MEM_W(0xf0, arg0) = (arg4 >> 0x1F) - (U32(arg4) < 0x10U);
    MEM_W(0x100, arg0) = S32(D_80075830) >> 0x1F;
    MEM_W(0x104, arg0) = S32(D_80075830);
    const int32_t sp20 = 0x3FFF01;
    MEM_W(0x118, arg0) = 0xFF03;
    MEM_W(0x128, arg0) = U32(sp20 & 0x3F0000) >> 0x10;
    MEM_W(0x12c, arg0) = 0x01000800;
    MEM_W(0x18, arg0) = 0;
    MEM_H(0x10, arg0) = 1;
    MEM_H(0x12, arg0) = 0;
    const int32_t temp_s0 = frame.call(__osDisableInt_recomp);
    MEM_W(0xc, arg0) = MEM_W(0, D_80099E5C);
    MEM_W(0, D_80099E5C) = arg0;
    frame.call(__osRestoreInt_recomp, temp_s0);
}

extern "C" void osStartThread_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_s0 = frame.call(__osDisableInt_recomp);
    const int32_t temp_s1 = MEM_HU(0x10, arg0);
    if (temp_s1 != 1) {
        if (temp_s1 == 8) {
            MEM_H(0x10, arg0) = 2U;
            frame.call(sdk_osEnqueueThread, D_80099E58, arg0);
        }
    } else {
        const int32_t temp_t0 = MEM_W(8, arg0);
        if (temp_t0 == 0 || temp_t0 == S32(D_80099E58)) {
            MEM_H(0x10, arg0) = 2U;
            frame.call(sdk_osEnqueueThread, D_80099E58, arg0);
        } else {
            MEM_H(0x10, arg0) = 8U;
            frame.call(sdk_osEnqueueThread, MEM_W(8, arg0), arg0);
            const int32_t result1 = frame.call(sdk_osPopThread, MEM_W(8, arg0));
            frame.call(sdk_osEnqueueThread, D_80099E58, result1);
        }
    }
    if (MEM_W(0, D_80099E60) == 0) {
        frame.call(sdk_osDispatchThread);
    } else if (MEM_W(4, MEM_W(0, D_80099E60)) < MEM_W(4, MEM_W(0, D_80099E58))) {
        MEM_H(0x10, MEM_W(0, D_80099E60)) = 2;
        frame.call(sdk_osEnqueueAndYield, D_80099E58);
    }
    frame.call(__osRestoreInt_recomp, temp_s0);
}

extern "C" void osContInit_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x70);
    MEM_W(0, frame.local(0x68)) = 0;
    if (MEM_W(0, D_80099DB0) != 0) {
        return;
    }
    MEM_W(0, D_80099DB0) = 1;
    const int32_t temp_ret = frame.call(osGetTime_recomp);
    const uint32_t temp_v1 = U32(ctx->r3);
    MEM_W(0, frame.local(0x60)) = temp_ret;
    MEM_W(0, frame.local(0x64)) = temp_v1;
    if (MEM_W(0, frame.local(0x60)) == 0 && U32(MEM_W(0, frame.local(0x64))) < 0x0165A0BCU) {
        frame.call(osCreateMesgQueue_recomp, S32(frame.local(0x28)), S32(frame.local(0x6C)), 1);
        frame.call(osSetTimer_recomp, S32(frame.local(0x40)), 0, 0 - MEM_W(0, frame.local(0x60)) - (U32(MEM_W(0, frame.local(0x64))) > 0x0165A0BCU), 0x0165A0BC - U32(MEM_W(0, frame.local(0x64))), 0, 0, S32(frame.local(0x28)), S32(frame.local(0x6C)));
        frame.call(osRecvMesg_recomp, S32(frame.local(0x28)), S32(frame.local(0x6C)), 1);
    }
    MEM_B(0, D_800DFE01) = 4;
    frame.call(sdk_osPackRequestData, 0);
    MEM_W(0, frame.local(0x68)) = frame.call(sdk_osSiRawStartDma, 1, D_800DFDC0);
    frame.call(osRecvMesg_recomp, arg0, S32(frame.local(0x6C)), 1);
    MEM_W(0, frame.local(0x68)) = frame.call(sdk_osSiRawStartDma, 0, D_800DFDC0);
    frame.call(osRecvMesg_recomp, arg0, S32(frame.local(0x6C)), 1);
    frame.call(sdk_osContGetInitData, arg1, arg2);
    MEM_B(0, D_800DFE00) = 0;
    frame.call(sdk_osSiCreateAccessQueue);
    frame.call(osCreateMesgQueue_recomp, D_800DFE28, D_800DFE40, 1);
}

extern "C" void osPiStartDma_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const int32_t arg6 = MEM_W(0x18, ctx->r29);
    const Frame frame(rdram, ctx, 0x28);
    if (MEM_W(0, D_80099DE0) == 0) {
        return;
    }
    if (arg2 == 0) {
        MEM_H(0, arg0) = 0xB;
    } else {
        MEM_H(0, arg0) = 0xC;
    }
    MEM_B(2, arg0) = int8_t(arg1);
    MEM_W(4, arg0) = arg6;
    MEM_W(8, arg0) = arg4;
    MEM_W(0xc, arg0) = arg3;
    MEM_W(0x10, arg0) = arg5;
    MEM_W(0x14, arg0) = 0;
    if (arg1 == 1) {
        const int32_t result1 = frame.call(sdk_osPiGetCmdQueue);
        frame.call(osJamMesg_recomp, result1, arg0, 0);
    } else {
        const int32_t result2 = frame.call(sdk_osPiGetCmdQueue);
        frame.call(osSendMesg_recomp, result2, arg0, 0);
    }
}

extern "C" void osCreateViManager_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    if (MEM_W(0, D_80099DC0) == 0) {
        frame.call(sdk_osTimerServicesInit);
        frame.call(osCreateMesgQueue_recomp, D_800E1000, D_800E1018, 5);
        MEM_H(0, D_800E1030) = 0xD;
        MEM_B(0, D_800E1032) = 0;
        MEM_W(0, D_800E1034) = 0;
        MEM_H(0, D_800E1048) = 0xE;
        MEM_B(0, D_800E104A) = 0;
        MEM_W(0, D_800E104C) = 0;
        frame.call(wdc_set_event, 7, D_800E1000, D_800E1030);
        frame.call(wdc_set_event, 3, D_800E1000, D_800E1048);
        int32_t sp28 = -1;
        const int32_t sp24 = frame.call(osGetThreadPri_recomp, 0);
        if (sp24 < arg0) {
            sp28 = sp24;
            frame.call(osSetThreadPri_recomp, 0, arg0);
        }
        const int32_t temp_v0 = frame.call(__osDisableInt_recomp);
        MEM_W(0, D_80099DC0) = 1;
        MEM_W(0, D_80099DC4) = S32(D_800DFE50);
        MEM_W(0, D_80099DC8) = S32(D_800E1000);
        MEM_W(0, D_80099DCC) = S32(D_800E1000);
        const int32_t sp2C = temp_v0;
        MEM_W(0, D_80099DD0) = 0;
        MEM_W(0, D_80099DD4) = 0;
        MEM_W(0, D_80099DD8) = 0;
        frame.call(osCreateThread_recomp, D_800DFE50, 0, S32(0x8006fff8), D_80099DC0, S32(D_800E0000) + 0x1000, arg0);
        frame.call(sdk_osCleanupThread);
        frame.call(osStartThread_recomp, D_800DFE50);
        frame.call(__osRestoreInt_recomp, sp2C);
        if (sp28 != -1) {
            frame.call(osSetThreadPri_recomp, 0, sp28);
        }
    }
}
