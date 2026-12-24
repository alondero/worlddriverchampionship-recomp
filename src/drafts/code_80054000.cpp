#include "drafts.h"

extern "C" void func_80054198(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80050030, arg0 + 0x1C3C, 0x18);
    frame.call(func_80050030, arg0 + 0x1CB8, 0x11);
    frame.call(func_8004F63C, arg0 + 0x1934, 0);
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
}

extern "C" void func_800541F4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    if (MEM_W(0, D_80099AF0) == 1) {
        frame.call(func_80050030, arg0 + 0x1C3C, 0x29);
        frame.call(func_80050030, arg0 + 0x1CB8, 0x11);
    } else {
        frame.call(func_80050030, arg0 + 0x1C3C, 0x2A);
        frame.call(func_80050030, arg0 + 0x1CB8, 0x12);
    }
    frame.call(func_8004F63C, arg0 + 0x1934, 0);
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
}

extern "C" void func_80054278(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    if (MEM_W(0x2054, arg0) != 3) {
        if (MEM_W(0, D_80099AF0) == 1) {
            if (MEM_W(0x192c, arg0) != 9) {
                MEM_W(0x1930, arg0) = 9;
            }
            frame.call(func_80050030, arg0 + 0x1C3C, 0x15);
            frame.call(func_80050030, arg0 + 0x1CB8, 8);
            MEM_W(0x1bd4, arg0) = 0x60;
        } else {
            if (MEM_W(0x192c, arg0) != 0xA) {
                MEM_W(0x1930, arg0) = 0xA;
            }
            frame.call(func_80050030, arg0 + 0x1C3C, 0x14);
            frame.call(func_80050030, arg0 + 0x1CB8, 9);
            MEM_W(0x1bd4, arg0) = 0x55;
        }
        const int32_t result1 = frame.call(func_800598B8);
        frame.call(func_8004F694, arg0 + 0x1934, result1, 2);
    }
    frame.call(func_8004F63C, arg0 + 0x1934, 0);
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
    MEM_W(0x204c, arg0) = 1;
    MEM_W(0x1f98, arg0) = 0x11;
}

extern "C" void func_80054368(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    if (MEM_W(0x192c, arg0) != 0x11) {
        MEM_W(0x1930, arg0) = 0x11;
    }
    if (MEM_W(0x2054, arg0) != 3) {
        if (MEM_W(0, D_80099AF0) == 1) {
            frame.call(func_80050030, arg0 + 0x1C3C, 0x15);
            frame.call(func_80050030, arg0 + 0x1CB8, 0x30);
            MEM_W(0x1bd4, arg0) = 0x60;
            const int32_t result1 = frame.call(func_80058B08, arg0 + 0x128);
            const int32_t result2 = frame.call(func_80066C7C, D_80097D00, result1);
            const int32_t result3 = frame.call(func_80056930, result2);
            frame.call(func_8004F694, arg0 + 0x1934, result3, 2);
        } else {
            frame.call(func_80050030, arg0 + 0x1C3C, 0x14);
            frame.call(func_80050030, arg0 + 0x1CB8, 0x31);
            MEM_W(0x1bd4, arg0) = 0x55;
            const int32_t result4 = frame.call(func_80058B08, arg0 + 0x128);
            const int32_t result5 = frame.call(func_80066C7C, D_80097D00, result4 + 7);
            const int32_t result6 = frame.call(func_80056930, result5);
            frame.call(func_8004F694, arg0 + 0x1934, result6, 2);
        }
    }
    const int32_t temp_s2 = arg0 + 0x1934;
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
    frame.call(func_8004F63C, temp_s2, 1);
    int32_t var_s0 = 0;
    if (MEM_W(0, D_80099AF0) == 1) {
        int32_t var_s0_2 = 0;
        if (S32(frame.call(func_80066BE0)) > 0) {
            do {
                const int32_t result7 = frame.call(func_80066C7C, D_80097D00, var_s0_2);
                const int32_t result8 = frame.call(func_80056930, result7);
                frame.call(func_8004F660, temp_s2, result8, var_s0_2);
                ++var_s0_2;
            } while (var_s0_2 < S32(frame.call(func_80066BE0)));
        }
    } else if (S32(frame.call(func_80066BE0)) > 0) {
        do {
            const int32_t result9 = frame.call(func_80066C7C, D_80097D00, var_s0 + 7);
            const int32_t result10 = frame.call(func_80056930, result9);
            frame.call(func_8004F660, temp_s2, result10, var_s0);
            ++var_s0;
        } while (var_s0 < S32(frame.call(func_80066BE0)));
    }
}

extern "C" void func_80054548(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    if (MEM_W(0x192c, arg0) != 0x11) {
        MEM_W(0x1930, arg0) = 0x11;
    }
    if (MEM_W(0x2054, arg0) != 3) {
        if (MEM_W(0, D_80099AF0) == 1) {
            frame.call(func_80050030, arg0 + 0x1C3C, 0x15);
            frame.call(func_80050030, arg0 + 0x1CB8, 0x30);
            MEM_W(0x1bd4, arg0) = 0x60;
        } else {
            frame.call(func_80050030, arg0 + 0x1C3C, 0x14);
            frame.call(func_80050030, arg0 + 0x1CB8, 0x31);
            MEM_W(0x1bd4, arg0) = 0x55;
        }
        const int32_t result1 = frame.call(func_80056930, MEM_W(0, D_800DF92C));
        frame.call(func_8004F694, arg0 + 0x1934, result1, 2);
    }
    frame.call(func_8004F63C, arg0 + 0x1934, 0);
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
}

extern "C" void func_80054618(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    if (MEM_W(0, D_80099AF0) == 1) {
        frame.call(func_80050030, arg0 + 0x1C3C, 0x15);
        frame.call(func_80050030, arg0 + 0x1CB8, 0x34);
    } else {
        frame.call(func_80050030, arg0 + 0x1C3C, 0x14);
        frame.call(func_80050030, arg0 + 0x1CB8, 0x35);
    }
    const int32_t temp_a0 = arg0 + 0x1934;
    const int32_t sp24 = temp_a0;
    frame.call(func_8004F694, temp_a0, D_8009E1B8, 2);
    frame.call(func_8004F63C, temp_a0, 0);
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
}

extern "C" void func_800546B4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    if (MEM_W(0, D_80099AF0) == 1) {
        frame.call(func_80050030, arg0 + 0x1C3C, 0x15);
        frame.call(func_80050030, arg0 + 0x1CB8, 0xD);
    } else {
        frame.call(func_80050030, arg0 + 0x1C3C, 0x14);
        frame.call(func_80050030, arg0 + 0x1CB8, 0xE);
    }
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
    if (MEM_W(0, D_80099AF0) == 1) {
        MEM_W(0x1bd4, arg0) = 0x60;
    } else {
        MEM_W(0x1bd4, arg0) = 0x55;
    }
    MEM_W(0x1bd8, arg0) = 0xA1;
    const int32_t temp_s2 = arg0 + 0x1934;
    const int32_t result1 = frame.call(func_80066DAC, D_80097D00, 0);
    const int32_t result2 = frame.call(func_800573F8, result1);
    frame.call(func_8004F694, temp_s2, result2, 2);
    frame.call(func_8004F63C, temp_s2, 1);
    int32_t var_s0 = 0;
    if (S32(frame.call(func_800673C0)) > 0) {
        do {
            const int32_t result3 = frame.call(func_80066DAC, D_80097D00, var_s0);
            const int32_t result4 = frame.call(func_800573F8, result3);
            frame.call(func_8004F660, temp_s2, result4, var_s0);
            ++var_s0;
        } while (var_s0 < S32(frame.call(func_800673C0)));
    }
}

extern "C" void func_800547EC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    if (MEM_W(0, D_80099AF0) == 1) {
        if (MEM_W(0x192c, arg0) != 9) {
            MEM_W(0x1930, arg0) = 9;
        }
        frame.call(func_80050030, arg0 + 0x1C3C, 0xB);
        frame.call(func_80050030, arg0 + 0x1CB8, 0x24);
    } else {
        if (MEM_W(0x192c, arg0) != 0xA) {
            MEM_W(0x1930, arg0) = 0xA;
        }
        frame.call(func_80050030, arg0 + 0x1C3C, 0xC);
        frame.call(func_80050030, arg0 + 0x1CB8, 0x25);
    }
    MEM_W(0x1bd4, arg0) = 0x92;
    MEM_W(0x1bd8, arg0) = 0xA1;
    const int32_t temp_a0 = arg0 + 0x1934;
    const int32_t sp24 = temp_a0;
    frame.call(func_8004F63C, temp_a0, 0);
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
    if (MEM_W(0x2054, arg0) != 3) {
        const int32_t result1 = frame.call(func_80066D54, D_80097D00);
        const int32_t result2 = frame.call(func_800573F8, result1);
        frame.call(func_8004F694, sp24, result2, 2);
        MEM_W(0x204c, arg0) = 1;
        MEM_W(0x1f98, arg0) = 0x17;
    }
}

extern "C" void func_800548F0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    if (MEM_W(0x192c, arg0) != 0xF) {
        MEM_W(0x1930, arg0) = 0xF;
    }
    if (MEM_W(0, D_80099AF0) == 1) {
        frame.call(func_80050030, arg0 + 0x1C3C, 0xB);
        frame.call(func_80050030, arg0 + 0x1CB8, 5);
    } else {
        frame.call(func_80050030, arg0 + 0x1C3C, 0xC);
        frame.call(func_80050030, arg0 + 0x1CB8, 6);
    }
    MEM_W(0x1bd4, arg0) = 0x92;
    MEM_W(0x1bd8, arg0) = 0xA1;
    const int32_t temp_a0 = arg0 + 0x1934;
    const int32_t sp24 = temp_a0;
    frame.call(func_8004F63C, temp_a0, 0);
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
    if (MEM_W(0x2054, arg0) != 3) {
        const int32_t result1 = frame.call(func_80066D54, D_80097D00);
        const int32_t result2 = frame.call(func_800573F8, result1);
        frame.call(func_8004F694, sp24, result2, 2);
    }
    MEM_W(0x204c, arg0) = 1;
    MEM_W(0x1f98, arg0) = 0x18;
}

