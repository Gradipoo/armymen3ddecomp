/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_80065FB8(s32 arg0, s32 arg1) {
    s32 temp_v1;
    s32 var_s1;

    func_80065728();
    D_800DEA10 = 1;
    var_s1 = 0;
    if (D_800DEA0C != 0) {
loop_2:
        if (arg1 != 0) {
            func_80065728();
            if (D_800DEA0C != 0) {
                goto loop_2;
            }
        }
    }
    temp_v1 = D_800DEA08;
    if (temp_v1 == 3) {
        func_80065B94();
    }
    if (temp_v1 == 7) {
        if (arg0 == 2) {
            if (D_8009F828 < 0xA) {
                var_s1 = ((D_8009F828 * 0x2E0) + &D_800DEA18)->unk58;
            }
        } else {
            var_s1 = 1;
        }
    }
    D_800DEA10 = 0;
    return var_s1;
}
