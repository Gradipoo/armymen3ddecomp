/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_8007D234(u32 arg0) {
    s32 var_s0;
    s32 var_s0_2;
    s32 var_v0;
    s32 var_v0_2;
    void *temp_v1;

    var_s0 = 0;
    if (arg0 < 4U) {
        temp_v1 = (arg0 * 0x14) + &D_800E1940;
        var_s0_2 = temp_v1->unk4;
        var_v0 = var_s0_2;
        if (arg0 < 2U) {
            var_v0_2 = arg0 * 2;
            if (temp_v1->unk0 == 0) {
                var_s0_2 += GetRCnt(((arg0 * 0xC) + &D_800E1940)->unk50) & 0xFFFF;
                var_v0_2 = arg0 * 2;
            }
            var_v0 = var_s0_2;
            if ((((var_v0_2 + arg0) * 4) + &D_800E1940)->unk58 == 0) {
                var_s0 = var_s0_2 & 0xFFFF;
                goto block_6;
            }
        }
    } else {
block_6:
        var_v0 = var_s0;
    }
    return var_v0;
}
