/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s8 *func_8005CA78(s8 *arg0, s32 *arg1, ? arg3) {
    ? sp10;
    ? *var_a2;
    ? var_a3;
    s32 var_v0_2;
    s32 var_v1;
    s8 *var_s0;
    s8 var_v0;
    s8 var_v0_3;
    s8 var_v0_4;
    u32 var_a1;
    u8 *temp_v0;
    u8 *temp_v0_2;
    u8 temp_a0;
    u8 var_a0;

    var_a3 = arg3;
    var_s0 = arg0;
    var_a2 = (? *)0x5C;
    var_a0 = (u8) *var_s0;
    if (*var_s0 == 0x5C) {
        var_s0 += 1;
        var_a0 = *var_s0;
    }
    var_a1 = 0;
    if ((s8) var_a0 != 0) {
        var_a2 = &sp10;
        if ((s8) var_a0 != 0x5C) {
            var_a3 = 0x5C;
            var_v0 = (s8) var_a0;
loop_5:
            temp_v0 = var_a2 + var_a1;
            if (var_v0 != 0x2E) {
                var_a1 += 1;
                var_s0 += 1;
                *temp_v0 = var_a0;
                var_a0 = *var_s0;
                if (var_a1 < 8U) {
                    if ((s8) var_a0 != 0) {
                        var_v0 = (s8) var_a0;
                        if ((s8) var_a0 == 0x5C) {
                            goto block_9;
                        }
                        goto loop_5;
                    }
                    goto block_15;
                }
            }
            goto block_9;
        }
block_9:
        var_v1 = var_a0 << 0x18;
        var_a2 = (? *) (s8) var_a0;
        if ((var_a2 != NULL) && (var_a2 != (? *)0x5C)) {
            var_a3 = 0x2E;
            var_a2 = (? *)0x5C;
loop_12:
            var_v0_2 = var_a1 < 0xCU;
            if ((var_v1 >> 0x18) != 0x2E) {
                var_s0 += 1;
                var_a0 = *var_s0;
                var_v1 = var_a0 << 0x18;
                if (((s8) var_a0 == 0) || ((s8) var_a0 == 0x5C)) {
                    goto block_15;
                }
                goto loop_12;
            }
        } else {
            goto block_15;
        }
    } else {
block_15:
        var_v0_2 = var_a1 < 0xCU;
    }
    if ((var_v0_2 != 0) && ((var_a0 << 0x18) != 0)) {
        var_a2 = (? *)0x5C;
        var_v0_3 = (s8) var_a0;
loop_19:
        temp_v0_2 = &sp10 + var_a1;
        if (var_v0_3 != 0x5C) {
            var_a1 += 1;
            var_s0 += 1;
            *temp_v0_2 = var_a0;
            var_a0 = *var_s0;
            if (var_a1 < 0xCU) {
                var_v0_3 = (s8) var_a0;
                if ((var_a0 << 0x18) != 0) {
                    goto loop_19;
                }
            }
        }
    }
    (sp + var_a1)->unk10 = 0;
    if ((var_a0 << 0x18) != 0) {
        var_v0_4 = (s8) var_a0;
loop_24:
        if (var_v0_4 != 0x5C) {
            var_s0 += 1;
            temp_a0 = *var_s0;
            var_v0_4 = (s8) temp_a0;
            if ((temp_a0 << 0x18) != 0) {
                goto loop_24;
            }
        }
    }
    *arg1 = func_80076508(&sp10, var_a1, (s8) var_a2, var_a3);
    return var_s0;
}
