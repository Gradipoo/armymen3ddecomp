/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_8007B334(void *arg0, s32 arg1) {
    s32 var_v1;

    var_v1 = 0x10;
    if (arg1 == 0) {
        var_v1 = arg0->unk8;
    }
    return ((var_v1 * arg0->unkC * arg0->unk10) + 3) & ~3;
}

void func_8007B370(void) {
    D_800E1818.unk4 = (s32) (D_800E1818.unk4 | 3);
}
