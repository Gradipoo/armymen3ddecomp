/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_80059C30(s8 arg0) {
    if ((arg0 < 0x14) && (arg0 >= 0x11)) {
        return (D_800D8542 << 7) - 0x780;
    }
    return 0x80;
}
