/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_8005C1A0(s32 arg0, ? arg1, ? arg2) {
    ? sp10;
    s32 var_v0;

    CdIntToPos(arg1, &sp10);
    var_v0 = CdControlB(2, &sp10, 0) == 0;
    if (var_v0 == 0) {
        if (!(func_800818CC() & 0x80)) {
            VSync(0);
            VSync(0);
            VSync(0);
            VSync(0);
        }
        var_v0 = CdRead(arg2, arg0, 0x80) == 0;
        if (var_v0 == 0) {
            var_v0 = CdReadSync(0, 0) != 0;
        }
    }
    return var_v0 ^ 1;
}
