/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80061F80(s8 *arg0, u32 *arg1, s32 *arg2, s8 **arg3) {
    ? sp10;
    s32 sp20;
    ? *var_s0;
    s32 var_s3;
    s8 *var_s4;
    s8 *var_v0;
    s8 temp_s0;
    u32 var_s1;
    u32 var_s1_2;
    u32 var_s2;
    void *var_v0_2;

    var_s4 = arg0;
    var_s3 = 0;
    var_s1 = 0;
    var_v0 = arg0;
loop_1:
    temp_s0 = *var_v0;
    *(&sp10 + var_s1) = tolower(temp_s0);
    if (temp_s0 != 0x3A) {
        var_v0_2 = sp + var_s1;
        if (temp_s0 != 0) {
            var_s1 += 1;
            var_v0 = arg0 + var_s1;
            if (var_s1 >= 9U) {
                goto block_4;
            }
            goto loop_1;
        }
    } else {
        var_s1 += 1;
        var_s4 = arg0 + var_s1;
        var_s3 = 1;
block_4:
        var_v0_2 = sp + var_s1;
    }
    var_v0_2->unk10 = 0;
    if (var_s3 != 0) {
        var_s2 = -1U;
        var_s1_2 = 0;
        if (D_800DD488.unk8 != 0) {
            var_s0 = &D_800DD488;
loop_8:
            sp20 = 0;
            if (var_s0->unkC(1, &sp10, arg2, &sp20) != 0) {
                var_s2 = var_s1_2;
                if (sp20 != 0) {
                    var_s4 = arg0;
                }
            } else {
                var_s1_2 += 1;
                var_s0 += 4;
                if (var_s1_2 < (u32) D_800DD488.unk8) {
                    goto loop_8;
                }
            }
        }
        *arg1 = var_s2;
    } else {
        *arg1 = D_800DD488.unk0;
        *arg2 = D_800DD488.unk4;
    }
    if (arg3 != NULL) {
        *arg3 = var_s4;
    }
}
