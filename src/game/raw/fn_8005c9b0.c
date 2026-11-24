/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8005C9B0(u8 *arg0, s32 arg1) {
    s32 var_v1;
    s8 var_v0;
    u8 *temp_v0;
    u8 var_a2;

    var_a2 = *arg0;
    var_v1 = 0;
    if ((var_a2 << 0x18) != 0) {
        var_v0 = (s8) var_a2;
loop_2:
        temp_v0 = arg1 + var_v1;
        if (var_v0 != 0x3B) {
            var_v1 += 1;
            *temp_v0 = var_a2;
            var_a2 = *(arg0 + var_v1);
            var_v0 = (s8) var_a2;
            if ((var_a2 << 0x18) != 0) {
                goto loop_2;
            }
        }
    }
    *(arg1 + var_v1) = 0;
}
