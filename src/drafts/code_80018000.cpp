#include "drafts.h"

extern "C" void func_800181B4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const Frame frame(rdram, ctx, 0x18);
    store_float(rdram, arg4, 0, -load_float(rdram, arg0, 8) / load_float(rdram, arg1, 8));
    frame.call(func_8001A148, arg2, arg1, load_float(rdram, arg4));
    frame.call(func_8001A000, arg2, arg0);
    store_float(rdram, arg3, 0, 0.0f);
    store_float(rdram, arg3, 4, 0.0f);
    store_float(rdram, arg3, 8, 1.0f);
}

extern "C" void func_80019D10(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float temp_f0 = load_float(rdram, arg1);
    const float temp_f2 = load_float(rdram, arg1, 4);
    const float temp_f12 = load_float(rdram, arg1, 8);
    store_float(rdram, arg0, 0, load_float(rdram, arg2, 0x20) * temp_f12 + (temp_f0 * load_float(rdram, arg2) + temp_f2 * load_float(rdram, arg2, 0x10)));
    store_float(rdram, arg0, 4, load_float(rdram, arg2, 0x24) * temp_f12 + (temp_f0 * load_float(rdram, arg2, 4) + temp_f2 * load_float(rdram, arg2, 0x14)));
    store_float(rdram, arg0, 8, load_float(rdram, arg2, 0x28) * temp_f12 + (temp_f0 * load_float(rdram, arg2, 8) + temp_f2 * load_float(rdram, arg2, 0x18)));
}

extern "C" void func_80019D98(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float temp_f0 = load_float(rdram, arg1);
    const float temp_f2 = load_float(rdram, arg1, 4);
    const float temp_f12 = load_float(rdram, arg1, 8);
    store_float(rdram, arg0, 0, load_float(rdram, arg2, 8) * temp_f12 + (temp_f0 * load_float(rdram, arg2) + temp_f2 * load_float(rdram, arg2, 4)));
    store_float(rdram, arg0, 4, load_float(rdram, arg2, 0x18) * temp_f12 + (temp_f0 * load_float(rdram, arg2, 0x10) + temp_f2 * load_float(rdram, arg2, 0x14)));
    store_float(rdram, arg0, 8, load_float(rdram, arg2, 0x28) * temp_f12 + (temp_f0 * load_float(rdram, arg2, 0x20) + temp_f2 * load_float(rdram, arg2, 0x24)));
}

extern "C" void func_80019E20(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t temp_a3_2 = 0, temp_t0 = 0, temp_t0_2 = 0, temp_t1 = 0, temp_t1_2 = 0, var_a0 = 0, var_t0 = 0;
    int64_t temp_a1 = 0, temp_a1_2 = 0, temp_a1_3 = 0, var_a1 = 0;
    uint32_t temp_a3 = 0, var_a2 = 0;
    var_a0 = arg0;
    var_a1 = 0;
    var_t0 = ((var_a0 + 0xF) >> 4) * 0x10;
    temp_t1 = var_a0 + arg1;
    if (temp_t1 < var_t0) {
        var_t0 = temp_t1;
    }
    temp_t1_2 = var_t0 - var_a0;
    var_a2 = arg1 - temp_t1_2;
loop_4:;
    if (var_a0 != var_t0) {
        MEM_B(0, var_a0) = 0;
        ++var_a0;
        goto loop_4;
    }
    temp_a3 = var_a2 >> 4;
    temp_a3_2 = temp_a3 * 0x10;
    if (temp_a3 != 0) {
        temp_a1 = 0 & 0xFF;
        temp_a1_2 = temp_a1 | (temp_a1 << 8);
        temp_a1_3 = temp_a1_2 | (temp_a1_2 << 0x10);
        var_a1 = temp_a1_3 | (temp_a1_3 << 0x20);
        var_a2 = (arg1 - temp_t1_2) % 16;
        temp_t0 = var_a0 + temp_a3_2;
loop_10:;
        if (var_a0 != temp_t0) {
            SD(var_a1, 0, var_a0);
            SD(var_a1, 8, var_a0);
            var_a0 += 0x10;
            goto loop_10;
        }
    }
    temp_t0_2 = var_a0 + var_a2;
loop_15:;
    if (var_a0 != temp_t0_2) {
        MEM_B(0, var_a0) = int8_t(var_a1);
        ++var_a0;
        goto loop_15;
    }
}

