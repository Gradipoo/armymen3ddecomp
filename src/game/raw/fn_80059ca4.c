/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_80059CA4(s32 arg0) {
    s32 temp_a1;
    u32 var_v0;

    temp_a1 = ((u32) D_800D8458.unk4 >> 4) & 1;
    if (arg0 != 0) {
        var_v0 = D_800D8458.unk4 | 0x10;
    } else {
        var_v0 = D_800D8458.unk4 & ~0x10;
    }
    D_800D8458.unk4 = var_v0;
    return temp_a1;
}
