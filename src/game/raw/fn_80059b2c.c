/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_80059B2C(BkName *arg0, s32 *arg1) {
    s32 var_a2;
    s32 var_v0;

    var_a2 = 0;
    if ((arg0->unk3 == 0x3A) && (arg0->unk0 == 0x62) && (arg0->unk1 == 0x6B)) {
        var_a2 = 1;
        var_v0 = (arg0->unk2 - 0x30) * 0x10;
        goto block_8;
    }
    if ((arg0->unk4 == 0x3A) && (arg0->unk0 == 0x62) && (arg0->unk1 == 0x6B)) {
        var_a2 = 1;
        var_v0 = ((arg0->unk2 - 0x30) * 0x10) | (arg0->unk3 - 0x30);
block_8:
        *arg1 = var_v0;
    }
    return var_a2;
}
