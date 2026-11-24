/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_8005B3D4(u32 arg0, s8 *arg1, s32 arg2, s32 arg3) {
    s32 *temp_s1;
    s32 *var_s0_2;
    s32 var_a0;
    s32 var_s0;
    s32 var_v0;
    s32 var_v0_2;
    s8 **temp_a2;
    s8 **temp_a2_10;
    s8 **temp_a2_11;
    s8 **temp_a2_12;
    s8 **temp_a2_2;
    s8 **temp_a2_3;
    s8 **temp_a2_4;
    s8 **temp_a2_5;
    s8 **temp_a2_6;
    s8 **temp_a2_7;
    s8 **temp_a2_8;
    s8 **temp_a2_9;
    s8 *temp_s0;
    s8 *temp_s1_2;
    s8 *temp_s1_3;
    s8 *var_a0_2;

    var_s0 = 0;
    switch (arg0) {
    case 0:
        var_s0 = 0;
        D_800D8458.unk0 = (s8 *) arg1.unk0;
    default:
block_35:
        var_v0 = var_s0;
        return var_v0;
    case 1:
        temp_a2 = &arg1 + 4;
        temp_s1 = temp_a2->unk4;
        var_s0 = func_80059B2C(temp_a2->unk-4, (temp_a2 + 4)->unk-4);
        if (temp_s1 != NULL) {
            *temp_s1 = 0;
        }
        goto block_35;
    case 2:
        temp_s0 = arg1.unk0;
        if (D_800D8458.unk4 & 1) {
            func_8005A070(&arg1);
        }
        var_s0 = func_80059DE4(temp_s0);
        goto block_35;
    case 3:
        var_s0 = func_8005A120(arg1.unk0, &arg1);
        goto block_35;
    case 5:
        temp_a2_2 = &arg1 + 4;
        temp_a2_3 = temp_a2_2 + 4;
        var_s0_2 = temp_a2_3->unk4;
        var_a0 = func_8005A87C(temp_a2_2->unk-4, temp_a2_3->unk-4, temp_a2_3);
block_11:
        if ((var_a0 != 0) && (var_s0_2 != NULL)) {
            *var_s0_2 = D_800D8458.unk30 - D_800D8458.unk34;
        }
        var_s0 = var_a0;
        goto block_35;
    case 6:
        temp_a2_4 = &arg1 + 4;
        temp_a2_5 = temp_a2_4 + 4;
        var_s0_2 = temp_a2_4->unk4;
        var_a0 = func_8005A9A8(temp_a2_4->unk-4, temp_a2_5->unk-4, temp_a2_5);
        goto block_11;
    case 7:
        var_s0 = func_8005A338(arg1.unk0, &arg1);
        goto block_35;
    case 8:
        temp_a2_6 = &arg1 + 4;
        var_s0 = func_8005A79C(temp_a2_6->unk-4, arg1.unk4, temp_a2_6);
        goto block_35;
    case 4:
    case 9:
        var_s0 = 0;
        goto block_35;
    case 10:
        temp_a2_7 = &arg1 + 4;
        temp_a2_8 = temp_a2_7 + 8;
        var_s0 = func_8005B120(temp_a2_7->unk-4, temp_a2_8->unk-4, (temp_a2_8 + 4)->unk-4, temp_a2_8->unk4);
        goto block_35;
    case 11:
        temp_a2_9 = &arg1 + 4;
        temp_a2_10 = temp_a2_9 + 8;
        var_s0 = func_8005ADC0(temp_a2_9->unk-4, temp_a2_10->unk-4, (temp_a2_10 + 4)->unk-4, temp_a2_10->unk4);
        goto block_35;
    case 12:
        var_s0 = 1;
        if (D_800D8458.unk2C == (&arg1 + 4)->unk-4) {
            if (arg1.unk4 != 0) {
                if (D_800D8458.unk4 & 1) {
                    do {

                    } while (D_800D8458.unk4 & 1);
                }
            }
            var_s0 = (D_800D8458.unk4 ^ 1) & 1;
        }
        goto block_35;
    case 13:
        var_v0 = 0;
        if (D_800D8484 == arg1.unk0) {
            func_8005A070(&arg1);
            return 0;
        }
        /* Duplicate return node #36. Try simplifying control flow for better match */
        return var_v0;
    case 14:
        temp_a2_11 = &arg1 + 4;
        temp_a2_12 = temp_a2_11 + 4;
        temp_s1_2 = temp_a2_11->unk4;
        var_v0_2 = func_8005A5A4(temp_a2_11->unk-4, temp_a2_12->unk-4, temp_a2_12);
        var_a0_2 = temp_s1_2;
        if (var_v0_2 == 0) {
            *temp_s1_2 = 0;
        } else {
block_31:
            strcpy(var_a0_2, var_v0_2);
            var_s0 = 1;
        }
        goto block_35;
    case 15:
        temp_s1_3 = arg1.unk0;
        var_v0_2 = func_8005A6A0(&arg1);
        var_a0_2 = temp_s1_3;
        if (var_v0_2 != 0) {
            goto block_31;
        }
        *temp_s1_3 = 0;
        goto block_35;
    case 16:
        var_s0 = 0;
        if (D_800D8458.unk2C == arg1.unk0) {
            var_s0 = D_800D8458.unkCC;
        }
        goto block_35;
    }
}