extern "C" void func_80019F60(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0, arg0) = MEM_W(0, arg1);
    MEM_W(4, arg0) = MEM_W(4, arg1);
    MEM_W(8, arg0) = MEM_W(8, arg1);
}

extern "C" void func_80019F80(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    MEM_W(0, arg0) = arg1;
    MEM_W(4, arg0) = arg2;
    MEM_W(8, arg0) = arg3;
}

extern "C" void func_80019F90(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    store_float(rdram, arg0, 0, -load_float(rdram, arg0));
    store_float(rdram, arg0, 4, -load_float(rdram, arg0, 4));
    store_float(rdram, arg0, 8, -load_float(rdram, arg0, 8));
}

extern "C" void func_80019F94(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    store_float(rdram, arg0, 0, -load_float(rdram, arg1));
    store_float(rdram, arg0, 4, -load_float(rdram, arg1, 4));
    store_float(rdram, arg0, 8, -load_float(rdram, arg1, 8));
}

extern "C" void func_80019FCC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float temp_f4 = load_float(rdram, arg0);
    const float temp_f6 = load_float(rdram, arg0, 4);
    const float temp_f8 = load_float(rdram, arg0, 8);
    ctx->f0.fl = temp_f4 * temp_f4 + temp_f6 * temp_f6 + temp_f8 * temp_f8;
}

extern "C" void func_8001A000(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    store_float(rdram, arg0, 0, load_float(rdram, arg0) + load_float(rdram, arg1));
    store_float(rdram, arg0, 4, load_float(rdram, arg0, 4) + load_float(rdram, arg1, 4));
    store_float(rdram, arg0, 8, load_float(rdram, arg0, 8) + load_float(rdram, arg1, 8));
}

extern "C" void func_8001A008(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    store_float(rdram, arg0, 0, load_float(rdram, arg1) + load_float(rdram, arg2));
    store_float(rdram, arg0, 4, load_float(rdram, arg1, 4) + load_float(rdram, arg2, 4));
    store_float(rdram, arg0, 8, load_float(rdram, arg1, 8) + load_float(rdram, arg2, 8));
}

extern "C" void func_8001A040(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    store_float(rdram, arg0, 0, load_float(rdram, arg0) + load_float(rdram, arg1) * std::bit_cast<float>(arg2));
    store_float(rdram, arg0, 4, load_float(rdram, arg0, 4) + load_float(rdram, arg1, 4) * std::bit_cast<float>(arg2));
    store_float(rdram, arg0, 8, load_float(rdram, arg0, 8) + load_float(rdram, arg1, 8) * std::bit_cast<float>(arg2));
}

extern "C" void func_8001A04C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float arg3 = std::bit_cast<float>(S32(ctx->r7));
    store_float(rdram, arg0, 0, load_float(rdram, arg1) + load_float(rdram, arg2) * arg3);
    store_float(rdram, arg0, 4, load_float(rdram, arg1, 4) + load_float(rdram, arg2, 4) * arg3);
    store_float(rdram, arg0, 8, load_float(rdram, arg1, 8) + load_float(rdram, arg2, 8) * arg3);
}

extern "C" void func_8001A090(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    ctx->f0.fl = load_float(rdram, arg0) * load_float(rdram, arg1) + load_float(rdram, arg0, 4) * load_float(rdram, arg1, 4) + load_float(rdram, arg0, 8) * load_float(rdram, arg1, 8);
}

extern "C" void func_8001A0C0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    store_float(rdram, arg0, 0, load_float(rdram, arg0) - load_float(rdram, arg1));
    store_float(rdram, arg0, 4, load_float(rdram, arg0, 4) - load_float(rdram, arg1, 4));
    store_float(rdram, arg0, 8, load_float(rdram, arg0, 8) - load_float(rdram, arg1, 8));
}

extern "C" void func_8001A0C8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    store_float(rdram, arg0, 0, load_float(rdram, arg1) - load_float(rdram, arg2));
    store_float(rdram, arg0, 4, load_float(rdram, arg1, 4) - load_float(rdram, arg2, 4));
    store_float(rdram, arg0, 8, load_float(rdram, arg1, 8) - load_float(rdram, arg2, 8));
}

