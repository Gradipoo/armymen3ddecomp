/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8007B2D8(void) {
    memset(&D_800E1818, 0, 0x9C);
}

void func_8007B304(void *arg0, s32 arg1) {
    if (arg1 != 0) {
        arg0->unk3C = (s32) (arg0->unk3C | 1);
        return;
    }
    arg0->unk3C = (s32) (arg0->unk3C & ~1);
}