extern "C" void func_800549E0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    frame.call(func_80050030, arg0 + 0x1C3C, 0xF);
    frame.call(func_80050030, arg0 + 0x1CB8, 0x26);
    MEM_W(0x1bd4, arg0) = 0x87;
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
    const int32_t temp_s4 = arg0 + 0x128;
    const int32_t temp_a1 = MEM_W(0, S32(D_80098E40) + MEM_W(0x1928, arg0) * 8);
    const int32_t sp34 = temp_a1;
    const int32_t temp_s3 = arg0 + 0x1934;
    const int32_t result1 = frame.call(func_80058AD0, temp_s4, temp_a1);
    frame.call(func_8004F694, temp_s3, result1, 2);
    frame.call(func_8004F63C, temp_s3, 1);
    int32_t var_s0 = 0;
    int32_t var_s1 = sp34;
    if (MEM_W(4, S32(D_80098E40) + MEM_W(0x1928, arg0) * 8) > 0) {
        do {
            const int32_t result2 = frame.call(func_80058AD0, temp_s4, var_s1);
            frame.call(func_8004F660, temp_s3, result2, var_s0);
            ++var_s0;
            ++var_s1;
        } while (var_s0 < MEM_W(4, S32(D_80098E40) + MEM_W(0x1928, arg0) * 8));
    }
}

extern "C" void func_80054AF8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    frame.call(func_80050030, arg0 + 0x1C3C, 0x21);
    frame.call(func_80050030, arg0 + 0x1CB8, 0x24);
    MEM_W(0x1bd4, arg0) = 0x89;
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
    const int32_t temp_s5 = arg0 + 0x1934;
    frame.call(func_8004F63C, temp_s5, 1);
    const int32_t temp_s3 = arg0 + 0x128;
    const int32_t temp_a1 = MEM_W(0, S32(D_80098E40) + MEM_W(0x1928, arg0) * 8);
    const int32_t sp34 = temp_a1;
    const int32_t result1 = frame.call(func_80058AD0, temp_s3, temp_a1);
    frame.call(func_8004F694, temp_s5, result1, 2);
    int32_t var_s0 = 0;
    int32_t var_s1 = sp34;
    if (MEM_W(4, S32(D_80098E40) + MEM_W(0x1928, arg0) * 8) > 0) {
        do {
            const int32_t result2 = frame.call(func_80058AD0, temp_s3, var_s1);
            frame.call(func_8004F660, temp_s5, result2, var_s0);
            ++var_s0;
            ++var_s1;
        } while (var_s0 < MEM_W(4, S32(D_80098E40) + MEM_W(0x1928, arg0) * 8));
    }
    const int32_t result3 = frame.call(func_80058B08, temp_s3);
    frame.call(func_8004F7B8, temp_s5, result3);
}

extern "C" void func_80054C24(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_80050030, arg0 + 0x1C3C, 4);
    frame.call(func_80050030, arg0 + 0x1CB8, 0x2C);
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
    MEM_W(0x1bd4, arg0) = 0x65;
    const int32_t temp_a3 = arg0 + 0x1934;
    const int32_t sp24 = temp_a3;
    frame.call(func_8004F63C, temp_a3, 0);
    if (S32(frame.call(func_80058B28, arg0 + 0x128)) != 0) {
        frame.call(func_8004F694, temp_a3, D_8009E1C0, 2);
        return;
    }
    frame.call(func_8004F694, temp_a3, D_8009E1CC, 2);
}

extern "C" void func_80054CC8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    frame.call(func_80050030, arg0 + 0x1C3C, 0x33);
    frame.call(func_80050030, arg0 + 0x1CB8, 0x2C);
    MEM_W(0x1bd4, arg0) = 0x97;
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
    const int32_t temp_s4 = arg0 + 0x128;
    const int32_t temp_a1 = MEM_W(0, S32(D_80098E40) + MEM_W(0x1928, arg0) * 8);
    const int32_t sp34 = temp_a1;
    const int32_t temp_s3 = arg0 + 0x1934;
    const int32_t result1 = frame.call(func_80058AD0, temp_s4, temp_a1);
    frame.call(func_8004F694, temp_s3, result1, 2);
    frame.call(func_8004F63C, temp_s3, 1);
    int32_t var_s0 = 0;
    int32_t var_s1 = sp34;
    if (MEM_W(4, S32(D_80098E40) + MEM_W(0x1928, arg0) * 8) > 0) {
        do {
            const int32_t result2 = frame.call(func_80058AD0, temp_s4, var_s1);
            frame.call(func_8004F660, temp_s3, result2, var_s0);
            ++var_s0;
            ++var_s1;
        } while (var_s0 < MEM_W(4, S32(D_80098E40) + MEM_W(0x1928, arg0) * 8));
    }
}

extern "C" void func_80054DE0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    frame.call(func_80050030, arg0 + 0x1C3C, 0x32);
    frame.call(func_80050030, arg0 + 0x1CB8, 3);
    MEM_W(0x1bd4, arg0) = 0x73;
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
    const int32_t temp_s5 = arg0 + 0x128;
    const int32_t temp_a1 = MEM_W(0, S32(D_80098E40) + MEM_W(0x1928, arg0) * 8);
    const int32_t sp34 = temp_a1;
    const int32_t temp_s4 = arg0 + 0x1934;
    const int32_t result1 = frame.call(func_80058AD0, temp_s5, temp_a1);
    frame.call(func_8004F694, temp_s4, result1, 2);
    frame.call(func_8004F63C, temp_s4, 1);
    int32_t var_s0 = 0;
    int32_t var_s1 = sp34;
    if (MEM_W(4, S32(D_80098E40) + MEM_W(0x1928, arg0) * 8) > 0) {
        do {
            const int32_t result2 = frame.call(func_80058AD0, temp_s5, var_s1);
            frame.call(func_8004F660, temp_s4, result2, var_s0);
            ++var_s0;
            ++var_s1;
        } while (var_s0 < MEM_W(4, S32(D_80098E40) + MEM_W(0x1928, arg0) * 8));
    }
    const int32_t result3 = frame.call(func_80058B08, temp_s5);
    frame.call(func_8004F7B8, temp_s4, result3);
}

extern "C" void func_80054F0C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80050030, arg0 + 0x1C3C, 0x2B);
    frame.call(func_80050030, arg0 + 0x1CB8, 0x13);
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
    frame.call(func_8004F63C, arg0 + 0x1934, 0);
}

extern "C" void func_80054F68(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    frame.call(func_80050030, arg0 + 0x1C3C, 0x22);
    frame.call(func_80050030, arg0 + 0x1CB8, 0x13);
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
    MEM_W(0x1bd4, arg0) = 0x7B;
    const int32_t temp_s5 = arg0 + 0x128;
    const int32_t temp_a1 = MEM_W(0, S32(D_80098E40) + MEM_W(0x1928, arg0) * 8);
    const int32_t sp34 = temp_a1;
    const int32_t temp_s4 = arg0 + 0x1934;
    const int32_t result1 = frame.call(func_80058AD0, temp_s5, temp_a1);
    frame.call(func_8004F694, temp_s4, result1, 2);
    frame.call(func_8004F63C, temp_s4, 1);
    int32_t var_s0 = 0;
    int32_t var_s1 = sp34;
    if (MEM_W(4, S32(D_80098E40) + MEM_W(0x1928, arg0) * 8) > 0) {
        do {
            const int32_t result2 = frame.call(func_80058AD0, temp_s5, var_s1);
            frame.call(func_8004F660, temp_s4, result2, var_s0);
            ++var_s0;
            ++var_s1;
        } while (var_s0 < MEM_W(4, S32(D_80098E40) + MEM_W(0x1928, arg0) * 8));
    }
    const int32_t result3 = frame.call(func_80058B08, temp_s5);
    frame.call(func_8004F7B8, temp_s4, result3);
    const int32_t temp_v0 = MEM_W(0x204c, arg0);
    const int32_t temp_t1 = temp_v0 - 1;
    if (MEM_W(0x1f94, arg0 + temp_v0 * 4) == 0x21) {
        MEM_W(0x204c, arg0) = temp_t1;
        MEM_W(0x1f98, arg0 + temp_t1 * 4) = 0x23;
        ++MEM_W(0x204c, arg0);
    }
}

extern "C" void func_800550D0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80050030, arg0 + 0x1C3C, 0x18);
    frame.call(func_80050030, arg0 + 0x1CB8, 0x13);
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
    frame.call(func_8004F63C, arg0 + 0x1934, 0);
}

extern "C" void func_8005512C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80050030, arg0 + 0x1C3C, 0x29);
    frame.call(func_80050030, arg0 + 0x1CB8, 0x13);
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
    frame.call(func_8004F63C, arg0 + 0x1934, 0);
}

extern "C" void func_80055188(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_80050030, arg0 + 0x1C3C, 2);
    frame.call(func_80050030, arg0 + 0x1CB8, 0x24);
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
    frame.call(func_8004F63C, arg0 + 0x1934, 0);
    MEM_W(0x1f98, arg0) = 0;
    MEM_W(0x1f9c, arg0) = 9;
    MEM_W(0x1fa0, arg0) = 0x24;
    MEM_W(0x204c, arg0) = 2;
}

extern "C" void func_800551F8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80050030, arg0 + 0x1C3C, 0x37);
    frame.call(func_80050030, arg0 + 0x1CB8, 0x27);
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
    frame.call(func_8004F63C, arg0 + 0x1934, 0);
}

extern "C" void func_80055254(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80050030, arg0 + 0x1C3C, 0x18);
    frame.call(func_80050030, arg0 + 0x1CB8, 0x27);
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
    frame.call(func_8004F63C, arg0 + 0x1934, 0);
}

extern "C" void func_800552B0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    if (MEM_W(0, D_80099AF0) == 1) {
        frame.call(func_80050030, arg0 + 0x1C3C, 0x29);
        frame.call(func_80050030, arg0 + 0x1CB8, 0x27);
    } else {
        frame.call(func_80050030, arg0 + 0x1C3C, 0x2A);
        frame.call(func_80050030, arg0 + 0x1CB8, 0x28);
    }
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
    frame.call(func_8004F63C, arg0 + 0x1934, 0);
}