extern "C" void func_8001A100(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float temp_f10 = 1.0f / std::bit_cast<float>(arg1);
    store_float(rdram, arg0, 0, load_float(rdram, arg0) * temp_f10);
    store_float(rdram, arg0, 4, load_float(rdram, arg0, 4) * temp_f10);
    store_float(rdram, arg0, 8, load_float(rdram, arg0, 8) * temp_f10);
}

extern "C" void func_8001A108(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    const float temp_f10 = 1.0f / arg2;
    store_float(rdram, arg0, 0, load_float(rdram, arg1) * temp_f10);
    store_float(rdram, arg0, 4, load_float(rdram, arg1, 4) * temp_f10);
    store_float(rdram, arg0, 8, load_float(rdram, arg1, 8) * temp_f10);
}

extern "C" void func_8001A140(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    store_float(rdram, arg0, 0, load_float(rdram, arg0) * std::bit_cast<float>(arg1));
    store_float(rdram, arg0, 4, load_float(rdram, arg0, 4) * std::bit_cast<float>(arg1));
    store_float(rdram, arg0, 8, load_float(rdram, arg0, 8) * std::bit_cast<float>(arg1));
}

extern "C" void func_8001A148(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    store_float(rdram, arg0, 0, load_float(rdram, arg1) * arg2);
    store_float(rdram, arg0, 4, load_float(rdram, arg1, 4) * arg2);
    store_float(rdram, arg0, 8, load_float(rdram, arg1, 8) * arg2);
}

extern "C" void func_8001A174(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float temp_f6 = load_float(rdram, arg1, 4);
    const float temp_f8 = load_float(rdram, arg1, 8);
    const float temp_f16 = load_float(rdram, arg2, 4);
    const float temp_f18 = load_float(rdram, arg2, 8);
    const float temp_f4 = load_float(rdram, arg1);
    const float temp_f10 = load_float(rdram, arg2);
    store_float(rdram, arg0, 0, temp_f6 * temp_f18 - temp_f8 * temp_f16);
    store_float(rdram, arg0, 4, temp_f8 * temp_f10 - temp_f4 * temp_f18);
    store_float(rdram, arg0, 8, temp_f4 * temp_f16 - temp_f6 * temp_f10);
}

extern "C" void func_8001A1C0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float temp_f10 = load_float(rdram, arg2);
    const float temp_f16 = load_float(rdram, arg2, 4);
    const float temp_f18 = load_float(rdram, arg2, 8);
    store_float(rdram, arg0, 0, (load_float(rdram, arg1) - temp_f10) * 0.5f + temp_f10);
    store_float(rdram, arg0, 4, (load_float(rdram, arg1, 4) - temp_f16) * 0.5f + temp_f16);
    store_float(rdram, arg0, 8, (load_float(rdram, arg1, 8) - temp_f18) * 0.5f + temp_f18);
}

extern "C" void func_8001A1C4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float arg3 = std::bit_cast<float>(S32(ctx->r7));
    const float temp_f10 = load_float(rdram, arg2);
    const float temp_f16 = load_float(rdram, arg2, 4);
    const float temp_f18 = load_float(rdram, arg2, 8);
    store_float(rdram, arg0, 0, (load_float(rdram, arg1) - temp_f10) * arg3 + temp_f10);
    store_float(rdram, arg0, 4, (load_float(rdram, arg1, 4) - temp_f16) * arg3 + temp_f16);
    store_float(rdram, arg0, 8, (load_float(rdram, arg1, 8) - temp_f18) * arg3 + temp_f18);
}

extern "C" void func_8001A22C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float temp_f4 = load_float(rdram, arg1) - load_float(rdram, arg0);
    const float temp_f6 = load_float(rdram, arg1, 4) - load_float(rdram, arg0, 4);
    const float temp_f8 = load_float(rdram, arg1, 8) - load_float(rdram, arg0, 8);
    ctx->f0.fl = temp_f4 * temp_f4 + temp_f6 * temp_f6 + temp_f8 * temp_f8;
}

extern "C" void func_8001A280(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float temp_f4 = load_float(rdram, arg2) - load_float(rdram, arg1);
    const float temp_f6 = load_float(rdram, arg2, 4) - load_float(rdram, arg1, 4);
    const float temp_f8 = load_float(rdram, arg2, 8) - load_float(rdram, arg1, 8);
    const float temp_f10 = temp_f4 * temp_f4 + temp_f6 * temp_f6 + temp_f8 * temp_f8;
    if (temp_f10 != 0.0f) {
        const float temp_f10_2 = 1.0f / std::sqrt(temp_f10);
        store_float(rdram, arg0, 0, temp_f4 * temp_f10_2);
        store_float(rdram, arg0, 4, temp_f6 * temp_f10_2);
        store_float(rdram, arg0, 8, temp_f8 * temp_f10_2);
        return;
    }
    store_float(rdram, arg0, 0, 0.0f);
    store_float(rdram, arg0, 4, 0.0f);
    store_float(rdram, arg0, 8, 1.0f);
}

