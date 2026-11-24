/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8007D12C(u32 arg0) {
    if (arg0 < 4U) {
        *((arg0 * 0x14) + &D_800E1940) = 0;
        if (arg0 < 2U) {
            EnterCriticalSection();
            func_8007CD64(arg0);
            ExitCriticalSection();
        }
    }
}
