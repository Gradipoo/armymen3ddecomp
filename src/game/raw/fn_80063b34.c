/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_80063B34(s32 arg0, u32 arg1) {
    ? sp10;
    s32 sp58;
    s32 var_a0;
    s32 var_fp;
    s32 var_s7;
    s32 var_v0;
    s32 var_v0_2;
    s32 var_v0_3;
    s32 var_v0_4;
    u32 temp_s0_2;
    u32 var_s1;
    u32 var_s2;
    u32 var_s2_2;
    u32 var_s3;
    u32 var_s4;
    u32 var_s5;
    u8 *temp_s0;
    u8 temp_v1;
    u8 var_v1;

    /* Flowgraph is not reducible, falling back to gotos-only mode. */
    var_s1 = arg1;
    sp58 = 0;
    var_fp = 1;
    if (func_80062434(&sp10, arg0) == 0) {
        goto block_58;
    }
    var_s7 = 0;
    if (var_s1 != 0) {
        goto block_3;
    }
    var_s3 = D_8007F9D4 - 1;
    var_s1 = var_s3 - sp1C;
    goto block_4;
block_3:
    var_s3 = var_s1 + sp1C;
block_4:
    if (func_800627D4(&sp10, var_s1, sp1C) != sp1C) {
        goto block_53;
    }
    if (D_800DD6E8.unk0 != 0) {
        goto block_8;
    }
    if (D_800DD6E8.unk4 != 0) {
        goto block_8;
    }
    var_s4 = D_8007F9A8.unk28;
    var_fp = 0;
    D_800DD6E8.unk4 = var_s4;
    D_800DD6E8.unk8 = (u32) D_8007F9A8.unk2C;
    goto block_11;
block_8:
    var_s4 = D_800DD6E8.unk4;
    var_s2 = 0;
    if (D_800DD6E8.unk0 == 0) {
        goto block_11;
    }
loop_10:
    temp_s0 = var_s4 + 4;
    var_s2 += 1;
    var_s4 = (s32) (&temp_s0[strlen(temp_s0)].unk1 + 3) & ~3;
    if (var_s2 < (u32) D_800DD6E8.unk0) {
        goto loop_10;
    }
block_11:
    if (var_s1 >= var_s3) {
        goto block_51;
    }
    var_s5 = 0;
    if (0 != 0) {
        goto block_53;
    }
loop_14:
    var_s2_2 = 0;
    var_a0 = 0;
    if ((u8) *var_s1 >= 0x21U) {
        goto block_18;
    }
    var_v0 = var_s1 < var_s3;
loop_16:
    if (var_v0 == 0) {
        goto block_18;
    }
    var_s1 += 1;
    var_v0 = var_s1 < var_s3;
    if ((u8) *var_s1 < 0x21U) {
        goto loop_16;
    }
block_18:
    var_v1 = *var_s1;
    if (var_v1 == 0x3B) {
        goto block_40;
    }
    var_s5 = var_s1;
    if (var_v1 < 0x21U) {
        goto block_25;
    }
    if (var_v1 == 0x3D) {
        goto block_25;
    }
    var_v0_2 = var_s1 < var_s3;
loop_22:
    if (var_v0_2 == 0) {
        goto block_25;
    }
    var_s1 += 1;
    temp_v1 = *var_s1;
    if (temp_v1 < 0x21U) {
        goto block_25;
    }
    var_v0_2 = var_s1 < var_s3;
    if (temp_v1 != 0x3D) {
        goto loop_22;
    }
block_25:
    var_a0 = *var_s1 == 0x3D;
    if (var_s1 >= var_s3) {
        goto block_36;
    }
    *var_s1 = 0U;
    var_s1 += 1;
    if (var_a0 != 0) {
        goto loop_35;
    }
    goto loop_30;
block_28:
    if (var_s1 >= var_s3) {
        goto block_31;
    }
    var_s1 += 1;
loop_30:
    if ((u8) *var_s1 < 0x21U) {
        goto block_28;
    }
block_31:
    if (*var_s1 != 0x3D) {
        goto loop_35;
    }
    var_s1 += 1;
    var_a0 = 1;
    goto loop_35;
block_33:
    var_s2_2 = var_s1;
    if (var_s1 >= var_s3) {
        goto block_39;
    }
    var_s1 += 1;
loop_35:
    if ((u8) *var_s1 < 0x21U) {
        goto block_33;
    }
block_36:
    var_s2_2 = var_s1;
    goto block_39;
block_37:
    if (var_v0_3 == 0) {
        goto block_42;
    }
    var_s1 += 1;
block_39:
    var_v1 = *var_s1;
block_40:
    var_v0_3 = var_s1 < var_s3;
    if (var_v1 >= 0x20U) {
        goto block_37;
    }
    var_v0_3 = var_s1 < var_s3;
    if (var_v1 == 9) {
        goto block_37;
    }
block_42:
    var_v0_4 = var_s1 < var_s3;
    if (var_a0 == 0) {
        goto block_49;
    }
    *var_s1 = 0;
    temp_s0_2 = (var_s4 + 4 + (strlen((u8 *) var_s2_2) + 1) + 3) & ~3;
    if ((u32) D_800DD6E8.unk8 < temp_s0_2) {
        goto block_47;
    }
    if (var_fp != 0) {
        goto block_46;
    }
    D_8007F9D0 = temp_s0_2;
block_46:
    *var_s4 = func_80076508((u8 *) var_s5);
    strcpy(var_s4 + 4, (u8 *) var_s2_2);
    var_s4 = temp_s0_2;
    D_800DD6E8.unk0 = (u32) (D_800DD6E8.unk0 + 1);
    goto block_48;
block_47:
    var_s7 = 1;
block_48:
    var_v0_4 = var_s1 < var_s3;
block_49:
    if (var_v0_4 == 0) {
        goto block_51;
    }
    var_s5 = 0;
    if (var_s7 == 0) {
        goto loop_14;
    }
block_51:
    if (var_s7 != 0) {
        goto block_53;
    }
    sp58 = 1;
block_53:
    if (var_fp != 0) {
        goto block_57;
    }
    if ((u32) (D_8007F9A8.unk28 - D_800DD6E8.unk4) >= (u32) D_800B5CDC) {
        goto block_56;
    }
    D_8007F9A8.unk28 = (u32) (D_800DD6E8.unk4 + ((D_800B5CDC + 3) & ~3));
block_56:
    D_800DD6E8.unk8 = (u32) D_8007F9A8.unk28;
block_57:
    func_80062688(&sp10);
block_58:
    return sp58;
}