extern "C" void func_8001A2AC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float temp_f4 = load_float(rdram, arg0);
    const float temp_f6 = load_float(rdram, arg0, 4);
    const float temp_f8 = load_float(rdram, arg0, 8);
    const float temp_f10 = temp_f4 * temp_f4 + temp_f6 * temp_f6 + temp_f8 * temp_f8;
    if (temp_f10 != 0.0f) {
        const float temp_f10_2 = 1.0f / std::sqrt(temp_f10);
        store_float(rdram, arg0, 0, temp_f4 * temp_f10_2);
        store_float(rdram, arg0, 4, temp_f6 * temp_f10_2);
        store_float(rdram, arg0, 8, temp_f8 * temp_f10_2);
        return;
    }
    store_float(rdram, arg0, 0, 0.0f);
    store_float(rdram, arg0, 4, 0.0f);
    store_float(rdram, arg0, 8, 1.0f);
}

extern "C" void func_8001A2B0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float temp_f4 = load_float(rdram, arg1);
    const float temp_f6 = load_float(rdram, arg1, 4);
    const float temp_f8 = load_float(rdram, arg1, 8);
    const float temp_f10 = temp_f4 * temp_f4 + temp_f6 * temp_f6 + temp_f8 * temp_f8;
    if (temp_f10 != 0.0f) {
        const float temp_f10_2 = 1.0f / std::sqrt(temp_f10);
        store_float(rdram, arg0, 0, temp_f4 * temp_f10_2);
        store_float(rdram, arg0, 4, temp_f6 * temp_f10_2);
        store_float(rdram, arg0, 8, temp_f8 * temp_f10_2);
        return;
    }
    store_float(rdram, arg0, 0, 0.0f);
    store_float(rdram, arg0, 4, 0.0f);
    store_float(rdram, arg0, 8, 1.0f);
}

extern "C" void func_8001A320(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0, arg0) = MEM_W(0, arg1);
    MEM_W(4, arg0) = MEM_W(4, arg1);
}

extern "C" void func_8001A340(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    store_float(rdram, arg0, 0, -load_float(rdram, arg0));
    store_float(rdram, arg0, 4, -load_float(rdram, arg0, 4));
}

extern "C" void func_8001A360(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    store_float(rdram, arg0, 0, load_float(rdram, arg0) + load_float(rdram, arg1));
    store_float(rdram, arg0, 4, load_float(rdram, arg0, 4) + load_float(rdram, arg1, 4));
}

extern "C" void func_8001A368(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    store_float(rdram, arg0, 0, load_float(rdram, arg1) + load_float(rdram, arg2));
    store_float(rdram, arg0, 4, load_float(rdram, arg1, 4) + load_float(rdram, arg2, 4));
}

extern "C" void func_8001A3AC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float arg3 = std::bit_cast<float>(S32(ctx->r7));
    store_float(rdram, arg0, 0, load_float(rdram, arg1) + load_float(rdram, arg2) * arg3);
    store_float(rdram, arg0, 4, load_float(rdram, arg1, 4) + load_float(rdram, arg2, 4) * arg3);
}

extern "C" void func_8001A3E0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    store_float(rdram, arg0, 0, load_float(rdram, arg0) - load_float(rdram, arg1));
    store_float(rdram, arg0, 4, load_float(rdram, arg0, 4) - load_float(rdram, arg1, 4));
}

extern "C" void func_8001A3E8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    store_float(rdram, arg0, 0, load_float(rdram, arg1) - load_float(rdram, arg2));
    store_float(rdram, arg0, 4, load_float(rdram, arg1, 4) - load_float(rdram, arg2, 4));
}

extern "C" void func_8001A40C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float temp_f10 = 1.0f / std::bit_cast<float>(arg1);
    store_float(rdram, arg0, 0, load_float(rdram, arg0) * temp_f10);
    store_float(rdram, arg0, 4, load_float(rdram, arg0, 4) * temp_f10);
}

