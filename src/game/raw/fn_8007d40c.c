/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8007D40C(u32 arg0) {
    s32 temp_s0;

    if ((arg0 < 4U) && (*((arg0 * 0x14) + &D_800E1940) == 0)) {
        temp_s0 = func_8007D234();
        do {

        } while (func_8007D234(arg0) == temp_s0);
    }
}

s32 func_8007D480(u32 arg0, s32 arg1) {
    s32 var_v1;
    u16 temp_v1;
    void *temp_v0;

    var_v1 = 0;
    if (arg0 < 2U) {
        temp_v0 = (arg0 * 0xC) + &D_800E1940;
        temp_v1 = temp_v0->unk58;
        temp_v0->unk58 = (u16) (arg1 != 0);
        var_v1 = temp_v1 == 1;
    }
    return var_v1;
}
