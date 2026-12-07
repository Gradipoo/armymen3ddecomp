/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_80063668(s32 arg0) {
    ? sp10;
    s32 var_v0;

    var_v0 = 0;
    if (func_80062434(&sp10, arg0) != 0) {
        func_80062688(&sp10);
        var_v0 = sp1C;
    }
    return var_v0;
}
