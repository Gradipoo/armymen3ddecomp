/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8007EA1C(s32 arg0) {
    ? *var_s0;
    u32 temp_v1;
    u32 var_s1;

    D_800E1A08.unkC = 0;
    if (D_800E1A08.unk0 & 1) {
        var_s1 = 0;
        var_s0 = &D_800E1A08;
        D_800E1A08.unk8 = (u32) (D_800E1A08.unk8 + arg0);
        do {
            temp_v1 = var_s0->unk1C;
            if ((var_s0->unk16 == 0) && (temp_v1 != 0) && ((u32) D_800E1A08.unk8 >= temp_v1)) {
                func_8007E8EC(var_s1);
            }
            var_s1 += 1;
            var_s0 += 0x10;
        } while (var_s1 < 0x18U);
        return;
    }
    D_800E1A08.unk8 = 0U;
}
