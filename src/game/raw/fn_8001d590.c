/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_8001D590(s32 arg0, s32 arg1, s32 arg2) {
    ? sp10;
    s32 var_s0;

    var_s0 = 0;
    if (arg2 > 0) {
        do {
loop_2:
            if (func_80062434(&sp10, arg0) == 0) {
                goto loop_2;
            }
            if (func_800627D4(&sp10, arg1, arg2) == arg2) {
                var_s0 = arg1;
            }
            func_80062688(&sp10);
        } while (var_s0 == 0);
    }
    return var_s0;
}
