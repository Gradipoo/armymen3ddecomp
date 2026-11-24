/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80063208(s32 arg0, s32 arg2, s32 arg3) {
    ? (*temp_t0)(void *, s32);
    s32 var_a2;
    void *temp_a0;
    void *temp_v1;

    var_a2 = arg2;
    temp_a0 = (arg0 * 4) + &D_800DD488;
    temp_v1 = temp_a0->unk140;
    temp_a0->unk140 = NULL;
    if (temp_v1 != NULL) {
        temp_t0 = temp_a0->unk190;
        temp_a0->unk190 = NULL;
        if (arg3 == 0) {
            var_a2 = 0;
        }
        temp_v1->unk10 = (s32) (temp_v1->unk10 + var_a2);
        if (temp_t0 != NULL) {
            temp_t0(temp_v1, var_a2);
        }
    }
}