extern "C" void func_8001A440(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    store_float(rdram, arg0, 0, load_float(rdram, arg0) * std::bit_cast<float>(arg1));
    store_float(rdram, arg0, 4, load_float(rdram, arg0, 4) * std::bit_cast<float>(arg1));
}

extern "C" void func_8001A448(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    store_float(rdram, arg0, 0, load_float(rdram, arg1) * arg2);
    store_float(rdram, arg0, 4, load_float(rdram, arg1, 4) * arg2);
}

extern "C" void func_8001A480(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    ctx->f0.fl = load_float(rdram, arg0) * load_float(rdram, arg1) + load_float(rdram, arg0, 4) * load_float(rdram, arg1, 4);
}

extern "C" void func_8001A4A0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    ctx->f0.fl = load_float(rdram, arg0) * load_float(rdram, arg1, 4) - load_float(rdram, arg0, 4) * load_float(rdram, arg1);
}

extern "C" void func_8001A4C0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float temp_f10 = load_float(rdram, arg2);
    const float temp_f16 = load_float(rdram, arg2, 4);
    store_float(rdram, arg0, 0, (load_float(rdram, arg1) - temp_f10) * 0.5f + temp_f10);
    store_float(rdram, arg0, 4, (load_float(rdram, arg1, 4) - temp_f16) * 0.5f + temp_f16);
}

extern "C" void func_8001A4C4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float arg3 = std::bit_cast<float>(S32(ctx->r7));
    const float temp_f10 = load_float(rdram, arg2);
    const float temp_f16 = load_float(rdram, arg2, 4);
    store_float(rdram, arg0, 0, (load_float(rdram, arg1) - temp_f10) * arg3 + temp_f10);
    store_float(rdram, arg0, 4, (load_float(rdram, arg1, 4) - temp_f16) * arg3 + temp_f16);
}

extern "C" void func_8001A500(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float temp_f4 = load_float(rdram, arg2) - load_float(rdram, arg1);
    const float temp_f6 = load_float(rdram, arg2, 4) - load_float(rdram, arg1, 4);
    const float temp_f10 = temp_f4 * temp_f4 + temp_f6 * temp_f6;
    if (temp_f10 != 0.0f) {
        const float temp_f10_2 = 1.0f / std::sqrt(temp_f10);
        store_float(rdram, arg0, 0, temp_f4 * temp_f10_2);
        store_float(rdram, arg0, 4, temp_f6 * temp_f10_2);
        return;
    }
    store_float(rdram, arg0, 0, 0.0f);
    store_float(rdram, arg0, 4, 1.0f);
}

extern "C" void func_8001A520(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float temp_f4 = load_float(rdram, arg0);
    const float temp_f6 = load_float(rdram, arg0, 4);
    const float temp_f10 = temp_f4 * temp_f4 + temp_f6 * temp_f6;
    if (temp_f10 != 0.0f) {
        const float temp_f10_2 = 1.0f / std::sqrt(temp_f10);
        store_float(rdram, arg0, 0, temp_f4 * temp_f10_2);
        store_float(rdram, arg0, 4, temp_f6 * temp_f10_2);
        return;
    }
    store_float(rdram, arg0, 0, 0.0f);
    store_float(rdram, arg0, 4, 1.0f);
}

extern "C" void func_8001A524(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float temp_f4 = load_float(rdram, arg1);
    const float temp_f6 = load_float(rdram, arg1, 4);
    const float temp_f10 = temp_f4 * temp_f4 + temp_f6 * temp_f6;
    if (temp_f10 != 0.0f) {
        const float temp_f10_2 = 1.0f / std::sqrt(temp_f10);
        store_float(rdram, arg0, 0, temp_f4 * temp_f10_2);
        store_float(rdram, arg0, 4, temp_f6 * temp_f10_2);
        return;
    }
    store_float(rdram, arg0, 0, 0.0f);
    store_float(rdram, arg0, 4, 1.0f);
}

extern "C" void func_8001A5CC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float temp_f4 = load_float(rdram, arg0);
    const float temp_f6 = load_float(rdram, arg0, 4);
    ctx->f0.fl = temp_f4 * temp_f4 + temp_f6 * temp_f6;
}

extern "C" void func_8001A5F0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float temp_f4 = load_float(rdram, arg1);
    store_float(rdram, arg0, 0, -load_float(rdram, arg1, 4));
    store_float(rdram, arg0, 4, temp_f4);
}