extern "C" void func_80055334(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    int32_t result1 = 0, result2 = 0, result3 = 0, result4 = 0, result5 = 0, result6 = 0, result7 = 0, result8 = 0, result9 = 0, result10 = 0, sp2C = 0, sp28 = 0, var_s0 = 0, var_s1 = 0, var_s1_2 = 0, temp_s0 = 0, temp_s0_2 = 0, temp_s1 = 0, var_s0_2 = 0, var_s2 = 0, temp_s0_3 = 0;
    if (MEM_W(0, D_80099AF0) == 1) {
        if (MEM_W(0x192c, arg0) != 9) {
            MEM_W(0x1930, arg0) = 9;
        }
        frame.call(func_80050030, arg0 + 0x1C3C, 0x2E);
        frame.call(func_80050030, arg0 + 0x1CB8, 0x1B);
    } else {
        if (MEM_W(0x192c, arg0) != 0xA) {
            MEM_W(0x1930, arg0) = 0xA;
        }
        frame.call(func_80050030, arg0 + 0x1C3C, 0x2F);
        frame.call(func_80050030, arg0 + 0x1CB8, 0x1C);
    }
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
    temp_s0 = arg0 + 0x1934;
    frame.call(func_8004F63C, temp_s0, 0);
    sp2C = frame.call(func_80066928, D_80097D00);
    sp28 = frame.call(func_80066940, D_80097D00);
    frame.call(func_8006F63C, D_8009E1D8);
    frame.call(func_8006F63C, D_8009E1F4, sp2C);
    frame.call(func_8006F63C, D_8009E200, sp28);
    result1 = frame.call(func_80066908, D_80097D00);
    frame.call(func_8006F63C, D_8009E210, result1);
    result2 = frame.call(func_80066914, D_80097D00);
    frame.call(func_8006F63C, D_8009E228, result2);
    frame.call(func_80066958, D_80097D00);
    if (MEM_W(0x2054, arg0) != 3) {
        result3 = frame.call(func_80066C7C, D_80097D00, sp2C);
        result4 = frame.call(func_80056930, result3);
        frame.call(func_8004F694, temp_s0, result4, 2);
    } else {
        result5 = frame.call(func_80066C7C, D_80097D00, sp2C);
        result6 = frame.call(func_80056930, result5);
        frame.call(func_8004F694, temp_s0, result6, 2);
    }
    frame.call(func_80002060, D_800DF8F8, sp2C * 0xA0 + sp28 * 0x14 + MEM_W(0, D_80095684) * 0x14 + 0xA37E0, 0xAA2B0, 0x14);
    var_s0 = S32(D_800DF820);
    var_s1 = S32(D_800DF830);
    do {
        frame.call(func_80002060, var_s1, MEM_W(0xd8, var_s0) + 0xA37E0, 0xAA2B0, 0x28);
        var_s0 += 4;
        var_s1 += 0x28;
    } while (U32(var_s0) < U32(S32(D_800DF834)));
    var_s1_2 = S32(D_800DF830);
    var_s2 = 0;
    var_s0_2 = arg0 + 0x1D34;
    do {
        frame.call(func_80050BDC, var_s0_2, var_s2 + 2, var_s1_2, 0);
        frame.call(func_80050FC4, var_s0_2, 0x8F, 0xB2, 0xCC);
        frame.call(func_80051010, var_s0_2, 1);
        ++var_s2;
        var_s1_2 += 0x28;
        var_s0_2 += 0x38;
    } while (var_s2 != 5);
    temp_s1 = arg0 + 0x1E4C;
    result7 = frame.call(func_80066C7C, D_80097D00, sp2C);
    result8 = frame.call(func_8005694C, result7);
    frame.call(func_80050BDC, temp_s1, 7, result8, 0);
    temp_s0_2 = arg0 + 0x1E84;
    result9 = frame.call(func_80066C7C, D_80097D00, sp2C);
    result10 = frame.call(func_80056930, result9);
    frame.call(func_80050BDC, temp_s0_2, 8, result10, 0);
    frame.call(func_80050FC4, temp_s1, 0xFF, 0x9C, 0x19);
    frame.call(func_80051010, temp_s1, 1);
    frame.call(func_80050FC4, temp_s0_2, 0xFF, 0x9C, 0x19);
    frame.call(func_80051010, temp_s0_2, 1);
    temp_s0_3 = sp2C * 0x10 + S32(D_800958AC);
    frame.call(func_8006C958, arg0 + 0xA0, MEM_W(0, temp_s0_3));
    frame.call(func_8006C958, arg0 + 0xC0, MEM_W(4, temp_s0_3));
    frame.call(func_8006C958, arg0 + 0x100, MEM_W(8, temp_s0_3));
    switch (sp28) {
    case 5:
        frame.call(func_8006C958, arg0 + 0xE0, MEM_W(0, S32(D_80095800) + sp2C * 0xC));
        return;
    case 6:
        frame.call(func_8006C958, arg0 + 0xE0, MEM_W(0, S32(D_800957FC) + sp2C * 0xC));
        return;
    default:
        frame.call(func_8006C958, arg0 + 0xE0, MEM_W(0, S32(D_800957F8) + sp2C * 0xC));
        return;
    }
}

extern "C" void func_80055760(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_80050030, arg0 + 0x1C3C, 0x36);
    frame.call(func_80050030, arg0 + 0x1CB8, 0x24);
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
    frame.call(func_8004F63C, arg0 + 0x1934, 0);
    MEM_W(0x204c, arg0) = 1;
    MEM_W(0x1f98, arg0) = 2;
}

extern "C" void func_800557C4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80050030, arg0 + 0x1C3C, 0x36);
    frame.call(func_80050030, arg0 + 0x1CB8, 0x2D);
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
    frame.call(func_8004F63C, arg0 + 0x1934, 0);
}

extern "C" void func_80055820(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(0x1bd4, arg0) = 0x95;
    frame.call(func_80050030, arg0 + 0x1C3C, 0);
    frame.call(func_80050030, arg0 + 0x1CB8, 0x2C);
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
    const int32_t temp_a0 = arg0 + 0x1934;
    const int32_t sp24 = temp_a0;
    frame.call(func_8004F63C, temp_a0, 0);
    frame.call(func_8004F694, temp_a0, D_8009E240, 2);
}

extern "C" void func_80055894(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(0x1bd4, arg0) = 0x9F;
    frame.call(func_80050030, arg0 + 0x1C3C, 1);
    frame.call(func_80050030, arg0 + 0x1CB8, 0x2C);
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
    const int32_t temp_a0 = arg0 + 0x1934;
    const int32_t sp24 = temp_a0;
    frame.call(func_8004F63C, temp_a0, 0);
    frame.call(func_8004F694, temp_a0, D_8009E250, 2);
}

extern "C" void func_80055908(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    if (MEM_W(0, D_80099AF0) == 1) {
        frame.call(func_80050030, arg0 + 0x1C3C, 0xB);
        frame.call(func_80050030, arg0 + 0x1CB8, 0x16);
    } else {
        frame.call(func_80050030, arg0 + 0x1C3C, 0xC);
        frame.call(func_80050030, arg0 + 0x1CB8, 0x17);
    }
    MEM_W(0x1bd4, arg0) = 0x92;
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
    const int32_t temp_a0 = arg0 + 0x1934;
    const int32_t sp24 = temp_a0;
    frame.call(func_8004F63C, temp_a0, 0);
    const int32_t result1 = frame.call(func_80066D54, D_80097D00);
    const int32_t result2 = frame.call(func_800573F8, result1);
    frame.call(func_8004F694, temp_a0, result2, 2);
}

extern "C" void func_800559BC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    uint32_t temp_t6 = 0;
    temp_t6 = U32(MEM_W(0x2054, arg0));
    switch (temp_t6) {
    case 1:
        frame.call(func_80055EBC, arg0);
        return;
    case 2:
        frame.call(func_80056078, arg0);
        return;
    case 3:
        frame.call(func_80055D78, arg0);
        return;
    case 4:
        frame.call(func_80056118, arg0);
        return;
    case 5:
        frame.call(func_80055CE8, arg0);
        return;
    case 6:
        frame.call(func_80055BA4, arg0);
        return;
    case 7:
        frame.call(func_80055E1C, arg0);
        return;
    case 8:
        frame.call(func_80055A84, arg0);
        return;
    default:
        frame.call(func_8006F63C, D_8009E260);
        return;
    }
}

extern "C" void func_80055A84(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    int32_t temp_a0 = 0, temp_t8 = 0, var_v1 = 0;
    var_v1 = MEM_BU(0x2050, arg0);
    switch (var_v1) {
    case 0:
        frame.call(func_80053008, arg0);
        if (MEM_W(0x192c, arg0) != MEM_W(0x1930, arg0)) {
            MEM_W(0, D_800927A4) = MEM_W(0, D_800927A4) >> 1;
        }
block_14:;
        var_v1 = MEM_BU(0x2050, arg0);
        break;
    case 1:
        if (MEM_W(0x192c, arg0) != MEM_W(0x1930, arg0)) {
            MEM_W(0, D_800927A4) = MEM_W(0, D_800927A4) >> 1;
            goto block_14;
        }
        break;
    case 2:
        if (MEM_W(0x192c, arg0) != MEM_W(0x1930, arg0)) {
            MEM_W(0, D_800927A4) = 0;
            goto block_14;
        }
        break;
    case 6:
        temp_a0 = MEM_W(0x1930, arg0);
        if (MEM_W(0x192c, arg0) != temp_a0) {
            MEM_W(0x192c, arg0) = temp_a0;
            MEM_B(0x2058, arg0) = 1;
            frame.call(func_800441D8, temp_a0);
            goto block_14;
        }
        break;
    }
    temp_t8 = var_v1 + 1;
    MEM_B(0x2050, arg0) = temp_t8;
    if ((temp_t8 & 0xFF) >= 0xB) {
        MEM_W(0x2054, arg0) = 0;
        MEM_B(0x2050, arg0) = 0U;
    }
}

