/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_8005CC50(s32 *arg1, s32 *arg2) {
    ? sp10;
    s32 sp98;
    s32 var_s2;
    s32 var_v0;
    s8 *var_s1;
    void *var_s0;

    var_s2 = 0;
    func_8005C9B0(&sp10);
    var_s0 = D_800D89D0;
    var_s1 = func_8005CA00(&sp10);
    if (var_s0 != NULL) {
loop_1:
        if (*var_s1 != 0) {
            var_s1 = func_8005CA78(var_s1, &sp98);
            var_s0 = func_8005CBFC(var_s0, sp98);
            if (var_s0 != NULL) {
                goto loop_1;
            }
        }
        var_v0 = 0;
        if (var_s0 != NULL) {
            if (var_s0->unk4 >= 0) {
                *arg1 = var_s0->unk0 << 0xB;
                var_s2 = 1;
                *arg2 = var_s0->unk4 & 0x7FFFFFFF;
            }
            goto block_6;
        }
    } else {
block_6:
        var_v0 = var_s2;
    }
    return var_v0;
}
