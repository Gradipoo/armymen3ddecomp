/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80062100(s32 arg0, s8 *arg1) {
    s32 var_s0;
    void *temp_v1;
    void *var_a0;

    var_s0 = 0;
    if ((*arg1 != 0x5C) && (var_s0 = D_800DD488.unkB8, (var_s0 != 0))) {
        strcpy(&D_800DD488 + 0x38);
        temp_v1 = var_s0 + arg0;
        var_a0 = arg0 + var_s0;
        if (temp_v1->unk-1 != 0x5C) {
            temp_v1->unk0 = 0x5C;
            var_s0 += 1;
            goto block_4;
        }
    } else {
block_4:
        var_a0 = arg0 + var_s0;
    }
    strcpy(var_a0, arg1);
}
