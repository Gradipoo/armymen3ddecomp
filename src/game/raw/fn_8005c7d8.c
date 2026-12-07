/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_8005C7D8(s32 arg0, ? arg1) {
    s32 var_s0;
    s32 var_v0;

    var_s0 = func_8005C1A0(0x10, 1);
    if (var_s0 != 0) {
        func_8007F598(&D_800D89DC, arg0 + 0x32D, 0x11);
        func_8005C254(arg0 + 0x9C);
        var_s0 = func_8005C514(arg0, arg1);
        var_v0 = var_s0;
        if (var_s0 == 0) {
            memset(&D_800D89DC, 0, 0x11);
            goto block_3;
        }
    } else {
block_3:
        var_v0 = var_s0;
    }
    return var_v0;
}
