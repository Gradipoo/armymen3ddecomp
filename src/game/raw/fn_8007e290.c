/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8007E290(s32 arg0) {
    if (arg0 != 0) {
        D_800E1A08 &= ~2;
        return;
    }
    D_800E1A08 |= 2;
}
