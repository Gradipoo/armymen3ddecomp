/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8007A420(void) {
    s32 *temp_s3;
    s32 temp_a2;
    s32 temp_v1;
    u32 temp_s2;
    u32 var_s0;
    u32 var_s1;

    temp_s2 = D_8007F9A8.unk14;
    var_s1 = D_8007F9A8.unk10;
    temp_s3 = temp_s2 - 4;
    if (var_s1 < temp_s2) {
loop_1:
        var_s0 = var_s1 + 4;
        if (*var_s1 != 0) {
            if (var_s0 < temp_s2) {
loop_3:
                temp_v1 = *var_s0;
                if (temp_v1 != 0) {
                    temp_a2 = temp_s3 - var_s0;
                    if (temp_v1 == *var_s1) {
                        if (temp_a2 != 0) {
                            func_8007F660((s32 *) var_s0, var_s0 + 4, temp_a2);
                        }
                        *temp_s3 = 0;
                    }
                    var_s0 += 4;
                    if (var_s0 < temp_s2) {
                        goto loop_3;
                    }
                }
            }
            var_s1 += 4;
            if (var_s1 < temp_s2) {
                goto loop_1;
            }
        }
    }
}
