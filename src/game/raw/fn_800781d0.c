/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_800781D0(void *arg0, s32 arg1, s32 arg2) {
    s32 var_v1;

    var_v1 = 0;
    if (D_800E1780.unk0 != NULL) {
        arg0->unk1C = 1;
        arg0->unk18 = arg2;
        arg0->unk54 = arg1;
        D_800E1780.unk4 = arg0;
        var_v1 = D_800E1780.unk0(8, arg0->unk54, arg0 + 0x34, 0x20, &D_80078020) != 0;
    }
    return var_v1;
}