extern "C" void func_8001A608(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float temp_f4 = -load_float(rdram, arg1);
    store_float(rdram, arg0, 0, load_float(rdram, arg1, 4));
    store_float(rdram, arg0, 4, temp_f4);
}

extern "C" void func_8001A620(uint8_t* rdram, recomp_context* ctx) {
    const float arg0 = ctx->f12.fl;
    const float temp_f12 = arg0 * 651.8986f + 1.2582912e7f;
    const int32_t temp_t1 = std::bit_cast<int32_t>(temp_f12) & 0x400;
    int32_t var_t0 = std::bit_cast<int32_t>(temp_f12) & 0x3FC;
    if (temp_t1 != 0) {
        var_t0 = temp_t1 - var_t0;
    }
    float var_f0 = load_float(rdram, S32(D_800B0EB0) + var_t0);
    if (std::bit_cast<int32_t>(temp_f12) & 0x800) {
        var_f0 = -var_f0;
    }
    ctx->f0.fl = var_f0;
}

extern "C" void func_8001A674(uint8_t* rdram, recomp_context* ctx) {
    const float arg0 = ctx->f12.fl;
    const float temp_f12 = arg0 * 651.8986f + 1.2583936e7f;
    const int32_t temp_t1 = std::bit_cast<int32_t>(temp_f12) & 0x400;
    int32_t var_t0 = std::bit_cast<int32_t>(temp_f12) & 0x3FC;
    if (temp_t1 != 0) {
        var_t0 = temp_t1 - var_t0;
    }
    float var_f0 = load_float(rdram, S32(D_800B0EB0) + var_t0);
    if (std::bit_cast<int32_t>(temp_f12) & 0x800) {
        var_f0 = -var_f0;
    }
    ctx->f0.fl = var_f0;
}

extern "C" void func_8001A74C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    store_float(rdram, arg0, 0, float(MEM_W(0, arg1)) * 0.000015258789f);
    store_float(rdram, arg0, 4, float(MEM_W(4, arg1)) * 0.000015258789f);
    store_float(rdram, arg0, 8, float(MEM_W(8, arg1)) * 0.000015258789f);
}

extern "C" void func_8001A79C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    int32_t temp_a2 = 0, var_a0 = 0;
    var_a0 = arg0;
    temp_a2 = var_a0 + 0x20;
loop_1:;
    store_float(rdram, var_a0, 0, load_float(rdram, var_a0) * arg1);
    store_float(rdram, var_a0, 4, load_float(rdram, var_a0, 4) * arg1);
    store_float(rdram, var_a0, 8, load_float(rdram, var_a0, 8) * arg1);
    if (var_a0 != temp_a2) {
        var_a0 += 0x10;
        goto loop_1;
    }
}

extern "C" void func_8001A7D8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t temp_t1 = MEM_W(0x10, arg1);
    MEM_W(0x10, arg0) = MEM_W(4, arg1);
    MEM_W(4, arg0) = temp_t1;
    const int32_t temp_t1_2 = MEM_W(0x20, arg1);
    MEM_W(0x20, arg0) = MEM_W(8, arg1);
    MEM_W(8, arg0) = temp_t1_2;
    const int32_t temp_t1_3 = MEM_W(0x24, arg1);
    MEM_W(0x24, arg0) = MEM_W(0x18, arg1);
    MEM_W(0x18, arg0) = temp_t1_3;
    if (arg0 == arg1) {
        return;
    }
    const int32_t temp_t1_4 = MEM_W(0x14, arg1);
    const int32_t temp_t2 = MEM_W(0x28, arg1);
    const int32_t temp_t3 = MEM_W(0x3c, arg1);
    MEM_W(0, arg0) = MEM_W(0, arg1);
    MEM_W(0x14, arg0) = temp_t1_4;
    MEM_W(0x28, arg0) = temp_t2;
    MEM_W(0x3c, arg0) = temp_t3;
    const int32_t temp_t1_5 = MEM_W(0x1c, arg1);
    const int32_t temp_t2_2 = MEM_W(0x2c, arg1);
    MEM_W(0xc, arg0) = MEM_W(0xc, arg1);
    MEM_W(0x1c, arg0) = temp_t1_5;
    MEM_W(0x2c, arg0) = temp_t2_2;
    const int32_t temp_t1_6 = MEM_W(0x34, arg1);
    const int32_t temp_t2_3 = MEM_W(0x38, arg1);
    MEM_W(0x30, arg0) = MEM_W(0x30, arg1);
    MEM_W(0x34, arg0) = temp_t1_6;
    MEM_W(0x38, arg0) = temp_t2_3;
}

