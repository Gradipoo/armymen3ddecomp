/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80077878(void) {
    ? (*temp_t0)(s32, s32, u32, ?);
    ? (*temp_v0)(s32, ?);
    ? (*temp_v0_2)(s32, s32, u32, ?);
    s32 temp_a1;
    s32 temp_a1_2;
    s32 temp_v1;
    u32 var_s1;

    if (D_800E1650.unk108 == 0) {
        D_800E1650.unk108 = 2;
    }
    if ((D_8007F9A8 != 0) && (D_800E1650.unk108 == 2) && (D_800E1650.unk10C != 0)) {
        temp_a1 = D_800E1650.unk118;
        if (temp_a1 == 0) {
            temp_v0 = D_800E1650.unk110;
            D_800E1650.unk110 = NULL;
            D_800E1650.unk124 = 0;
            D_800E1650.unk10C = 0;
            if (temp_v0 != NULL) {
                temp_v0(D_800E1650.unk0, 1);
            }
        } else {
            var_s1 = D_800E1650.unk11C - D_800E1650.unk120;
            if ((u32) D_800E1650.unk120 < (u32) D_800E1650.unk11C) {
                if (var_s1 >= 0x1401U) {
                    var_s1 = 0x1400;
                }
                D_800E1650.unk12C = 0;
                if (func_80077508(D_800E1650.unk10C, temp_a1 + D_800E1650.unk120, var_s1) != 0) {
                    D_800E1650.unk120 = (u32) (D_800E1650.unk120 + var_s1);
                    return;
                }
                temp_v0_2 = D_800E1650.unk114;
                temp_a1_2 = D_800E1650.unk118;
                D_800E1650.unk114 = NULL;
                D_800E1650.unk118 = 0;
                D_800E1650.unk124 = 0;
                D_800E1650.unk10C = 0;
                if (temp_v0_2 != NULL) {
                    temp_v0_2(D_800E1650.unk0, temp_a1_2, 0U, 0);
                }
            } else {
                temp_t0 = D_800E1650.unk114;
                temp_v1 = D_800E1650.unk10C;
                D_800E1650.unk114 = NULL;
                D_800E1650.unk118 = 0;
                D_800E1650.unk10C = 0;
                D_800E1650.unk124 = temp_v1;
                D_800E1650.unk128 = (s32) (D_800E1650.unk128 + D_800E1650.unk11C);
                if (temp_t0 != NULL) {
                    temp_t0(D_800E1650.unk0, temp_a1, D_800E1650.unk11C, 1);
                }
            }
        }
    }
}

