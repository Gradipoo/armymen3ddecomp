/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8007C440(s32 arg0) {
    u32 temp_v1;

    temp_v1 = D_800E1920.unk4 - ((arg0 + 7) & ~7);
    if ((temp_v1 >= (u32) D_800E1920.unk0) && ((u32) D_800E1920.unk8 >= temp_v1)) {
        D_800E1920.unk4 = temp_v1;
    }
}

s32 func_8007C48C(void) {
    return D_800E1920.unk8 - D_800E1920.unk4;
}

void func_8007C4A4(void) {
    if (saved_reg_gp->unk10 == 0) {
        saved_reg_gp->unk10 = 1;
        func_80092174();
    }
}
