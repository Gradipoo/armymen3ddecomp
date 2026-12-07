/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80075E10(void) {
    s32 var_s1;

    var_s1 = 0;
    if (D_800E1588 & 1) {
        D_800E1588 &= ~0x10;
        if (!(D_800E1588 & 2)) {
            func_8007562C(5);
            var_s1 = 1;
        }
        if (D_800E1588 & 4) {
            func_8007569C(5);
            var_s1 = 1;
        }
        if (D_800E1588 & 8) {
            func_8007571C(2);
        }
        if (D_800E1588 & 0x20) {
            func_80075758(5);
            var_s1 = 1;
        }
        if (var_s1 != 0) {
            func_80081964();
            func_8005BE9C();
        }
    }
}

s32 func_80075EEC(u32 arg0, u32 arg1, s32 arg2) {
    s32 var_v0;
    s32 var_v1;

    var_v1 = 0;
    if (arg0 != arg1) {
        var_v1 = 1;
        if (arg2 == 0) {
            var_v0 = arg0 < arg1;
        } else {
            var_v0 = (s32) arg0 < (s32) arg1;
        }
        if (var_v0 != 0) {
            var_v1 = -1;
        }
    }
    return var_v1;
}

void func_80075F1C(void) {
    func_8007F750();
}
