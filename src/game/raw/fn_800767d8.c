/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_800767D8(void **arg0, void *arg1, s32 arg2) {
    s32 temp_s1;
    s32 temp_s3;
    s32 var_s5;
    s32 var_v0;
    u32 temp_s4;
    void *temp_s0;

    var_s5 = 0;
    temp_s4 = arg2 - arg1;
    if (temp_s4 >= 0x88U) {
        temp_s0 = arg1 + 0x88;
        temp_s1 = ((arg2 - temp_s0) - 0xC) & ~3;
        temp_s3 = temp_s1 + 0xC;
        arg1->unk0 = (s32) (temp_s0 + temp_s3);
        arg1->unk4 = temp_s1;
        memset(arg1 + 8, 0U, 0x80);
        (arg1 + (func_800765A8(temp_s1) * 4))->unk8 = temp_s0;
        var_v0 = 0;
        if (temp_s4 >= 0x98U) {
            memset(temp_s0, D_800B5CC9, temp_s3);
            temp_s0->unk8 = arg1;
            arg1->unk88 = 0;
            temp_s0->unk4 = (s32) (temp_s1 | 1);
            temp_s0->unkC = 0;
            if (*saved_reg_gp == NULL) {
                *saved_reg_gp = arg1;
            }
            var_s5 = 1;
            if (arg0 != (void **)-1) {
                *arg0 = arg1;
            }
            goto block_6;
        }
    } else {
block_6:
        var_v0 = var_s5;
    }
    return var_v0;
}
