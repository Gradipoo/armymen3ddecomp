/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_80062E0C(s32 arg0, ? arg1) {
    ? sp10;
    s32 temp_v0;
    s32 var_s0;
    s32 var_v0;

    var_s0 = 0;
    var_v0 = 0;
    if (func_80062434(&sp10, arg0) != 0) {
        temp_v0 = func_800627D4(&sp10, arg1, sp1C);
        if (temp_v0 == sp1C) {
            var_s0 = temp_v0;
        }
        var_v0 = var_s0;
        if (func_80062688(&sp10) == 0) {
            var_v0 = 0;
        }
    }
    return var_v0;
}
