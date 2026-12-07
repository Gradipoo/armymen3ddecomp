/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8007C334(s32 arg0) {
    saved_reg_gp->unk34 = arg0;
    saved_reg_gp->unk38 = arg0;
}

s32 func_8007C344(void) {
    return saved_reg_gp->unk34;
}

s32 func_8007C350(void) {
    return saved_reg_gp->unk38;
}
