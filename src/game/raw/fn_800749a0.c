/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_800749A0(s32 arg0) {
    s32 temp_v1;
    s32 var_s0;
    s32 var_s1;

    var_s1 = arg0;
    var_s0 = 1;
    temp_v1 = var_s1 & 0xFF;
    if (temp_v1 == 1) {
        func_8005BE3C(&D_8007490C);
        if (CdGetSector(&D_800E157C, 3) != 0) {
            var_s0 = 0;
        } else {
            var_s1 = 5;
        }
    } else if ((temp_v1 == 5) && !(D_800E1508.unk24 & 0x20)) {
        var_s0 = 0;
        D_800E1508.unk14 = (s32) (D_800E1508.unk14 + 1);
        func_80074B4C();
    }
    if (var_s0 != 0) {
        func_8007424C(var_s1 & 0xFF);
    }
}