extern "C" void func_8001A864(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float temp_f6 = load_float(rdram, arg1, 0x20);
    const float temp_f8 = load_float(rdram, arg1);
    store_float(rdram, arg0, 0, -load_float(rdram, arg1, 0x10));
    store_float(rdram, arg0, 4, temp_f6);
    store_float(rdram, arg0, 8, -temp_f8);
    MEM_W(0xc, arg0) = 0;
    const float temp_f6_2 = load_float(rdram, arg1, 0x24);
    const float temp_f8_2 = load_float(rdram, arg1, 4);
    store_float(rdram, arg0, 0x10, -load_float(rdram, arg1, 0x14));
    store_float(rdram, arg0, 0x14, temp_f6_2);
    store_float(rdram, arg0, 0x18, -temp_f8_2);
    MEM_W(0x1c, arg0) = 0;
    const float temp_f6_3 = load_float(rdram, arg1, 0x28);
    const float temp_f8_3 = load_float(rdram, arg1, 8);
    store_float(rdram, arg0, 0x20, -load_float(rdram, arg1, 0x18));
    store_float(rdram, arg0, 0x24, temp_f6_3);
    store_float(rdram, arg0, 0x28, -temp_f8_3);
    MEM_W(0x2c, arg0) = 0;
    MEM_W(0x30, arg0) = 0;
    MEM_W(0x34, arg0) = 0;
    MEM_W(0x38, arg0) = 0;
    MEM_W(0x3c, arg0) = 0x3F800000;
}

extern "C" void func_8001A8E8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    float var_f4 = load_float(rdram, arg1);
    const float temp_f6 = load_float(rdram, arg1, 4);
    SD(0, 8, arg0);
    SD(0, 0x18, arg0);
    float var_f8 = std::sqrt(var_f4 * var_f4 + temp_f6 * temp_f6);
    const float temp_f10 = -arg2;
    if (std::bit_cast<int32_t>(var_f8) == 0) {
        var_f4 = temp_f10;
        var_f8 = temp_f10;
    }
    const float temp_f10_2 = temp_f10 / var_f8;
    SD(0, 0x20, arg0);
    const float temp_f4 = var_f4 * temp_f10_2;
    store_float(rdram, arg0, 0x28, arg2);
    const float temp_f6_2 = temp_f6 * temp_f10_2;
    MEM_W(0x2c, arg0) = 0;
    store_float(rdram, arg0, 0, temp_f4);
    store_float(rdram, arg0, 4, temp_f6_2);
    store_float(rdram, arg0, 0x14, temp_f4);
    store_float(rdram, arg0, 0x10, -temp_f6_2);
    store_float(rdram, arg0, 0x30, -load_float(rdram, arg1, 0x30));
    store_float(rdram, arg0, 0x34, -load_float(rdram, arg1, 0x34));
    store_float(rdram, arg0, 0x38, -load_float(rdram, arg1, 0x38));
    MEM_W(0x3c, arg0) = 0x3F800000;
}

extern "C" void func_8001A97C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t temp_a2 = 0, var_a0 = 0, var_a1 = 0;
    var_a0 = arg0;
    var_a1 = arg1;
    temp_a2 = var_a1 + 0x40;
loop_1:;
    MEM_W(0, var_a0) = MEM_W(0, var_a1);
    MEM_W(4, var_a0) = MEM_W(4, var_a1);
    MEM_W(8, var_a0) = MEM_W(8, var_a1);
    MEM_W(0xc, var_a0) = MEM_W(0xc, var_a1);
    var_a1 += 0x10;
    if (var_a1 != temp_a2) {
        var_a0 += 0x10;
        goto loop_1;
    }
}

