/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_8005BE28(s32 arg0) {
    s32 temp_v0;

    temp_v0 = D_800D89B8.unk8;
    D_800D89B8.unk8 = arg0;
    return temp_v0;
}