extern "C" void func_80055BA4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_a0 = 0, temp_t8 = 0, var_v1 = 0;
    var_v1 = MEM_BU(0x2050, arg0);
    switch (var_v1) {
    case 0:
        frame.call(func_80053008, arg0);
        frame.call(func_8005003C, arg0 + 0x1C3C, 1);
        frame.call(func_8005003C, arg0 + 0x1CB8, 1);
        frame.call(func_80057D50, arg0 + 0x128, 0);
        frame.call(func_8004F8A4, arg0 + 0x1934);
        if (MEM_W(0x192c, arg0) != MEM_W(0x1930, arg0)) {
            MEM_W(0, D_800927A4) = MEM_W(0, D_800927A4) >> 1;
        }
block_14:;
        var_v1 = MEM_BU(0x2050, arg0);
        break;
    case 1:
        if (MEM_W(0x192c, arg0) != MEM_W(0x1930, arg0)) {
            MEM_W(0, D_800927A4) = MEM_W(0, D_800927A4) >> 1;
            goto block_14;
        }
        break;
    case 2:
        if (MEM_W(0x192c, arg0) != MEM_W(0x1930, arg0)) {
            MEM_W(0, D_800927A4) = 0;
            goto block_14;
        }
        break;
    case 6:
        temp_a0 = MEM_W(0x1930, arg0);
        if (MEM_W(0x192c, arg0) != temp_a0) {
            MEM_W(0x192c, arg0) = temp_a0;
            MEM_B(0x2058, arg0) = 1;
            frame.call(func_800441D8, temp_a0);
            goto block_14;
        }
        break;
    }
    temp_t8 = var_v1 + 1;
    MEM_B(0x2050, arg0) = temp_t8;
    if ((temp_t8 & 0xFF) >= 0x10) {
        MEM_W(0x2054, arg0) = 0;
        MEM_B(0x2050, arg0) = 0U;
    }
}

extern "C" void func_80055CE8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_t6 = 0, var_v0 = 0;
    var_v0 = MEM_BU(0x2050, arg0);
    switch (var_v0) {
    case 0:
        frame.call(func_80057D50, arg0 + 0x128, 0);
        frame.call(func_8004F894, arg0 + 0x1934);
        frame.call(func_8004F894, arg0 + 0x1A84);
block_5:;
        var_v0 = MEM_BU(0x2050, arg0);
        break;
    case 20:
        frame.call(func_80053008, arg0);
        goto block_5;
    }
    temp_t6 = var_v0 + 1;
    MEM_B(0x2050, arg0) = temp_t6;
    if ((temp_t6 & 0xFF) >= 0x15) {
        MEM_W(0x2054, arg0) = 0;
        MEM_B(0x2050, arg0) = 0U;
    }
}

extern "C" void func_80055D78(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t result1 = 0, sp20 = 0, temp_a0 = 0, temp_t6 = 0, var_v0 = 0;
    var_v0 = MEM_BU(0x2050, arg0);
    if (var_v0 != 0) {
        temp_a0 = arg0 + 0x1A84;
        if (var_v0 != 8) {
        } else {
            sp20 = temp_a0;
            if (S32(frame.call(func_8004F654, temp_a0)) != 0) {
                result1 = frame.call(func_80058B08, arg0 + 0x128);
                frame.call(func_8004F7B8, sp20, result1);
            }
            frame.call(func_80053008, arg0);
            goto block_7;
        }
    } else {
        frame.call(func_80057D50, arg0 + 0x128, 1);
block_7:;
        var_v0 = MEM_BU(0x2050, arg0);
    }
    temp_t6 = var_v0 + 1;
    MEM_B(0x2050, arg0) = temp_t6;
    if ((temp_t6 & 0xFF) >= 0x10) {
        MEM_W(0x2054, arg0) = 0;
        MEM_B(0x2050, arg0) = 0U;
    }
}

extern "C" void func_80055E1C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_t6 = 0, var_v1 = 0;
    var_v1 = MEM_BU(0x2050, arg0);
    switch (var_v1) {
    case 0:
        frame.call(func_80057D50, arg0 + 0x128, 1);
        frame.call(func_8004F894, arg0 + 0x1934);
block_7:;
        var_v1 = MEM_BU(0x2050, arg0);
        break;
    case 8:
        frame.call(func_80053008, arg0);
        goto block_7;
    case 10:
        frame.call(func_8004F8A4, arg0 + 0x1934);
        goto block_7;
    }
    temp_t6 = var_v1 + 1;
    MEM_B(0x2050, arg0) = temp_t6;
    if ((temp_t6 & 0xFF) >= 0x10) {
        MEM_W(0x2054, arg0) = 0;
        MEM_B(0x2050, arg0) = 0U;
    }
}

extern "C" void func_80055EBC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_a0 = 0, temp_t3 = 0, var_v0 = 0;
    var_v0 = MEM_BU(0x2050, arg0);
    switch (var_v0) {
    case 0:
        frame.call(func_8004F894, arg0 + 0x1934);
        frame.call(func_80057D50, arg0 + 0x128, 0);
block_20:;
        var_v0 = MEM_BU(0x2050, arg0);
        break;
    case 3:
        frame.call(func_8005003C, arg0 + 0x1C3C, 0);
        frame.call(func_8004F894, arg0 + 0x1A84);
        goto block_20;
    case 6:
        frame.call(func_8005003C, arg0 + 0x1CB8, 0);
        goto block_20;
    case 13:
        frame.call(func_80053008, arg0);
        if (MEM_W(0x192c, arg0) != MEM_W(0x1930, arg0)) {
            MEM_W(0, D_800927A4) = MEM_W(0, D_800927A4) >> 1;
        }
        goto block_20;
    case 14:
        if (MEM_W(0x192c, arg0) != MEM_W(0x1930, arg0)) {
            MEM_W(0, D_800927A4) = MEM_W(0, D_800927A4) >> 1;
            goto block_20;
        }
        break;
    case 15:
        if (MEM_W(0x192c, arg0) != MEM_W(0x1930, arg0)) {
            MEM_W(0, D_800927A4) = MEM_W(0, D_800927A4) >> 1;
            goto block_20;
        }
        break;
    case 16:
        if (MEM_W(0x192c, arg0) != MEM_W(0x1930, arg0)) {
            MEM_W(0, D_800927A4) = 0;
        }
        frame.call(func_800505C4, arg0 + 0x1BDC);
        goto block_20;
    case 17:
        frame.call(func_8004F8A4, arg0 + 0x1934);
        goto block_20;
    case 19:
        frame.call(func_800505C4, arg0 + 0x1C0C);
        goto block_20;
    case 20:
        frame.call(func_8004F8A4, arg0 + 0x1A84);
        goto block_20;
    case 21:
        temp_a0 = MEM_W(0x1930, arg0);
        if (MEM_W(0x192c, arg0) != temp_a0) {
            MEM_W(0x192c, arg0) = temp_a0;
            MEM_B(0x2058, arg0) = 1;
            frame.call(func_800441D8, temp_a0);
            goto block_20;
        }
        break;
    }
    temp_t3 = var_v0 + 1;
    MEM_B(0x2050, arg0) = temp_t3;
    if ((temp_t3 & 0xFF) >= 0x16) {
        MEM_W(0x2054, arg0) = 0;
        MEM_B(0x2050, arg0) = 0U;
    }
}

extern "C" void func_80056078(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_v0 = MEM_BU(0x2050, arg0);
    const int32_t temp_a0 = arg0 + 0x1934;
    if (var_v0 == 0) {
        int32_t sp20 = temp_a0;
        if (S32(frame.call(func_8004F654, temp_a0)) != 0) {
            const int32_t result1 = frame.call(func_80058B08, arg0 + 0x128);
            frame.call(func_8004F7B8, sp20, result1);
        }
        const int32_t temp_a0_2 = arg0 + 0x1A84;
        sp20 = temp_a0_2;
        if (S32(frame.call(func_8004F654, temp_a0_2)) != 0) {
            const int32_t result2 = frame.call(func_80058B08, arg0 + 0x128);
            frame.call(func_8004F7B8, sp20, result2);
        }
        var_v0 = MEM_BU(0x2050, arg0);
    }
    const int32_t temp_t6 = var_v0 + 1;
    MEM_B(0x2050, arg0) = temp_t6;
    if ((temp_t6 & 0xFF) >= 5) {
        MEM_W(0x2054, arg0) = 0;
        MEM_B(0x2050, arg0) = 0U;
    }
}

extern "C" void func_80056118(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t temp_v0 = MEM_W(0x1f6c, arg0);
    const int32_t temp_v1 = MEM_W(0x1f64, arg0);
    if (temp_v0 < temp_v1) {
        if (temp_v0 == 0 && temp_v1 == 6) {
            MEM_B(0x2050, arg0) = 3U;
            MEM_W(0x1f78, arg0) = 0x4F;
        } else {
            MEM_W(0x1f78, arg0) -= 4;
        }
    } else if (temp_v1 < temp_v0) {
        if (temp_v0 == 6 && temp_v1 == 0) {
            MEM_B(0x2050, arg0) = 3U;
            MEM_W(0x1f78, arg0) = 0x97;
        } else {
            MEM_W(0x1f78, arg0) += 4;
        }
    }
    const int32_t temp_v0_2 = MEM_W(0x1f70, arg0);
    const int32_t temp_v1_2 = MEM_W(0x1f68, arg0);
    if (temp_v0_2 < temp_v1_2) {
        if (temp_v0_2 == 0 && temp_v1_2 == 6) {
            MEM_B(0x2050, arg0) = 3U;
            MEM_W(0x1f74, arg0) = 0x19;
        } else {
            MEM_W(0x1f74, arg0) -= 5;
        }
    } else if (temp_v1_2 < temp_v0_2) {
        if (temp_v0_2 == 6 && temp_v1_2 == 0) {
            MEM_B(0x2050, arg0) = 3U;
            MEM_W(0x1f74, arg0) = 0x73;
        } else {
            MEM_W(0x1f74, arg0) += 5;
        }
    }
    const int32_t temp_t3 = MEM_BU(0x2050, arg0) + 1;
    const int32_t temp_at = (temp_t3 & 0xFF) < 3;
    MEM_B(0x2050, arg0) = temp_t3;
    if (temp_at == 0) {
        MEM_W(0x2054, arg0) = 0;
        MEM_B(0x2050, arg0) = 0U;
        MEM_W(0x1f64, arg0) = MEM_W(0x1f6c, arg0);
        MEM_W(0x1f68, arg0) = MEM_W(0x1f70, arg0);
    }
}

