/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_80059DE4(u32 arg0) {
    s32 sp10;
    u32 sp14;
    ? *var_v1;
    s32 temp_s2;
    s32 var_s0;

    var_s0 = 0;
    temp_s2 = ((arg0 >> 2) & 4) | (arg0 & 3);
    sp10 = 0;
    MemCardCallback(0);
    if (MemCardExist(arg0) != 0) {
        func_80059A9C(0x18, &sp10, &sp14);
    }
    if (sp10 == 1) {
        if (sp14 != 0) {
            if (sp14 != 3) {
                var_v1 = &D_800D8458;
            } else {
                goto block_7;
            }
        } else {
            var_s0 = ((temp_s2 * 4) + &D_800D8458)->unk8;
            if (var_s0 == 0xFFFF0000) {
block_7:
                sp10 = 0;
                if (MemCardAccept(arg0) != 0) {
                    func_80059A9C(0xA4, &sp10, &sp14);
                }
                if (sp10 == 2) {
                    if (sp14 == 3) {
                        sp10 = 0;
                        if (MemCardAccept(arg0) != 0) {
                            func_80059A9C(0xA4, &sp10, &sp14);
                        }
                    }
                    if (sp10 == 2) {
                        if (sp14 == 0) {
                            var_s0 = 7;
                        } else if (sp14 < 5U) {
                            if (sp14 >= 3U) {
                                var_s0 = 5;
                            }
                        }
                    }
                }
            }
            goto block_20;
        }
    } else {
block_20:
        var_v1 = &D_800D8458;
    }
    ((temp_s2 * 4) + var_v1)->unk8 = var_s0;
    return var_s0;
}