extern "C" void func_8001A9BC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int64_t temp_t1 = S64(LD(8, arg1));
    const int64_t temp_t2 = S64(LD(0x10, arg1));
    const int64_t temp_t3 = S64(LD(0x18, arg1));
    const int64_t temp_t4 = S64(LD(0x20, arg1));
    const int64_t temp_t5 = S64(LD(0x28, arg1));
    const int64_t temp_t6 = S64(LD(0x30, arg1));
    const int64_t temp_t7 = S64(LD(0x38, arg1));
    SD(S64(LD(0, arg1)), 0, arg0);
    SD(temp_t1, 8, arg0);
    SD(temp_t2, 0x10, arg0);
    SD(temp_t3, 0x18, arg0);
    SD(temp_t4, 0x20, arg0);
    SD(temp_t5, 0x28, arg0);
    SD(temp_t6, 0x30, arg0);
    SD(temp_t7, 0x38, arg0);
    const int32_t temp_t0 = MEM_W(0, arg2) + MEM_HU(0x38, arg0);
    const int32_t temp_t1_2 = MEM_W(4, arg2) + MEM_HU(0x3a, arg0);
    const int32_t temp_t2_2 = MEM_W(8, arg2) + MEM_HU(0x3c, arg0);
    MEM_H(0x38, arg0) = temp_t0;
    MEM_H(0x3a, arg0) = temp_t1_2;
    MEM_H(0x3c, arg0) = temp_t2_2;
    const int32_t temp_t1_3 = (temp_t1_2 >> 0x10) + MEM_H(0x1a, arg0);
    const int32_t temp_t2_3 = (temp_t2_2 >> 0x10) + MEM_H(0x1c, arg0);
    MEM_H(0x18, arg0) = int16_t((temp_t0 >> 0x10) + int16_t(MEM_HU(0x18, arg0)));
    MEM_H(0x1a, arg0) = temp_t1_3;
    MEM_H(0x1c, arg0) = temp_t2_3;
}

extern "C" void func_8001AA70(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0, arg0) = 0x3F800000;
    MEM_W(4, arg0) = 0;
    MEM_W(8, arg0) = 0;
    MEM_W(0xc, arg0) = 0;
    MEM_W(0x10, arg0) = 0;
    MEM_W(0x14, arg0) = 0x3F800000;
    MEM_W(0x18, arg0) = 0;
    MEM_W(0x1c, arg0) = 0;
    MEM_W(0x20, arg0) = 0;
    MEM_W(0x24, arg0) = 0;
    MEM_W(0x28, arg0) = 0x3F800000;
    MEM_W(0x2c, arg0) = 0;
    MEM_W(0x30, arg0) = 0;
    MEM_W(0x34, arg0) = 0;
    MEM_W(0x38, arg0) = 0;
    MEM_W(0x3c, arg0) = 0x3F800000;
}

extern "C" void func_8001B3F0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    const int32_t arg3 = ctx->r7;
    const float arg4 = std::bit_cast<float>(S32(MEM_W(0x10, ctx->r29)));
    const float arg5 = std::bit_cast<float>(S32(MEM_W(0x14, ctx->r29)));
    const int32_t arg6 = MEM_W(0x18, ctx->r29);
    float arg7 = std::bit_cast<float>(S32(MEM_W(0x1c, ctx->r29)));
    const float temp_f12 = load_float(rdram, arg6, 4);
    const float temp_f0 = load_float(rdram, arg6);
    const float temp_f16 = load_float(rdram, arg0, 0x140);
    const float temp_f2 = temp_f12 * arg2 + arg1 * temp_f0;
    const float temp_f14 = temp_f12 * arg5 + arg4 * temp_f0;
    const float temp_f8 = load_float(rdram, arg0, 0x184) * load_float(rdram, D_8009A960);
    const float sp4 = temp_f8;
    const float temp_f8_2 = temp_f16 + load_float(rdram, arg3, 0x140) + temp_f2 * temp_f2 * sp4 + temp_f14 * temp_f14 * (load_float(rdram, arg3, 0x184) * load_float(rdram, D_8009A964));
    const float temp_f4 = arg7 / temp_f8_2;
    const float sp8 = temp_f8_2;
    const float temp_f10 = temp_f4 * temp_f16;
    arg7 = temp_f4;
    const float sp0 = temp_f10;
    store_float(rdram, arg0, 0x18, temp_f0 * temp_f10 + load_float(rdram, arg0, 0x18));
    store_float(rdram, arg0, 0x1c, load_float(rdram, arg6, 4) * sp0 + load_float(rdram, arg0, 0x1c));
    store_float(rdram, arg0, 0x2c, (load_float(rdram, arg6, 4) * arg2 + arg1 * load_float(rdram, arg6)) * arg7 * temp_f8 + load_float(rdram, arg0, 0x2c));
}
