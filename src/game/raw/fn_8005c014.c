/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_8005C014(void) {
    s32 var_v1;

    var_v1 = 0;
    if (D_800D89B8.unk4 & 1) {
        var_v1 = CdDiskReady(1) == 2;
    }
    return var_v1;
}
