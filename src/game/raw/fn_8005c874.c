/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8005C874(void) {
    s32 temp_v0;
    u32 var_v1;

    memset(&D_800D89D0, 0, 0x20);
    D_800D89D0.unk0 = (s32) D_8007F9A8.unk28;
    D_800D89D0.unk4 = (s32) D_8007F9A8.unk28;
    D_800D89D0.unk8 = (s32) D_8007F9A8.unk2C;
    if (func_8005C7D8(D_8007F9A8.unk28 + 0x1000, 0) != 0) {
        var_v1 = D_800D89D0.unk4 - D_800D89D0.unk0;
        if (var_v1 < (u32) D_800B5CD4) {
            var_v1 = (D_800B5CD4 + 3) & ~3;
        }
        temp_v0 = D_800D89D0.unk0 + var_v1;
        D_800D89D0.unk8 = temp_v0;
        D_8007F9A8.unk28 = temp_v0;
        return;
    }
    D_800D89D0.unk0 = 0;
    D_800D89D0.unk4 = 0;
    D_800D89D0.unk8 = 0;
}
