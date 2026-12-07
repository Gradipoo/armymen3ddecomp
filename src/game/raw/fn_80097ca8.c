/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_80097CA8(void *arg0, ? arg2, ? arg3) {
    ? (*var_v0)(void *, void *, ?, ?);
    ? var_a2;
    ? var_a3;
    s32 temp_v1;
    s32 var_v1;
    s32 var_v1_2;
    u8 temp_a0;
    u8 temp_v1_2;
    void *var_a0;
    void *var_a0_2;

    var_a2 = arg2;
    var_a3 = arg3;
    if (arg0->unkC == NULL) {
        temp_a0 = arg0->unk38;
        temp_v1 = temp_a0 & 0xFF;
        var_a2 = 0x43;
        if (temp_v1 != 0) {
            if (*(&D_800BE758 + (D_800BE6F0 * 4)) != 0) {
                if (temp_v1 != 0x43) {
                    arg0->unk37 = temp_a0;
                    arg0->unk38 = 0U;
                    return 0;
                }
                /* Duplicate return node #40. Try simplifying control flow for better match */
                return 0;
            }
            goto block_39;
        }
        var_v1 = 0;
        var_a3 = 1;
        var_a0 = arg0->unk10->unkC + 0x2C;
loop_6:
        if (((var_a0->unkB != 0x43) && (var_a0->unkC != 0x43)) || (*var_a0->unk0 != 1)) {
            var_v1 += 1;
            var_a0 += 0xF0;
            if (var_v1 >= 4) {
                goto block_10;
            }
            goto loop_6;
        }
        /* Duplicate return node #40. Try simplifying control flow for better match */
        return 0;
    }
block_10:
    if (*arg0->unk3C == 0xF3) {
        if ((arg0->unkE8 != 0) && ((arg0->unk46 != 0xFF) || (arg0->unk49 == 2))) {
            if ((*arg0->unk3C == 0xF3) && (arg0->unk49 == 2) && (arg0->unkE8 != 8)) {
                var_v0 = D_800BE6B4;
                goto block_36;
            }
            goto block_18;
        }
        goto block_33;
    }
block_18:
    temp_v1_2 = arg0->unk46;
    switch (temp_v1_2) {                            /* irregular */
    case 0x1:
        _padCmdParaMode(arg0, 1, var_a2, var_a3);
        return 0;
    case 0xFF:
        if (arg0->unkE8 == 8) {
            var_a0_2 = arg0->unkC;
            var_v1_2 = 0;
            if (var_a0_2 != NULL) {
loop_29:
                var_v1_2 += 1;
                if (var_a0_2->unk46 != 1) {
                    var_a0_2 += 0xF0;
                    if (var_v1_2 >= 4) {
                        return 1;
                    }
                    goto loop_29;
                }
                func_80097CA8(var_a0_2, 1, var_a2, var_a3);
                return 0;
            }
        }
    case 0x0:
        return 0;
    case 0xFE:
        if (arg0->unk49 != 2) {
block_33:
            _padCmdParaMode(arg0, 0, var_a2, var_a3);
            return 0;
        }
        arg0->unk37 = 0U;
block_39:
        /* Duplicate return node #40. Try simplifying control flow for better match */
        return 0;
    default:
        var_v0 = arg0->unk14;
        if (var_v0 != NULL) {
block_36:
            var_v0(arg0, arg0, var_a2, var_a3);
            return 0;
        }
        _padSendAtLoadInfo(arg0, arg0, var_a2, var_a3);
        goto block_39;
    }
}