extern "C" void func_80056248(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t sp20 = 0, temp_a0_2 = 0, var_v0 = 0, var_v0_2 = 0, var_v1 = 0, var_v1_2 = 0, temp_a0 = 0, temp_a1 = 0, temp_a2 = 0, temp_t5 = 0, temp_t6 = 0, temp_v0 = 0;
    temp_a2 = MEM_BU(0x1f88, arg0);
    var_v1 = 0;
    var_v0 = arg0;
    if (temp_a2 != 0) {
        do {
            temp_t6 = MEM_BU(0x1f89, var_v0);
            ++var_v1;
            ++var_v0;
        } while (temp_t6 != 0);
    }
    if (var_v1 >= 0xC) {
        temp_a0 = MEM_BU(0, S32(D_80095650) + (MEM_W(0x1f64, arg0) * 7 + MEM_W(0x1f68, arg0)));
        if (temp_a0 != 0x7E && temp_a0 != 0x3C) {
            goto block_18;
        }
    }
    temp_a1 = MEM_BU(0, S32(D_80095650) + (MEM_W(0x1f64, arg0) * 7 + MEM_W(0x1f68, arg0)));
    if (temp_a1 == 0x7E) {
        ctx->r2 = 1;
        return;
    }
    if (temp_a1 == 0x3C) {
        var_v1_2 = 0;
        if (temp_a2 != 0) {
            var_v0_2 = arg0;
            do {
                temp_t5 = MEM_BU(0x1f89, var_v0_2);
                ++var_v1_2;
                ++var_v0_2;
            } while (temp_t5 != 0);
        }
        if (var_v1_2 > 0) {
            MEM_B(0x1f87, arg0 + var_v1_2) = 0;
        }
    } else {
        temp_v0 = arg0 + var_v1;
        if (temp_a1 == 0x20) {
            MEM_B(0x1f88, temp_v0) = 0x20U;
        } else {
            MEM_B(0x1f88, temp_v0) = temp_a1;
        }
    }
    temp_a0_2 = arg0 + 0x1D6C;
    sp20 = temp_a0_2;
    frame.call(func_80050BDC, temp_a0_2, 1, arg0 + 0x1F88, 0);
    frame.call(func_80051010, temp_a0_2, 1);
block_18:;
    ctx->r2 = 0;
}

extern "C" void func_80056390(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    MEM_W(8, arg0) = arg1;
    MEM_B(0, arg0) = 0;
    MEM_B(1, arg0) = int8_t(arg2 & 0xFF);
    MEM_W(4, arg0) = 0;
    MEM_W(0xc, arg0) = 0;
    MEM_W(0x10, arg0) = 0;
}

extern "C" void func_800563BC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, S32(D_80081030) + (MEM_W(8, arg0) << 7)));
}

extern "C" void func_800563D8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(4, arg0);
}

extern "C" void func_800563E4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(4, arg0) = arg1;
}

extern "C" void func_800563F0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(8, arg0);
}

extern "C" void func_800563FC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, S32(D_800810A8) + (MEM_W(8, arg0) << 7)));
}

extern "C" void func_80056418(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, S32(D_8008106C) + (MEM_W(8, arg0) << 7)));
}

extern "C" void func_80056434(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, S32(D_80081074) + (MEM_W(8, arg0) << 7)));
}

extern "C" void func_80056450(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, S32(D_80081078) + (MEM_W(8, arg0) << 7)));
}

extern "C" void func_8005646C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, S32(D_8008107C) + (MEM_W(8, arg0) << 7)));
}

extern "C" void func_80056488(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, S32(D_80081080) + (MEM_W(8, arg0) << 7)));
}

extern "C" void func_800564A4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, S32(D_80081084) + (MEM_W(8, arg0) << 7)));
}

extern "C" void func_800564C0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, S32(D_80081088) + (MEM_W(8, arg0) << 7)));
}

extern "C" void func_800564DC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, S32(D_8008108C) + (MEM_W(8, arg0) << 7)));
}

extern "C" void func_800564F8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, S32(D_80081090) + (MEM_W(8, arg0) << 7)));
}

extern "C" void func_80056514(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, S32(D_80081094) + (MEM_W(8, arg0) << 7)));
}

extern "C" void func_80056530(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, S32(D_80081098) + (MEM_W(8, arg0) << 7)));
}

extern "C" void func_8005654C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, S32(D_8008109C) + (MEM_W(8, arg0) << 7)));
}

extern "C" void func_80056568(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, S32(D_800810A0) + (MEM_W(8, arg0) << 7)));
}

extern "C" void func_80056584(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, S32(D_800810A4) + (MEM_W(8, arg0) << 7)));
}

extern "C" void func_800565A0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, S32(D_80081070) + (MEM_W(8, arg0) << 7)));
}

extern "C" void func_800565BC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t temp_t6 = arg1 & 0xFF;
    MEM_B(0, arg0) = temp_t6;
    if (temp_t6 != 0) {
        MEM_B(1, arg0) = 1;
    }
}

extern "C" void func_800565F8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_B(1, arg0) = int8_t(arg1 & 0xFF);
}

extern "C" void func_80056610(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    if (MEM_W(0x10, arg0) < MEM_W(0xc, arg0) * 2) {
        ctx->r2 = 1;
        return;
    }
    ctx->r2 = 0;
}

extern "C" void func_8005663C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0xc, arg0) = 0;
    MEM_W(0x10, arg0) = 0;
}

extern "C" void func_8005664C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ++MEM_W(0xc, arg0);
    ++MEM_W(0x10, arg0);
}

extern "C" void func_8005666C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ++MEM_W(0x10, arg0);
}

extern "C" void func_80056680(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    int32_t temp_t6 = 0;
    temp_t6 = arg3 & 0xFF;
    MEM_B(0x10, arg0) = temp_t6;
    MEM_W(0, arg0) = arg1;
    MEM_W(0x1c, arg0) = 8;
    MEM_B(0x20, arg0) = 0;
    MEM_W(0x24, arg0) = 0;
    MEM_W(0x18, arg0) = 0;
    switch (arg1) {
    case 1:
        MEM_W(0xc, arg0) = arg2 + 0x28;
        MEM_W(8, arg0) = arg2 + 0x14;
        MEM_W(4, arg0) = arg2;
        MEM_W(0x14, arg0) = 3;
        return;
    case 0:
        MEM_W(0xc, arg0) = arg2 + 0xA0;
        MEM_W(8, arg0) = arg2 + 0x8C;
        MEM_W(4, arg0) = arg2 + 0x78;
        MEM_W(0x14, arg0) = 3;
        return;
    case 2:
        MEM_W(0xc, arg0) = arg2 + 0xDC;
        MEM_W(8, arg0) = arg2 + 0xC8;
        MEM_W(4, arg0) = arg2 + 0xB4;
        MEM_W(0x14, arg0) = 3;
        return;
    case 3:
        MEM_W(0xc, arg0) = arg2 + 0x64;
        MEM_W(8, arg0) = arg2 + 0x50;
        MEM_W(4, arg0) = arg2 + 0x3C;
        MEM_W(0x14, arg0) = 3;
        return;
    case 4:
        MEM_W(8, arg0) = arg2 + 0x12C;
        MEM_W(4, arg0) = arg2 + 0x118;
        MEM_W(0x14, arg0) = 2;
        return;
    case 5:
        MEM_W(8, arg0) = arg2 + 0x104;
        MEM_W(4, arg0) = arg2 + 0xF0;
        MEM_W(0x14, arg0) = 2;
        return;
    case 6:
        MEM_W(4, arg0) = arg2 + 0x140;
        MEM_W(0x14, arg0) = 1;
        return;
    case 7:
        MEM_W(0xc, arg0) = arg2 + 0x17C;
        MEM_W(8, arg0) = arg2 + 0x168;
        MEM_W(4, arg0) = arg2 + 0x154;
        MEM_W(0x14, arg0) = 3;
        return;
    case 8:
        MEM_W(0xc, arg0) = arg2 + 0x1B8;
        MEM_W(8, arg0) = arg2 + 0x1A4;
        MEM_W(4, arg0) = arg2 + 0x190;
        MEM_W(0x14, arg0) = 3;
        return;
    case 9:
        MEM_W(0xc, arg0) = arg2 + 0x1F4;
        MEM_W(8, arg0) = arg2 + 0x1E0;
        MEM_W(4, arg0) = arg2 + 0x1CC;
        MEM_W(0x14, arg0) = 3;
        return;
    case 10:
        MEM_W(8, arg0) = arg2 + 0x21C;
        MEM_W(4, arg0) = arg2 + 0x208;
        MEM_W(0x14, arg0) = 2;
        return;
    case 11:
        MEM_W(8, arg0) = arg2 + 0x244;
        MEM_W(4, arg0) = arg2 + 0x230;
        MEM_W(0x14, arg0) = 2;
        return;
    case 12:
        MEM_W(8, arg0) = arg2 + 0x26C;
        MEM_W(4, arg0) = arg2 + 0x258;
        MEM_W(0xc, arg0) = arg2 + 0x2A8;
        MEM_W(0x14, arg0) = 2;
        return;
    case 13:
        MEM_W(4, arg0) = arg2 + 0x280;
        MEM_W(0x14, arg0) = 1;
        return;
    case 14:
        MEM_W(4, arg0) = arg2 + 0x294;
        MEM_W(0x14, arg0) = 1;
        return;
    default:
        frame.call(func_8006F63C, D_8009E7D8, temp_t6);
        return;
    }
}

