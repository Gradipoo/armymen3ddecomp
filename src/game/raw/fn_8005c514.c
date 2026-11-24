/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_8005C514(u8 *arg0, s32 arg1) {
    u8 sp10;
    u32 sp58;
    u32 sp5C;
    u32 sp60;
    u32 sp64;
    u32 sp68;
    ? *var_a3;
    s32 var_fp;
    s32 var_s6;
    u32 temp_v0;
    u32 temp_v1;
    u32 temp_v1_3;
    u32 var_s0;
    u32 var_s1;
    u32 var_s5;
    u32 var_s7;
    u8 *temp_a1;
    u8 *temp_s0;
    u8 *var_a0;
    u8 *var_s3;
    u8 *var_s4;
    u8 temp_s2;
    u8 temp_v1_2;

    var_s4 = arg0;
    var_s6 = 1;
    sp58 = D_800D89D0.unk0;
loop_1:
    if (sp58 < (u32) D_800D89D0.unk4) {
        var_s5 = 0;
        var_s3 = var_s4;
        sp68 = 0;
        var_s7 = 0;
        sp64 = D_800D89D0.unk4;
        temp_v0 = sp58->unk4 & 0x3FFFFFFF;
        var_fp = temp_v0 == 0;
        sp5C = sp58->unk0;
        sp60 = temp_v0;
loop_3:
        if (var_s6 != 0) {
            var_a3 = &D_800D89D0;
            if (var_fp == 0) {
                temp_v1 = sp60 - var_s5;
                var_s0 = 4;
                if (temp_v1 < 0x2000U) {
                    var_s0 = (u32) (temp_v1 + 0x7FF) >> 0xB;
                }
                var_s6 = func_8005C1A0(var_s4, sp5C, var_s0, sp60);
                var_s1 = 0;
                sp5C += var_s0;
                if (var_s6 != 0) {
                    var_a0 = var_s3;
                    if (var_s3 != var_s4) {
                        func_8007F598(&(&sp10)[var_s7], var_s4, sp68);
                        var_a0 = var_s3;
                    }
loop_10:
                    temp_s2 = var_a0->unk0;
                    if (temp_s2 != 0) {
                        if ((u8) var_a0->unk21 >= 2U) {
                            if ((u32) D_800D89D0.unk4 < (u32) D_800D89D0.unk8) {
                                func_8005C254(var_a0);
                                if (arg1 == 0) {
                                    temp_s0 = var_s4 + 0x1000;
                                    if ((u32) (var_s4 - D_800D89D0.unk4) < 0xDU) {
                                        func_8007F660(temp_s0, var_s4, 0x2000, &D_800D89D0);
                                        var_s4 = temp_s0;
                                        if (var_s3 == var_s4) {
                                            var_s3 = temp_s0;
                                        }
                                    }
                                }
                            } else {
                                var_s6 = 0;
                            }
                        }
                        var_s1 += temp_s2;
                        var_s5 += temp_s2;
                    } else {
                        var_s1 = (var_s1 | 0x7FF) + 1;
                        var_s5 = (var_s5 | 0x7FF) + 1;
                    }
                    temp_a1 = &var_s3[var_s1];
                    if (var_s5 >= sp60) {
                        var_fp = 1;
                    } else if (var_s3 != var_s4) {
                        var_s1 = sp68;
                        var_s3 = var_s4;
                    } else if (var_s1 < 0x2000U) {
                        temp_v1_2 = *temp_a1;
                        if ((u32) (var_s1 + temp_v1_2) >= 0x2001U) {
                            var_s7 = 0x2000 - var_s1;
                            sp68 = temp_v1_2 - var_s7;
                            func_8007F598(&sp10, temp_a1, var_s7);
                            var_s3 = &sp10;
                        }
                    }
                    if (var_s6 != 0) {
                        if ((var_fp == 0) && (var_s1 < 0x2000U)) {
                            var_a0 = &var_s3[var_s1];
                            if (var_s3 != var_s4) {
                                goto loop_3;
                            }
                            goto loop_10;
                        }
                        goto loop_3;
                    }
                    goto block_33;
                }
                goto block_33;
            }
        } else {
block_33:
            var_a3 = &D_800D89D0;
        }
        sp58->unk0 = sp64;
        temp_v1_3 = (var_a3->unk4 - sp64) | 0x80000000;
        sp60 = temp_v1_3;
        sp58->unk4 = temp_v1_3;
        sp58 = func_8005C3E0(sp5C);
        if (var_s6 != 0) {
            goto loop_1;
        }
    }
    return var_s6;
}
