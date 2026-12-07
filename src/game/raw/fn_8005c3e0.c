/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void *func_8005C3E0(u32 arg0) {
    s32 var_v0;
    s32 var_v0_2;
    u32 temp_v1;
    u32 temp_v1_2;
    u32 temp_v1_3;
    u32 var_a1;
    u32 var_a1_2;
    u32 var_a2;
    u32 var_a3;
    u32 var_t0;
    u32 var_t2;
    u32 var_t3;
    u32 var_t4;

    var_a2 = -1U;
    var_t2 = 0;
    var_a3 = -1U;
    var_t3 = 0;
    var_t0 = -1U;
    var_a1_2 = D_800D89D0.unk0;
    var_t4 = 0;
    if (var_a1_2 < (u32) D_800D89D0.unk4) {
        do {
            if ((var_a1_2->unk4 & 0xC0000000) == 0xC0000000) {
                temp_v1 = var_a1_2->unk0;
                if (temp_v1 < var_t0) {
                    var_t0 = temp_v1;
                    var_t4 = var_a1_2;
                }
                if (temp_v1 < arg0) {
                    temp_v1_2 = arg0 - temp_v1;
                    if (temp_v1_2 < var_a3) {
                        var_a3 = temp_v1_2;
                        var_t3 = var_a1_2;
                    }
                } else {
                    temp_v1_3 = temp_v1 - arg0;
                    if (temp_v1_3 < var_a2) {
                        var_a2 = temp_v1_3;
                        var_t2 = var_a1_2;
                    }
                }
            }
            var_a1_2 += 0xC;
        } while (var_a1_2 < (u32) D_800D89D0.unk4);
    }
    if (var_a2 >= 0xAU) {
        if (var_a2 < 0x64U) {
            var_v0 = var_a3 < 0x64U;
            if (var_a2 < (u32) (var_a3 * 2)) {
                goto block_14;
            }
            goto block_16;
        }
        var_v0 = var_a3 < 0x64U;
block_16:
        var_a1 = var_t3;
        if (var_v0 == 0) {
            var_v0_2 = var_a3 < var_a2;
            if ((var_a2 >= 0x2711U) && (var_v0_2 = var_a3 < var_a2, ((var_a3 < 0x2711U) == 0))) {
                var_a1 = var_t4;
                if (var_t0 == -1U) {
                    var_v0_2 = var_a3 < var_a2;
                    goto block_21;
                }
            } else {
block_21:
                var_a1 = var_t2;
                if (var_v0_2 != 0) {
                    var_a1 = var_t3;
                }
            }
        }
    } else {
block_14:
        var_a1 = var_t2;
    }
    if (var_a1 == 0) {
        var_a1 = (u32) D_800D89D4;
    }
    return (void *) var_a1;
}
