/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void **func_8007A540(u32 arg0, u32 arg1) {
    s32 *var_s0;
    s32 var_s1;
    u32 var_s2;
    u32 var_s3;
    u32 var_v0;
    void *temp_v0;

    var_s2 = arg0;
    var_s3 = 0;
    if (var_s2 < arg1) {
loop_1:
        var_s0 = (*var_s2)->unkC;
        var_s1 = 1;
        if (*var_s0 != 0) {
loop_2:
            if (var_s1 != 0) {
                temp_v0 = func_8007A4E4(*var_s0);
                if (temp_v0 == NULL) {
                    M2C_BREAK(0);
loop_5:
                    goto loop_5;
                }
                if (temp_v0->unk8 == 0) {
                    var_s1 = 0;
                }
                var_s0 += 4;
                if (*var_s0 == 0) {
                    goto block_9;
                }
                goto loop_2;
            }
            goto block_11;
        }
block_9:
        if (var_s1 != 0) {
            var_s3 = var_s2;
        }
block_11:
        var_s2 += 4;
        var_v0 = var_s3;
        if (var_s2 < arg1) {
            if (var_s3 != 0) {
                goto block_13;
            }
            goto loop_1;
        }
        /* Duplicate return node #14. Try simplifying control flow for better match */
        return (void **) var_v0;
    }
block_13:
    var_v0 = var_s3;
    return (void **) var_v0;
}
