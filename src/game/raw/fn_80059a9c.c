/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80059A9C(s32 arg0, s32 *arg1, s32 *arg2) {
    s32 temp_v0;
    u32 temp_s1;

    temp_s1 = VSync(-1) + 1 + arg0;
loop_1:
    temp_v0 = MemCardSync(1, arg1, arg2);
    if (temp_v0 == 0) {
        if (VSync(-1) < temp_s1) {
            goto loop_1;
        }
    }
    if (temp_v0 != 1) {
        *arg1 = 0;
        *arg2 = -1;
    }
}
