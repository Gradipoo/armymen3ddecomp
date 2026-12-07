/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_80073E8C(s32 arg0, s32 arg1) {
    s32 temp_a1;
    s32 temp_s0;

    temp_s0 = D_800E1508.unk28;
    temp_a1 = arg1 & ~0x7FF;
    D_800E1508.unk28 = arg0;
    D_800E1508.unk2C = temp_a1;
    func_80073E70(temp_a1);
    return temp_s0;
}

void func_80073ECC(s32 *arg0, s32 *arg1) {
    *arg0 = D_800E1508.unk28;
    *arg1 = D_800E1508.unk2C;
}
