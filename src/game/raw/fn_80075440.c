/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80075440(void) {
    s32 temp_s0;
    s32 temp_v0;
    u32 var_s1;

    memset(&D_800E1588, 0, 0x28);
    D_800E1588.unkC = (s32) D_8007F9A8.unk28;
    temp_v0 = CdGetToc(D_8007F9A8.unk28);
    if (temp_v0 > 0) {
        D_800E1588.unk4 = temp_v0;
        D_800E1588.unk8 = temp_v0;
        D_800E1588.unk0 = (s32) (D_800E1588.unk0 | 1);
        var_s1 = 1;
        if ((u32) temp_v0 < (u32) D_800B5CD8) {
            D_800E1588.unk8 = (s32) D_800B5CD8;
        }
        D_8007F9A8.unk28 = (s32) (D_8007F9A8.unk28 + ((D_800E1588.unk8 + 1) * 4));
        if (temp_v0 != 0) {
            do {
                temp_s0 = var_s1 * 4;
                CdIntToPos(CdPosToInt(D_800E1588.unkC + temp_s0) - 0x4A, D_800E1588.unkC + temp_s0);
                var_s1 += 1;
            } while ((u32) D_800E1588.unk4 >= var_s1);
        }
    } else if (D_800B5CD8 != 0) {
        D_800E1588.unk8 = (s32) D_800B5CD8;
        D_800E1588.unkC = (s32) D_8007F9A8.unk28;
        D_8007F9A8.unk28 = (s32) (D_8007F9A8.unk28 + ((D_800B5CD8 + 1) * 4));
    }
}
