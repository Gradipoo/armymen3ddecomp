/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8005C058(s8 arg0) {
    s8 sp10;
    s32 temp_v0;
    s32 temp_v0_2;

    temp_v0 = func_800818CC();
    if (temp_v0 != arg0) {
        temp_v0_2 = func_8005BE28(0);
        sp10 = arg0;
        CdControlB(0xE, &sp10, 0);
        if ((temp_v0 & 0x80) != (arg0 & 0x80)) {
            D_800D89B8 += 1;
            VSync(0);
            VSync(0);
            VSync(0);
            VSync(0);
        }
        func_8005BE28(temp_v0_2);
    }
}
