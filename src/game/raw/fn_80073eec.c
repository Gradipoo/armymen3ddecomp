/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
u32 func_80073EEC(s32 arg0, s32 arg1) {
    u32 var_a0;

    var_a0 = arg0 + arg1;
    if (var_a0 >= (u32) D_800E1534) {
        var_a0 -= D_800E1534;
    }
    return var_a0;
}
