/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_8006326C(void *arg0, s32 arg1, u32 arg2, ? (*arg3)(void *, s32, ?)) {
    ? (*var_s4)(void *, s32, ?);
    s32 temp_a0;
    s32 temp_v0;
    s32 var_s2;
    s32 var_s5;
    s32 var_s6;
    u32 temp_v1;
    u32 var_s3;
    void *temp_s0;

    var_s5 = arg1;
    var_s3 = arg2;
    var_s4 = arg3;
    if (arg0->unk14 != 0) {
        var_s2 = 1;
        arg0->unk18 = var_s5;
        arg0->unk1C = var_s3;
        arg0->unk20 = var_s4;
    } else {
        arg0->unk18 = 0;
        do {
            var_s2 = 0;
            temp_v1 = arg0->unkC - arg0->unk10;
            var_s6 = 0;
            if (temp_v1 < var_s3) {
                var_s3 = temp_v1;
            }
            if (var_s3 != 0) {
                temp_a0 = arg0->unk0;
                temp_s0 = (temp_a0 * 4) + &D_800DD488;
                if (temp_s0->unk140 != NULL) {
                    func_800623D4(temp_a0);
                }
                temp_s0->unk190 = var_s4;
                temp_s0->unk140 = arg0;
                arg0->unk14 = 1;
                var_s2 = temp_s0->unkC(0xA, arg0->unk8, arg0->unk10, var_s5, var_s3, &D_80063208);
                if (var_s2 == 0) {
                    temp_s0->unk140 = NULL;
                }
                goto block_12;
            }
            if (var_s4 != NULL) {
                arg0->unk14 = 1;
                var_s4(arg0, var_s5, 0);
block_12:
                arg0->unk14 = 0;
            }
            temp_v0 = arg0->unk18;
            if (temp_v0 != 0) {
                var_s5 = temp_v0;
                var_s3 = arg0->unk1C;
                var_s4 = arg0->unk20;
                var_s6 = 1;
                arg0->unk20 = NULL;
                arg0->unk18 = 0;
            }
        } while (var_s6 != 0);
    }
    return var_s2;
}
