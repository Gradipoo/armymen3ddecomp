/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_8007C2C4(void) {
    return D_800E18B8.unk8 - D_800E18B8.unk4;
}

void func_8007C2DC(void) {
    PadInitMtap(&D_800E18D8, &D_800E18D8 + 0x22);
}
