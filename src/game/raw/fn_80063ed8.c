/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void *func_80063ED8(s32 *arg1) {
    s32 temp_s7;
    s32 var_a0;
    s32 var_s2;
    s32 var_v0_2;
    s32 var_v0_3;
    s32 var_v1;
    s8 var_s0_2;
    u32 var_s4;
    u8 *var_s1;
    u8 *var_s1_2;
    u8 temp_s0;
    u8 var_s0;
    void *temp_s1;
    void *var_s3;
    void *var_s5;
    void *var_v0;

    var_s5 = NULL;
    if (arg1 != NULL) {
        *arg1 = 0;
    }
    var_s4 = 0;
    var_s3 = D_800DD6E8.unk4;
    temp_s7 = func_80076508();
    if ((u32) D_800DD6E8.unk0 > 0U) {
loop_3:
        temp_s1 = var_s3 + 4;
        if (var_s3->unk0 == temp_s7) {
            var_s5 = temp_s1;
            if (arg1 != NULL) {
                var_s2 = 0;
                var_s0 = var_s3->unk4;
                var_s1 = var_s3 + 5;
                if (var_s0 == 0x30) {
                    var_v1 = var_s0 & 0xFF;
                    if (toupper((s8) var_s3->unk5) == 0x58) {
                        var_s1_2 = var_s3 + 7;
                        var_s0_2 = toupper(var_s3->unk6);
                        var_v0_2 = var_s0_2 - 0x30;
                        if (((u32) ((var_s0_2 - 0x30) & 0xFF) < 0xAU) || (var_v0_2 = var_s0_2 - 0x30, (((u32) ((var_s0_2 - 0x41) & 0xFF) < 6U) != 0))) {
                            do {
loop_9:
                                if ((u32) (var_v0_2 & 0xFF) < 0xAU) {
                                    var_v0_3 = (var_s0_2 & 0xFF) - 0x30;
                                } else {
                                    var_v0_3 = (var_s0_2 & 0xFF) - 0x37;
                                }
                                var_s2 = (var_s2 * 0x10) | var_v0_3;
                                temp_s0 = *var_s1_2;
                                var_s1_2 += 1;
                                var_s0_2 = toupper((s8) temp_s0);
                                var_v0_2 = var_s0_2 - 0x30;
                                if ((u32) ((var_s0_2 - 0x30) & 0xFF) < 0xAU) {
                                    goto loop_9;
                                }
                                var_v0_2 = var_s0_2 - 0x30;
                            } while ((u32) ((var_s0_2 - 0x41) & 0xFF) < 6U);
                            *arg1 = var_s2;
                        } else {
                            goto block_22;
                        }
                    } else {
                        goto block_16;
                    }
                } else {
                    var_v1 = var_s0 & 0xFF;
block_16:
                    var_a0 = 0;
                    if (var_v1 == 0x2D) {
                        var_a0 = 1;
                        var_s0 = var_s3->unk5;
                        var_s1 += 1;
                    }
                    if ((u32) ((var_s0 - 0x30) & 0xFF) < 0xAU) {
                        do {
                            var_s2 = (var_s2 * 0xA) - 0x30 + (var_s0 & 0xFF);
                            var_s0 = *var_s1;
                            var_s1 += 1;
                        } while ((u32) (var_s0 - 0x30) < 0xAU);
                    }
                    if (var_a0 != 0) {
                        var_s2 = -var_s2;
                    }
block_22:
                    *arg1 = var_s2;
                }
            }
        } else {
            var_s3 = (void *) ((s32) (temp_s1 + (strlen(temp_s1) + 1) + 3) & ~3);
        }
        var_s4 += 1;
        var_v0 = var_s5;
        if (var_s4 < (u32) D_800DD6E8.unk0) {
            if (var_s5 != NULL) {
                goto block_26;
            }
            goto loop_3;
        }
    } else {
block_26:
        var_v0 = var_s5;
    }
    return var_v0;
}
