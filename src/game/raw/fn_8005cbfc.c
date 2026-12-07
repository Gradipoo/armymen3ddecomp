/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
u32 func_8005CBFC(void *arg0, s32 arg1) {
    s32 temp_a2;
    u32 temp_a2_2;
    u32 var_a0;
    u32 var_v1;

    temp_a2 = arg0->unk4;
    var_v1 = 0;
    if (temp_a2 < 0) {
        var_a0 = arg0->unk0;
        temp_a2_2 = var_a0 + (temp_a2 & 0x7FFFFFFF);
loop_2:
        if (var_a0 < temp_a2_2) {
            if (var_a0->unk8 == arg1) {
                var_v1 = var_a0;
            }
            var_a0 += 0xC;
            if (var_v1 == 0) {
                goto loop_2;
            }
        }
    }
    return var_v1;
}
