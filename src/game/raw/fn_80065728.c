/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80065728(void) {
    s32 sp10;
    s32 sp14;
    s32 temp_v0;
    s32 temp_v0_2;
    s32 var_s0;

    var_s0 = 0;
    if (D_800DEA0C == 0) {
        if (D_800DEA10 == 0) {
            if (D_800DEA08 == 0) {
                temp_v0 = func_80062304(&D_800B59B4);
                if (!(temp_v0 & 1)) {
                    D_800DEA08 = 1;
                } else if (!(temp_v0 & 2)) {
                    D_800DEA08 = 2;
                } else {
                    D_800DEA08 = 3;
                    D_800DDB2C = func_8007D234(2);
                }
            }
            var_s0 = 1;
        }
    } else {
        temp_v0_2 = MemCardSync(1, &sp10, &sp14);
        if (temp_v0_2 == 1) {
            if (sp10 == temp_v0_2) {
                if (sp14 == 3) {
                    D_800DEA08 = 0;
                    goto block_17;
                }
                if (sp14 != 0) {
                    if ((D_800DEA08 != 2) && (D_800DEA08 != temp_v0_2)) {
                        D_800DEA08 = 0;
block_17:
                        func_80059F88(0);
                    }
                }
            }
            D_800DEA0C = 0;
        } else if (temp_v0_2 != 0) {
            var_s0 = 1;
            D_800DEA0C = 0;
        }
    }
    if (var_s0 != 0) {
        MemCardCallback(0);
        if (MemCardExist(0) != 0) {
            D_800DEA0C = 1;
        }
    }
}
