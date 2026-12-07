/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
u32 func_80076508(u8 *arg0, s32 arg1) {
    s32 temp_lo;
    s32 var_a1;
    u32 var_s0;
    u32 var_s2;
    u8 *var_s1;
    u8 var_a0;

    var_a1 = arg1;
    var_s1 = arg0;
    var_s2 = 0;
    var_a0 = *var_s1;
    var_s0 = 0;
    if (var_a0 != 0) {
        do {
            temp_lo = (tolower(var_a0, var_a1) & 0xFF) * *((var_s0 * 4) + &D_800B5BF4);
            var_s0 += 1;
            var_a1 = temp_lo;
            var_s2 += var_a1;
            if (var_s0 >= 0x1FU) {
                var_s0 = 0;
            }
            var_s1 += 1;
            var_a0 = *var_s1;
        } while (var_a0 != 0);
    }
    return var_s2;
}
