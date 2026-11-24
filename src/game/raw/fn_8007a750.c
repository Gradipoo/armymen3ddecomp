/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8007A750(s32 arg0) {
    ? (*temp_v0)(s32);
    u32 temp_s1;
    u32 var_s0;

    var_s0 = D_8007F9A8.unk10;
    temp_s1 = D_8007F9A8.unk14;
    if (var_s0 < temp_s1) {
loop_1:
        temp_v0 = *var_s0;
        if (temp_v0 != NULL) {
            temp_v0(arg0);
            var_s0 += 4;
            if (var_s0 < temp_s1) {
                goto loop_1;
            }
        }
    }
}