u32 func_800779F4(u32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    ? (*temp_s2)(s32, s32, s32, u32);
    s32 *temp_a1;
    s32 *temp_a2;
    s32 *temp_s1;
    s32 *temp_t0;
    s32 *temp_t0_2;
    s32 *temp_t0_3;
    s32 *temp_t0_4;
    s32 *temp_t0_5;
    s32 *temp_t0_6;
    s32 *temp_t0_7;
    s32 *temp_t0_8;
    s32 *temp_v1;
    s32 temp_s3;
    s32 temp_v1_3;
    s32 var_s1;
    u32 var_s0;
    u32 var_v0;
    u32 var_v1;
    u8 temp_v1_2;
    void *temp_a0;

    var_s0 = 0;
    if (D_8007F9A8 != 0) {
        switch (arg0) {
        case 0:
            D_800E1650.unk0 = (s32) (&arg1 + 4)->unk-4;
            temp_v1 = arg1.unk4;
            var_s0 = 1;
            if (temp_v1 != NULL) {
                *temp_v1 = 0;
            }
            goto block_44;
        case 1:
            temp_t0 = &arg1 + 4;
            temp_a0 = temp_t0->unk-4;
            temp_a1 = (temp_t0 + 4)->unk-4;
            temp_a2 = temp_t0->unk4;
            if (((temp_a0->unk1 == 0x3A) && (temp_v1_2 = temp_a0->unk0, ((temp_v1_2 < 0x61U) == 0)) && (temp_v1_2 < 0x7BU)) || ((var_v0 = 0, (temp_a0->unk2 == 0x3A)) && (var_v0 = 0, (temp_a0->unk0 == 0x70)) && (var_v0 = 0, (temp_a0->unk1 == 0x63)))) {
                if (temp_a1 != NULL) {
                    *temp_a1 = 0;
                }
                var_s0 = 1;
                if (temp_a2 != NULL) {
                    *temp_a2 = temp_a0->unk1 == 0x3A;
                }
                goto block_44;
            }
            /* Duplicate return node #45. Try simplifying control flow for better match */
            return var_v0;
        case 2:
            var_v1 = 3;
            if (D_800E1650.unk10C != 0) {
                var_v1 = 0xB;
            }
            var_s0 = var_v1;
            goto block_44;
        case 3:
            var_s0 = -1U;
            goto block_44;
        case 4:
            var_s0 = 1;
            goto block_44;
        case 5:
            temp_t0_2 = &arg1 + 8;
            var_s0 = func_80077410(temp_t0_2->unk-4, (temp_t0_2 + 4)->unk-4, temp_t0_2->unk4);
            goto block_44;
        case 6:
            temp_s1 = arg1.unk8;
            var_s0 = func_800774B4((&arg1 + 8)->unk-4);
            if (temp_s1 != NULL) {
                *temp_s1 = 0;
            }
            goto block_44;
        case 7:
            temp_v1_3 = arg1.unk0;
            if (D_800E1650.unk124 == temp_v1_3) {
                D_800E1650.unk124 = 0;
            }
            var_s0 = (u32) ~PCclose(temp_v1_3 - 1) >> 0x1F;
            goto block_44;
        case 9:
            temp_t0_3 = &arg1 + 4;
            temp_t0_4 = temp_t0_3 + 8;
            var_s0 = func_800775B4(temp_t0_3->unk-4, temp_t0_4->unk-4, (temp_t0_4 + 4)->unk-4, temp_t0_4->unk4);
            goto block_44;
        case 10:
            temp_t0_5 = &arg1 + 4;
            temp_t0_6 = temp_t0_5 + 8;
            var_s0 = func_80077680(temp_t0_5->unk-4, temp_t0_6->unk-4, (temp_t0_6 + 4)->unk-4, temp_t0_6->unk4);
            goto block_44;
        case 11:
            temp_t0_7 = &arg1 + 4;
            temp_t0_8 = temp_t0_7 + 8;
            temp_s3 = temp_t0_8->unk-4;
            var_s1 = (temp_t0_8 + 4)->unk-4;
            temp_s2 = temp_t0_8->unk4;
            var_s0 = func_80077E90(temp_t0_7->unk-4, temp_s3, var_s1);
            if (temp_s2 != NULL) {
                if (var_s0 == 0) {
                    var_s1 = 0;
                }
                temp_s2(D_800E1650.unk0, temp_s3, var_s1, var_s0);
                return var_s0;
            }
            goto block_44;
        case 12:
            var_s0 = 1;
            if (D_800E1650.unk10C == (&arg1 + 4)->unk-4) {
                if (arg1.unk4 != NULL) {
                    if (D_800E1650.unk10C != 0) {
                        do {

                        } while (D_800E1650.unk10C != 0);
                    }
                }
                var_s0 = D_800E1650.unk10C == 0;
            }
            goto block_44;
        case 13:
            var_v0 = 0;
            if (D_800E1650.unk10C == arg1.unk0) {
                func_80077540();
                return 0U;
            }
            /* Duplicate return node #45. Try simplifying control flow for better match */
            return var_v0;
        case 8:
        case 14:
        case 15:
            var_s0 = 0;
            goto block_44;
        case 16:
            var_s0 = 0;
            if (D_800E1650.unk10C == arg1.unk0) {
                var_v0 = 0;
                if (D_800E1650.unk118 != 0) {
                    var_s0 = D_800E1650.unk120;
                    goto block_44;
                }
            } else {
                goto block_44;
            }
            /* Duplicate return node #45. Try simplifying control flow for better match */
            return var_v0;
        }
    } else {
    default:
block_44:
        var_v0 = var_s0;
        return var_v0;
    }
}

s32 func_80077D64(s32 arg0) {
    s32 var_v1;

    var_v1 = 0;
    if (D_8007F9A8 != 0) {
        if (D_800E1650.unk124 == arg0) {
            D_800E1650.unk124 = 0;
        }
        PClseek(arg0 - 1);
        var_v1 = 1;
    }
    return var_v1;
}
