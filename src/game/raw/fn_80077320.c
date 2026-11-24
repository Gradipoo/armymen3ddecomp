/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80077320(void) {
    memset(&D_800E1650, 0, 0x130);
    D_800E1650.unk108 = 0;
    if ((D_8007F9A8 != 0) && (PCinit() != 0)) {
        D_8007F9A8 = 0;
    }
}