extern "C" void func_800568B4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    MEM_B(0x10, arg0) = 0;
    MEM_B(0x20, arg0) = 0;
    MEM_W(0x24, arg0) = 0;
    int32_t var_s1 = 0;
    int32_t var_s0 = arg0;
    if (MEM_W(0x14, arg0) > 0) {
        do {
            frame.call(func_800565BC, MEM_W(4, var_s0), 0);
            frame.call(func_8005663C, MEM_W(4, var_s0));
            ++var_s1;
            var_s0 += 4;
        } while (var_s1 < MEM_W(0x14, arg0));
    }
}

extern "C" void func_80056930(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, S32(D_80095690) + MEM_W(0, arg0) * 4));
}

extern "C" void func_8005694C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, S32(D_800956CC) + MEM_W(0, arg0) * 4));
}

extern "C" void func_80056968(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(0, arg0);
}

extern "C" void func_80056980(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    uint8_t sp2F = 0;
    int32_t var_s0 = 0, var_s1 = 0;
    sp2F = 0;
    var_s0 = 0;
    var_s1 = arg0;
    if (MEM_W(0x14, arg0) > 0) {
loop_1:;
        if (S32(frame.call(func_800565E0, MEM_W(4, var_s1))) != 0) {
            sp2F = 1;
        } else {
            ++var_s0;
            var_s1 += 4;
            if (var_s0 < MEM_W(0x14, arg0)) {
                goto loop_1;
            }
        }
    }
    ctx->r2 = sp2F;
}

extern "C" void func_800569FC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_B(0x10, arg0) = int8_t(arg1 & 0xFF);
}

extern "C" void func_80056A14(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x30);
    int32_t temp_v0 = 0, temp_v0_2 = 0, var_s0 = 0, var_s2 = 0, var_v1 = 0;
    MEM_W(0x1c, arg0) = 8;
    var_s2 = 0;
    var_s0 = arg0;
    if (MEM_W(0x14, arg0) > 0) {
        do {
            temp_v0 = frame.call(func_800565A0, MEM_W(4, var_s0));
            var_v1 = temp_v0;
            if (MEM_W(0x24, arg0) >= 2) {
                var_v1 = temp_v0 + 1;
            }
            if (var_v1 >= arg1 && S32(frame.call(func_800565E0, MEM_W(4, var_s0))) == 0) {
                frame.call(func_800565BC, MEM_W(4, var_s0), 1);
                temp_v0_2 = frame.call(func_80056418, MEM_W(4, var_s0));
                switch (temp_v0_2) {
                case 0:
                    MEM_W(0x1c, arg0) = 2;
                    break;
                case 1:
                    MEM_W(0x1c, arg0) = 1;
                    break;
                case 2:
                    MEM_W(0x1c, arg0) = 0;
                    break;
                }
            }
            ++var_s2;
            var_s0 += 4;
        } while (var_s2 < MEM_W(0x14, arg0));
    }
}

extern "C" void func_80056B18(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s1 = 0;
    int32_t var_s0 = arg0;
    if (MEM_W(0x14, arg0) > 0) {
        do {
            if (S32(frame.call(func_800565EC, MEM_W(4, var_s0))) != 0) {
                MEM_B(0x10, arg0) = 1;
            }
            ++var_s1;
            var_s0 += 4;
        } while (var_s1 < MEM_W(0x14, arg0));
    }
}

extern "C" void func_80056B9C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    if (MEM_W(0, arg0) == 0xC && arg1 < 4) {
        MEM_W(0x14, arg0) = arg1;
    }
}

extern "C" void func_80056BC0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    MEM_W(0x18, arg0) = arg1;
    if (arg1 >= MEM_W(0x14, arg0)) {
        ctx->r2 = MEM_W(4, arg0);
        return;
    }
    ctx->r2 = MEM_W(4, arg0 + arg1 * 4);
}

extern "C" void func_80056BEC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t temp_v0 = MEM_W(0x14, arg0);
    const int32_t temp_t7 = MEM_W(0x18, arg0) + 1;
    const int32_t temp_at = temp_t7 < temp_v0;
    MEM_W(0x18, arg0) = temp_t7;
    int32_t var_v1 = temp_t7;
    if (temp_at == 0) {
        var_v1 = temp_t7 - temp_v0;
        MEM_W(0x18, arg0) = var_v1;
    }
    ctx->r2 = MEM_W(4, arg0 + var_v1 * 4);
}

extern "C" void func_80056C24(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t temp_t7 = MEM_W(0x18, arg0) - 1;
    MEM_W(0x18, arg0) = temp_t7;
    int32_t var_v1 = temp_t7;
    if (temp_t7 < 0) {
        var_v1 = temp_t7 + MEM_W(0x14, arg0);
        MEM_W(0x18, arg0) = var_v1;
    }
    ctx->r2 = MEM_W(4, arg0 + var_v1 * 4);
}

extern "C" void func_80056C58(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(0x18, arg0);
}

extern "C" void func_80056C64(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(0x1c, arg0);
}

extern "C" void func_80056C70(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0x1c, arg0) = 8;
}

extern "C" void func_80056C8C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_B(0x20, arg0) = int8_t(arg1 & 0xFF);
}

extern "C" void func_80056CA4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(0x24, arg0);
}

extern "C" void func_80056CB0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0x24, arg0) = arg1;
}

extern "C" void func_80056CBC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t temp_t7 = 0, var_a1 = 0, var_v0 = 0, var_v1 = 0;
    var_a1 = arg1;
    var_v1 = MEM_BU(0, var_a1);
    var_v0 = 0;
    if (var_v1 != 0) {
loop_1:;
        MEM_B(0, arg0 + var_v0) = var_v1;
        var_v1 = MEM_BU(1, var_a1);
        temp_t7 = (var_v0 + 1) & 0xFF;
        var_v0 = temp_t7;
        ++var_a1;
        if (var_v1 != 0) {
            if (temp_t7 < 0xC) {
                goto loop_1;
            }
        }
    }
    MEM_B(0, arg0 + var_v0) = 0;
    MEM_W(0x10, arg0) = 0;
    MEM_W(0x18, arg0) = 0;
    MEM_W(0x1c, arg0) = 0;
    MEM_W(0x20, arg0) = 0;
    MEM_W(0x24, arg0) = 0;
    MEM_W(0x28, arg0) = 0;
    MEM_W(0x14, arg0) = 0x1E;
}

extern "C" void func_80056D24(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = arg0;
}

extern "C" void func_80056D30(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(0x28, arg0);
}

extern "C" void func_80056D3C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0x28, arg0) = arg1;
}

extern "C" void func_80056D48(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(0x24, arg0);
}

extern "C" void func_80056D54(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    MEM_W(0x24, arg0) += TRUNC_W_S(arg1);
}

extern "C" void func_80056D7C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(0x10, arg0);
}

extern "C" void func_80056D88(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    MEM_W(0x10, arg0) = arg1;
    if (arg1 >= 0x05F5E101) {
        MEM_W(0x10, arg0) = 0x05F5E0FF;
    }
}

extern "C" void func_80056DB0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t temp_t7 = MEM_W(0x10, arg0) + arg1;
    const int32_t temp_at = temp_t7 < 0x05F5E101;
    MEM_W(0x10, arg0) = temp_t7;
    if (temp_at == 0) {
        MEM_W(0x10, arg0) = 0x05F5E0FF;
    }
}

extern "C" void func_80056DE0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t var_a0 = 0, temp_t9 = 0, temp_v0 = 0, var_v1 = 0;
    temp_v0 = MEM_W(0x10, arg0);
    var_v1 = 0;
    if (temp_v0 >= MEM_W(0, D_80095744)) {
        var_a0 = S32(S32(D_80095744));
loop_2:;
        temp_t9 = MEM_W(4, var_a0);
        ++var_v1;
        var_a0 += 4;
        if (temp_v0 >= temp_t9) {
            if (var_v1 != 0x1E) {
                goto loop_2;
            }
        }
    }
    ctx->r2 = 0x1F - var_v1;
}

extern "C" void func_80056E3C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t var_a1 = 0, temp_t9 = 0, temp_v1 = 0, var_v0 = 0;
    temp_v1 = MEM_W(0x10, arg0);
    var_v0 = 0;
    if (temp_v1 >= MEM_W(0, D_80095744)) {
        var_a1 = S32(S32(D_80095744));
loop_2:;
        temp_t9 = MEM_W(4, var_a1);
        ++var_v0;
        var_a1 += 4;
        if (temp_v1 >= temp_t9) {
            if (var_v0 != 0x1E) {
                goto loop_2;
            }
        }
    }
    MEM_W(0x14, arg0) = 0x1F - var_v0;
}

extern "C" void func_80056E9C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    const int32_t result1 = frame.call(func_80056DE0, arg0);
    const int32_t temp_a0 = 0x1E - result1;
    if (temp_a0 == 0x1D) {
        ctx->r2 = 0;
        return;
    }
    ctx->r2 = S32(MEM_W(0, S32(D_80095748) + temp_a0 * 4));
}

extern "C" void func_80056EE0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    ctx->r2 = MEM_W(0x18, arg0 + arg1 * 4);
}

extern "C" void func_80056EF4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0x18, arg0) = MEM_W(0, arg1);
    MEM_W(0x1c, arg0) = MEM_W(4, arg1);
    MEM_W(0x20, arg0) = MEM_W(8, arg1);
}

extern "C" void func_80056F20(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0, arg0) = arg1;
    MEM_B(4, arg0) = 0;
    MEM_B(5, arg0) = MEM_BU(0, S32(D_80096538) + arg1 * 0x50);
}

extern "C" void func_80056F4C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, S32(D_80090950) + MEM_W(0, S32(D_80096534) + MEM_W(0, arg0) * 0x50) * 0x44));
}

extern "C" void func_80056F88(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, S32(D_80096534) + MEM_W(0, arg0) * 0x50));
}

extern "C" void func_80056FAC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(0, arg0);
}

extern "C" void func_80056FB8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, S32(D_80096544) + MEM_W(0, arg0) * 0x50));
}

extern "C" void func_80056FDC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_BU(0, S32(D_80096540) + MEM_W(0, arg0) * 0x50));
}

extern "C" void func_8005700C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_B(5, arg0) = int8_t(arg1 & 0xFF);
}

