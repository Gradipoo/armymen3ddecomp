/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_800621DC(s32 (*arg0)(?, u32, s32 *)) {
    s32 sp10;
    u32 temp_a1;
    u32 temp_s0;

    temp_s0 = D_800DD488.unk8;
    if (temp_s0 < 0xAU) {
        temp_a1 = temp_s0;
        ((temp_s0 * 4) + &D_800DD488)->unkC = arg0;
        sp10 = 0;
        D_800DD488.unk8 = (u32) (D_800DD488.unk8 + 1);
        if ((arg0(0, temp_a1, &sp10) != 0) && (D_800DD488.unk0 == -1U)) {
            D_800DD488.unk0 = temp_s0;
            D_800DD488.unk4 = sp10;
        }
    }
    return 0;
}
