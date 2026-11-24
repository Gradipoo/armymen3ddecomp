/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_8007EAC8(s32 *arg0, s32 arg1, ? arg2) {
    *arg0 = 0;
    memset(arg0 + 4, 0x80, 0x18);
    memset(arg0 + (arg1 + 4), 0, arg2);
    return 1;
}

s32 func_8007EB2C(s32 *arg0, s32 arg1) {
    s32 temp_v0;

    temp_v0 = *arg0;
    *arg0 = arg1;
    return temp_v0;
}
