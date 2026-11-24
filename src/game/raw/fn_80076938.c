/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void *func_80076938(void **arg0, s32 arg1, s32 arg2, s32 arg3, u8 arg4) {
    u8 sp10;
    s32 var_v0_2;
    u32 temp_a0;
    u32 temp_s1;
    u32 temp_s2;
    u32 temp_s5;
    u32 temp_s6;
    u32 var_s4;
    void **var_a0;
    void *temp_a1;
    void *var_s0;
    void *var_s2;
    void *var_s7;
    void *var_v0;

    var_a0 = arg0;
    var_s2 = NULL;
    sp10 = arg4;
    if (var_a0 == (void **)-1) {
        var_a0 = func_800768D8();
    }
    var_v0 = NULL;
    if (arg1 != 0) {
        temp_a1 = *var_a0;
        if (temp_a1 != NULL) {
            temp_s6 = (arg1 + 3) & ~3;
            var_s4 = func_800765A8(temp_s6, temp_a1);
            var_v0_2 = var_s4 * 4;
            if (var_s4 < 0x20U) {
loop_5:
                var_s0 = (temp_a1 + var_v0_2)->unk8;
loop_6:
                if ((var_s0 != NULL) && (var_s2 == NULL)) {
                    temp_s1 = var_s0->unk4 & ~1;
                    temp_a0 = temp_s1 - temp_s6;
                    if (temp_s1 >= temp_s6) {
                        var_s7 = var_s0;
                        if (temp_a0 >= 0x10U) {
                            temp_s2 = temp_a0 - 0xC;
                            temp_s5 = func_800765A8(temp_s2);
                            if (arg2 == 0) {
                                var_s7 = func_80076680(temp_a1, var_s0, temp_s2 | 1, temp_s6);
                                if (temp_s5 != var_s4) {
                                    func_80076618(temp_a1, var_s0, temp_s1, var_s4);
                                    goto block_15;
                                }
                                temp_a1->unk4 = (s32) (temp_a1->unk4 - (temp_s1 - temp_s2));
                                goto block_17;
                            }
                            func_80076618(temp_a1, var_s0, temp_s1, var_s4);
                            var_s0 = func_80076680(temp_a1, var_s0, temp_s6, temp_s2 | 1);
block_15:
                            func_800765EC(temp_a1, var_s0, temp_s2, temp_s5);
                            var_s2 = var_s7 + 0xC;
                        } else {
                            func_80076618(temp_a1, var_s0, temp_s1, var_s4);
                            var_s0->unk4 = temp_s1;
block_17:
                            var_s2 = var_s7 + 0xC;
                        }
                    } else {
                        var_s0 = var_s0->unkC;
                    }
                    goto loop_6;
                }
                var_s4 += 1;
                if (var_s4 < 0x20U) {
                    var_v0_2 = var_s4 * 4;
                    if (var_s2 == NULL) {
                        goto loop_5;
                    }
                }
            }
            var_v0 = var_s2;
            if ((var_s2 != NULL) && (arg3 != 0)) {
                memset(var_s2, sp10, temp_s6);
                goto block_24;
            }
        } else {
block_24:
            var_v0 = var_s2;
        }
    }
    return var_v0;
}