extern "C" void func_80057024(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, S32(D_8009653C) + MEM_W(0, arg0) * 0x50));
}

extern "C" void func_80057048(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->f0.fl = load_float(rdram, S32(D_80096548) + MEM_W(0, arg0) * 0x50);
}

extern "C" void func_8005706C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    store_float(rdram, S32(D_80096548) + MEM_W(0, arg0) * 0x50, 0, arg1);
}

extern "C" void func_80057098(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, arg0) * 0x50 + 0x18 + S32(D_80096534));
}

extern "C" void func_800570C0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80051DD0, MEM_W(0, arg0) * 0x50 + 0x18 + S32(D_80096534), arg1);
}

extern "C" void func_80057100(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->f0.fl = load_float(rdram, S32(D_8009655C) + MEM_W(0, arg0) * 0x50);
}

extern "C" void func_80057124(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    store_float(rdram, S32(D_8009655C) + MEM_W(0, arg0) * 0x50, 0, arg1);
}

extern "C" void func_80057150(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, arg0) * 0x50 + 0x2C + S32(D_80096534));
}

extern "C" void func_80057178(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80051DD0, MEM_W(0, arg0) * 0x50 + 0x2C + S32(D_80096534), arg1);
}

extern "C" void func_800571B8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->f0.fl = load_float(rdram, S32(D_80096570) + MEM_W(0, arg0) * 0x50);
}

extern "C" void func_800571DC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    store_float(rdram, S32(D_80096570) + MEM_W(0, arg0) * 0x50, 0, float(arg1));
}

extern "C" void func_80057208(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, arg0) * 0x50 + 0x40 + S32(D_80096534));
}

extern "C" void func_80057230(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80051DD0, MEM_W(0, arg0) * 0x50 + 0x40 + S32(D_80096534), arg1);
}

extern "C" void func_80057270(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_B(4, arg0) = int8_t(arg1 & 0xFF);
}

extern "C" void func_80057288(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_BU(4, arg0);
}

extern "C" void func_80057294(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    MEM_B(0x4c, arg0) = int8_t(arg3 & 0xFF);
    MEM_W(0x50, arg0) = arg1;
    MEM_W(0x6c, arg0) = 3;
    MEM_W(0x18, arg0) = 0;
    const int32_t temp_v0 = S32(D_80095C90) + (arg1 << 5);
    const int32_t temp_a2 = S32(D_80095C90) + (arg1 << 5);
    MEM_W(0x68, arg0) = MEM_W(0, temp_v0);
    MEM_W(0x54, arg0) = MEM_W(4, temp_v0);
    const int32_t temp_v1 = 2 * 4;
    MEM_W(0, arg0) = MEM_W(8, temp_a2) * 8 + arg2;
    const int32_t temp_a3 = temp_a2 + temp_v1;
    const int32_t temp_a1 = arg0 + temp_v1;
    MEM_W(4, arg0) = MEM_W(0xc, temp_a2) * 8 + arg2;
    MEM_W(0, temp_a1) = MEM_W(8, temp_a3) * 8 + arg2;
    MEM_W(4, temp_a1) = MEM_W(0xc, temp_a3) * 8 + arg2;
    MEM_W(8, temp_a1) = MEM_W(0x10, temp_a3) * 8 + arg2;
    MEM_W(0xc, temp_a1) = MEM_W(0x14, temp_a3) * 8 + arg2;
}

extern "C" void func_80057364(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0x6c, arg0) = 3;
    MEM_B(0x4c, arg0) = 0;
    frame.call(func_8005738C, arg0);
}

extern "C" void func_8005738C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(0x18, arg0) = 0;
    int32_t var_s0 = 0;
    int32_t var_s1 = arg0;
    if (MEM_W(0x54, arg0) > 0) {
        do {
            frame.call(func_80057270, MEM_W(0, var_s1), 0);
            ++var_s0;
            var_s1 += 4;
        } while (var_s0 < MEM_W(0x54, arg0));
    }
}

extern "C" void func_800573F8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, S32(D_80095AC0) + MEM_W(0x50, arg0) * 4));
}

extern "C" void func_80057414(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(0x50, arg0);
}

extern "C" void func_8005742C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_B(0x4c, arg0) = 1;
}

extern "C" void func_8005743C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t temp_v0 = MEM_W(0x50, arg0) * 0xC + S32(D_800960F0);
    int32_t temp_a2 = MEM_W(0, temp_v0);
    int32_t temp_v1 = MEM_W(0, arg1);
    if (temp_v1 >= temp_a2) {
        int32_t temp_t0 = MEM_W(4, temp_v0);
        const int32_t temp_a3 = temp_v1 + MEM_W(4, arg1);
        if (temp_a3 - temp_a2 >= temp_t0 && temp_a3 + MEM_W(8, arg1) - temp_a2 - temp_t0 >= MEM_W(8, temp_v0)) {
            MEM_B(0x4c, arg0) = 1;
        }
    }
}

extern "C" void func_800574B8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    ctx->r2 = MEM_W(0, arg0 + arg1 * 4);
}

extern "C" void func_800574CC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(0, arg0 + MEM_W(0x18, arg0) * 4);
}

extern "C" void func_800574E4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t temp_t7 = MEM_W(0x18, arg0) + 1;
    const int32_t temp_at = temp_t7 < MEM_W(0x54, arg0);
    MEM_W(0x18, arg0) = temp_t7;
    if (temp_at == 0) {
        MEM_W(0x18, arg0) = 0;
    }
}

extern "C" void func_80057508(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(0x54, arg0);
}

extern "C" void func_80057514(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(0x18, arg0);
}

extern "C" void func_80057520(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = (MEM_W(0x54, arg0) == MEM_W(0x18, arg0) + 1) & 0xFF;
}

extern "C" void func_80057544(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->f0.fl = float(MEM_W(0, S32(D_80095F10) + (MEM_W(0x50, arg0) * 0x18 + MEM_W(0x18, arg0) * 4)));
}

extern "C" void func_80057580(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    ctx->r2 = S32(MEM_W(0, S32(D_80095B10) + arg1 * 4) * MEM_W(0x68, arg0));
}

extern "C" void func_800575AC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, S32(D_80095B5C) + MEM_W(0x50, arg0) * 0x10));
}

extern "C" void func_800575C8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg1 = ctx->r5;
    ctx->r2 = S32(MEM_W(0, S32(D_80095B30) + arg1 * 4));
}

extern "C" void func_800575E4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    ctx->r2 = S32(MEM_W(0, S32(D_80095B50) + (MEM_W(0x50, arg0) * 0x10 + arg1 * 4)));
}

extern "C" void func_80057608(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    if (arg1 < MEM_W(0x6c, arg0)) {
        MEM_W(0x6c, arg0) = arg1;
    }
}

extern "C" void func_80057624(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(0x6c, arg0);
}

extern "C" void func_80057690(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    const int32_t result1 = frame.call(func_800020B0, 0xA0E9B0);
    frame.call(func_8006C928, arg0, result1);
    MEM_W(0, D_800DF920) = frame.call(func_8003C9DC, 0xA0EA00 - 0xA0E9E0);
    const int32_t result2 = frame.call(func_800020B0, 0xA0EB70);
    frame.call(func_8006C928, arg0 + 0x80, result2);
    MEM_W(0, D_800DF928) = frame.call(func_8003C9DC, 0xA0EBC0 - 0xA0EBA0);
    const int32_t result3 = frame.call(func_800020B0, 0xA0EA90);
    frame.call(func_8006C928, arg0 + 0x40, result3);
    MEM_W(0, D_800DF924) = frame.call(func_8003C9DC, 0xA0EAE0 - 0xA0EAC0);
    const int32_t result4 = frame.call(func_800020B0, 0xA0EA00);
    frame.call(func_8006C928, arg0 + 0x20, result4);
    const int32_t result5 = frame.call(func_800020B0, 0xA0EAE0);
    frame.call(func_8006C928, arg0 + 0x60, result5);
    const int32_t result6 = frame.call(func_800020B0, 0xA0EB70);
    frame.call(func_8006C928, arg0 + 0xA0, result6);
    const int32_t result7 = frame.call(func_800020B0, 0xA0EC50);
    frame.call(func_8006C928, arg0 + 0xC0, result7);
    const int32_t result8 = frame.call(func_800020B0, 0xA7C440);
    frame.call(func_8006C928, arg0 + 0xE0, result8);
    frame.call(func_80069774, arg0 + 0x7C0);
    frame.call(func_8005C360, arg0 + 0xFA0);
    frame.call(func_80060660, arg0 + 0x2E4);
}

