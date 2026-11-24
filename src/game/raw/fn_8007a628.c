/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8007A628(void) {
    ? (*temp_v0_3)(void **);
    s32 var_s1;
    u32 temp_s2;
    u32 var_a0;
    u32 var_s0;
    void **temp_v0;
    void *temp_v0_2;
    void *temp_v1;

    var_s0 = D_8007F9A8.unk8;
    temp_s2 = D_8007F9A8.unkC;
    var_s1 = 1;
    if (var_s0 < temp_s2) {
        var_a0 = var_s0;
loop_2:
        temp_v0 = func_8007A540((void **) var_a0, temp_s2);
        if (temp_v0 == NULL) {
            M2C_BREAK(0);
loop_4:
            goto loop_4;
        }
        if (temp_v0 != var_s0) {
            temp_v1 = *var_s0;
            *var_s0 = (void *) *temp_v0;
            *temp_v0 = temp_v1;
        }
        temp_v0_2 = *var_s0;
        temp_v0_2->unk8 = var_s1;
        temp_v0_3 = temp_v0_2->unk0;
        var_s1 += 1;
        if (temp_v0_3 != NULL) {
            temp_v0_3(temp_v0);
        }
        var_s0 += 4;
        var_a0 = var_s0;
        if (var_s0 >= temp_s2) {

        } else {
            goto loop_2;
        }
    }
}

void func_8007A6E4(void) {
    ? (*temp_v0)();
    s32 var_v0;
    u32 temp_s1;
    u32 var_s0;

    var_s0 = D_8007F9A8.unkC;
    temp_s1 = D_8007F9A8.unk8;
loop_1:
    var_v0 = temp_s1 < var_s0;
loop_2:
    var_s0 -= 4;
    if (var_v0 != 0) {
        temp_v0 = (*var_s0)->unk4;
        if (temp_v0 != NULL) {
            temp_v0();
            var_v0 = temp_s1 < var_s0;
        } else {
            goto loop_1;
        }
        goto loop_2;
    }
}
