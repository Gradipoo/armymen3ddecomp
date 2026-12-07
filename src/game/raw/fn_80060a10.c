/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
? *func_80060A10(s32 arg0) {
    if (arg0 == 0) {
        return &D_800B3BA0;
    }
    if (arg0 != 1) {
        return NULL;
    }
    return &D_800B3BC4;
}
