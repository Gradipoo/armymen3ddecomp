/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 *func_8007A4E4(s32 arg0) {
    s32 *temp_v1;
    s32 *var_a2;
    u32 var_a1;

    var_a1 = D_8007F9A8.unk8;
    var_a2 = NULL;
    if (var_a1 < (u32) D_8007F9A8.unkC) {
loop_1:
        temp_v1 = *var_a1;
        if (*temp_v1 == arg0) {
            var_a2 = temp_v1;
        }
        var_a1 += 4;
        if ((var_a1 < (u32) D_8007F9A8.unkC) && (var_a2 == NULL)) {
            goto loop_1;
        }
    }
    return var_a2;
}
