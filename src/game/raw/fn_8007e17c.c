/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8007E17C(s32 arg0, s32 arg1) {
    s32 var_a0;

    var_a0 = arg0;
    if (var_a0 <= 0) {
        var_a0 = 0;
    }
    D_800E19E8.unk4 = var_a0;
    D_800E19E8.unk8 = arg1;
}
