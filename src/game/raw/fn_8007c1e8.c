/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8007C1E8(void) {
    s32 var_a2;

    var_a2 = D_800B5C9C.unk0;
    if (var_a2 == 0) {
        var_a2 = D_8007F9A8.unk28;
        D_8007F9A8.unk28 = (s32) (var_a2 + D_800B5C9C.unk4);
    }
    D_800E18B8.unkC = var_a2;
    D_800E18B8.unk10 = 0;
    D_800E18B8.unk18 = (u32) D_800B5C9C.unk8;
    D_800E18B8.unk0 = 0x4D495250;
    D_800E18B8.unk14 = (s32) (((u32) D_800B5C9C.unk4 / (u32) D_800B5C9C.unk8) & ~3);
}
