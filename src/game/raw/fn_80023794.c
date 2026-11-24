/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80023794(s32 arg0, s32 arg1, s32 arg2) {
    s32 temp_v0;
    s32 temp_v0_2;
    s32 var_s1;

loop_1:
    var_s1 = 0;
    if (arg1 == 0) {
        var_s1 = func_80063B34(arg0, 0);
    } else {
        temp_v0 = func_80063668(arg0);
        if (temp_v0 != 0) {
            temp_v0_2 = func_80076BA0(-1, temp_v0 + 1);
            if (temp_v0_2 != 0) {
                var_s1 = func_80063B34(arg0, temp_v0_2);
                func_800770A4(temp_v0_2);
            }
        }
    }
    if ((arg2 != 0) && (var_s1 == 0)) {
        goto loop_1;
    }
}
