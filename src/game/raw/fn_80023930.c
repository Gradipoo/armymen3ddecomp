/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80023930(void) {
    ? *var_s2;
    s32 temp_s0;
    s32 var_a3;
    s32 var_s3;
    void *temp_s4;

    var_s3 = 0;
    D_8009F820.unk5F8 = 0;
    if (D_8009F820.unk7C > 0) {
        temp_s4 = &D_8009F820 + 0xC;
        var_s2 = &D_8009F820;
loop_2:
        var_a3 = 0;
        if (var_s2->unk80 > 0) {
loop_3:
            if (D_8009F820.unk5F8 == 0) {
                temp_s0 = var_a3 + 1;
                sprintf(temp_s4, &D_800BFDCC, var_s2->unkC4, temp_s0);
                if (func_80063668(temp_s4) != 0) {
                    D_8009F820.unk5F8 = 1;
                    D_8009F820.unk5F0 = 0;
                    D_8009F820.unk5F4 = 0;
                }
                var_a3 = temp_s0;
                if (var_a3 < var_s2->unk80) {
                    goto loop_3;
                }
            }
        }
        var_s3 += 1;
        var_s2 += 4;
        if ((var_s3 < D_8009F820.unk7C) && (D_8009F820.unk5F8 == 0)) {
            goto loop_2;
        }
    }
}
