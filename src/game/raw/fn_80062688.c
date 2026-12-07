/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_80062688(void *arg0) {
    s32 var_v1;
    u32 temp_a0;
    void *temp_s0;

    temp_a0 = arg0->unk0;
    var_v1 = 0;
    if (temp_a0 < (u32) D_800DD488.unk8) {
        temp_s0 = (temp_a0 * 4) + &D_800DD488;
        if (temp_s0->unk140 == arg0) {
            func_80063608(arg0, &D_800DD488);
        }
        var_v1 = temp_s0->unkC(7, arg0->unk8);
    }
    arg0->unk0 = -1U;
    arg0->unk8 = 0;
    return var_v1;
}