extern "C" void func_800577EC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x40);
    int32_t result1 = 0, result2 = 0, result3 = 0, sp38 = 0, sp34 = 0, sp30 = 0, sp2C = 0, sp28 = 0, sp24 = 0, sp20 = 0, temp_a0 = 0, temp_a0_2 = 0, temp_a0_3 = 0, temp_a0_4 = 0, temp_a0_5 = 0, temp_a0_6 = 0, temp_a0_7 = 0, temp_a0_8 = 0;
    frame.call(func_8006C958, arg0, 0xA0E9B0);
    frame.call(func_80002060, MEM_W(0, D_800DF920), 0xA0E9E0, 0xA0EA00, 0);
    temp_a0 = arg0 + 0x40;
    sp38 = temp_a0;
    frame.call(func_8006C958, temp_a0, 0xA0EA90);
    frame.call(func_80002060, MEM_W(0, D_800DF924), 0xA0EAC0, 0xA0EAE0, 0);
    temp_a0_2 = arg0 + 0x80;
    sp34 = temp_a0_2;
    frame.call(func_8006C958, temp_a0_2, 0xA0EB70);
    frame.call(func_80002060, MEM_W(0, D_800DF928), 0xA0EBA0, 0xA0EBC0, 0);
    temp_a0_3 = arg0 + 0xA0;
    sp30 = temp_a0_3;
    frame.call(func_8006C958, temp_a0_3, 0xA0EBC0);
    temp_a0_4 = arg0 + 0x20;
    sp2C = temp_a0_4;
    frame.call(func_8006C958, temp_a0_4, 0xA0EA00);
    temp_a0_5 = arg0 + 0x60;
    sp28 = temp_a0_5;
    frame.call(func_8006C958, temp_a0_5, 0xA0EAE0);
    temp_a0_6 = arg0 + 0xC0;
    sp24 = temp_a0_6;
    frame.call(func_8006C958, temp_a0_6, 0xA0EC50);
    temp_a0_7 = arg0 + 0xE0;
    sp20 = temp_a0_7;
    frame.call(func_8006C958, temp_a0_7, 0xA7C440);
    frame.call(func_8006C910, temp_a0_7, 0x70, 0x27, 2);
    frame.call(func_8006C9C4, temp_a0_7, 0xFF, 0x9C, 0x19);
    frame.call(func_8006C910, temp_a0_6, 0xB0, 0x18, 1);
    frame.call(func_8006CA58, temp_a0_6, 1);
    frame.call(func_8006C9C4, temp_a0_6, 0xFF, 0xDF, 0x7F);
    frame.call(func_8006C910, arg0, 0xB0, 0xA, 3);
    frame.call(func_8006CA1C, arg0, MEM_W(0, D_800DF920));
    frame.call(func_8006C910, temp_a0, 0xB0, 0xA, 3);
    frame.call(func_8006CA1C, temp_a0, MEM_W(0, D_800DF924));
    frame.call(func_8006C910, temp_a0_4, 8, 0x14, 0);
    frame.call(func_8006CA58, temp_a0_4, 1);
    frame.call(func_8006C910, temp_a0_5, 8, 0x14, 0);
    frame.call(func_8006CA58, temp_a0_5, 1);
    frame.call(func_8006C910, temp_a0_2, 0xB0, 0xA, 3);
    frame.call(func_8006CA1C, temp_a0_2, MEM_W(0, D_800DF928));
    frame.call(func_8006CA58, temp_a0_3, 1);
    frame.call(func_8006C910, temp_a0_3, 8, 0x14, 0);
    MEM_W(0x17e8, arg0) = 0;
    MEM_B(0x17ac, arg0) = 0;
    MEM_W(0x17a0, arg0) = 0;
    MEM_W(0x17a4, arg0) = 0;
    MEM_B(0x17ad, arg0) = 0;
    MEM_B(0x17fc, arg0) = 0;
    MEM_W(0x17e4, arg0) = 4;
    MEM_W(0x17f4, arg0) = arg1;
    frame.call(func_80060754, arg0 + 0x2E4);
    frame.call(func_8006994C, arg0 + 0x7C0, arg1);
    frame.call(func_8005C508, arg0 + 0xFA0);
    temp_a0_8 = arg0 + 0x100;
    sp38 = temp_a0_8;
    frame.call(func_8005B5C0, temp_a0_8);
    frame.call(func_8005C0E0, sp38, arg1);
    if (MEM_W(0x84, S32(D_80092360)) == 0xA) {
        MEM_W(0x84, S32(D_80092360)) = 0;
    }
    switch (arg1) {
    case 9:
    case 36:
        result1 = frame.call(func_800691B0, D_80097D00);
        frame.call(func_8005C038, sp38, result1, 1);
        break;
    case 18:
        if (MEM_W(0, D_800DF930) != 0) {
            frame.call(func_8005C038, sp38, MEM_W(0, D_800DF930), 1);
        }
        break;
    case 24:
        if (S32(frame.call(func_80066A10, D_80097D00)) != 0) {
            result2 = frame.call(func_80066A04, D_80097D00);
            frame.call(func_8005C038, sp38, result2, 1);
        }
        break;
    case 43:
        frame.call(func_80066674, D_80097D00);
        break;
    case 30:
        MEM_W(0xf0, S32(D_80098E40)) = 0x60;
        MEM_W(0xf4, S32(D_80098E40)) = 5;
        result3 = frame.call(func_800691B0, D_80097D00);
        frame.call(func_8005C038, sp38, result3, 1);
        break;
    case 2:
        MEM_W(0x10, S32(D_80098E40)) = 0x8D;
        MEM_W(0x14, S32(D_80098E40)) = 5;
        break;
    }
    MEM_W(0, D_800927A4) = MEM_W(0, S32(D_80099970)) * 7;
    MEM_W(0, D_8009297C) = MEM_W(4, S32(D_80099970)) * 7;
    frame.call(func_80021784);
}

extern "C" void func_80057BFC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    MEM_B(0x17ed, arg0) = 1;
    MEM_W(0, D_800DF930) = 0;
    MEM_W(0, D_800DF92C) = 0;
    MEM_W(0x17a8, arg0) = 0;
    MEM_W(0x17a0, arg0) = 0;
    MEM_W(0x17a4, arg0) = 0;
    MEM_W(0x17b4, arg0) = 0;
    MEM_W(0x17b8, arg0) = 0;
    int32_t var_v1 = 2;
    int32_t var_v0 = arg0 + 8;
    do {
        var_v1 += 4;
        MEM_W(0x17b8, var_v0) = 0;
        MEM_W(0x17bc, var_v0) = 0;
        MEM_W(0x17c0, var_v0) = 0;
        var_v0 += 0x10;
        MEM_W(0x17a4, var_v0) = 0;
    } while (var_v1 != 0xA);
    MEM_W(0, D_80099828) = 0;
    MEM_W(0x17f4, arg0) = 0;
    frame.call(func_80065040, D_80097D00);
    const int32_t temp_s0 = arg0 + 0x2E4;
    frame.call(func_800608EC, temp_s0);
    frame.call(func_80069CD0);
    MEM_B(0x17ec, arg0) = 1U;
    if (S32(frame.call(func_80060A78, temp_s0)) != 0) {
        frame.call(func_80060AB4, temp_s0);
        if (MEM_BU(0x17ec, arg0) != 0) {
            do {
                if (S32(frame.call(func_80060A60, temp_s0)) == 0) {
                    frame.call(func_80060E0C, temp_s0, 1);
                } else {
                    MEM_B(0x17ec, arg0) = 0U;
                }
            } while (MEM_BU(0x17ec, arg0) != 0);
        }
    }
    MEM_B(0x17ec, arg0) = 0U;
}

extern "C" void func_80057D04(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    frame.call(func_80074274, S32(frame.local(0x1C)), D_8009F038, D_800A1CB0);
    frame.call(func_80050BDC, arg0 + 0x1560, 0, S32(frame.local(0x1C)), 0);
}

extern "C" void func_80057D50(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0x17dc, arg0) = 0;
    MEM_W(0x17e0, arg0) = 1;
    int32_t var_a2 = MEM_W(0x17a8, arg0);
    int32_t var_v1 = 0;
    int32_t var_v0 = arg0;
    if (var_a2 > 0) {
        do {
            MEM_W(0x17b4, var_v0) = 0;
            var_a2 = MEM_W(0x17a8, arg0);
            ++var_v1;
            var_v0 += 4;
        } while (var_v1 < var_a2);
    }
    int32_t var_v1_2 = var_a2;
    if (var_a2 < 0xA) {
        int32_t var_v0_2 = arg0 + var_a2 * 4;
        do {
            ++var_v1_2;
            var_v0_2 += 4;
            MEM_W(0x17b0, var_v0_2) = -0xC7;
        } while (var_v1_2 < 0xA);
    }
    MEM_W(0x17b4, arg0) = 0;
    if (arg1 & 0xFF) {
        MEM_W(0x17e4, arg0) = 1;
    } else {
        MEM_W(0x17e4, arg0) = 0;
        frame.call(func_80069E18, arg0 + 0x7C0, 0);
        frame.call(func_8005CD4C, arg0 + 0xFA0, 0);
    }
    MEM_W(0x17e8, arg0) = 0;
}

extern "C" void func_80057E18(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t sp24 = 0, temp_a0 = 0, temp_a0_2 = 0, temp_a0_3 = 0;
    frame.call(func_80069D8C, arg0 + 0x7C0);
    frame.call(func_8005C7B4, arg0 + 0xFA0);
    frame.call(func_8005B6B8, arg0 + 0x100);
    switch (U32(MEM_W(0, D_80099828))) {
    case 0:
        if (MEM_W(0, D_800B74A4) != 0) {
            MEM_B(0x1792, arg0) = 0U;
            frame.call(func_80050FC4, arg0 + 0x15D0, 0x24, 0x44, 0x62);
            if (MEM_W(0x17a0, arg0) == 2) {
                MEM_W(0x17a0, arg0) = 0;
            }
        } else if (MEM_BU(0x1792, arg0) == 0) {
            MEM_B(0x1792, arg0) = 1U;
            frame.call(func_80050FC4, arg0 + 0x15D0, 0x8F, 0xB2, 0xCC);
        }
        break;
    case 27:
        frame.call(func_80060B84, arg0 + 0x2E4, 1);
        break;
    case 26:
        frame.call(func_80060B84, arg0 + 0x2E4, 0);
        break;
    case 16:
        temp_a0 = arg0 + 0x2E4;
        sp24 = temp_a0;
        if (S32(frame.call(func_80060A60, temp_a0)) == 0) {
            frame.call(func_80060E0C, temp_a0, 0);
        } else {
block_19:;
            MEM_B(0x17ec, arg0) = 0;
        }
        break;
    case 41:
        frame.call(func_800610CC, arg0 + 0x2E4, 0);
        break;
    case 34:
        frame.call(func_800610CC, arg0 + 0x2E4, 1);
        break;
    case 40:
        temp_a0_2 = arg0 + 0x2E4;
        sp24 = temp_a0_2;
        if (S32(frame.call(func_80060A60, temp_a0_2)) == 0) {
            frame.call(func_8006135C, temp_a0_2, 0);
        } else {
            goto block_19;
        }
        break;
    case 33:
        temp_a0_3 = arg0 + 0x2E4;
        sp24 = temp_a0_3;
        if (S32(frame.call(func_80060A60, temp_a0_3)) == 0) {
            frame.call(func_8006135C, temp_a0_3, 1);
        } else {
            goto block_19;
        }
        break;
    }
    if (MEM_W(0x17e4, arg0) != 4) {
        frame.call(func_8005B340, arg0);
    }
    frame.call(func_8005A990, arg0);
}
