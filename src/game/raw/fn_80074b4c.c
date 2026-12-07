/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_80074B4C(void) {
    s32 var_v0;
    void *temp_s0;

    func_8005BE28(&D_80074A90);
    func_8005BE3C(0);
    func_8005BE50(0);
    temp_s0 = &D_800E1508 + 0x40;
    CdIntToPos((u32) D_800E1508.unk6C >> 0xB, temp_s0);
    var_v0 = 1;
    if (CdControl(2, temp_s0, 0) == 0) {
        func_8007424C(5);
        var_v0 = 0;
    }
    return var_v0;
}
