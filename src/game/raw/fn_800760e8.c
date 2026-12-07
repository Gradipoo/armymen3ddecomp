/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_800760E8(? *arg0) {
    ? *var_v1;

    if (D_800E15B0.unk4 != NULL) {
        var_v1 = D_800E15B0.unk4;
        if (*var_v1 != NULL) {
            do {
                var_v1 = *var_v1;
            } while (*var_v1 != NULL);
        }
        *var_v1 = arg0;
    } else {
        D_800E15B0.unk4 = arg0;
        D_800E15B0.unkC = arg0;
        D_800E15B0.unk8 = 0;
    }
    *arg0 = NULL;
    D_800E15B0.unk0 = (s32) (D_800E15B0.unk0 + 1);
}

void func_8007615C(void) {

}
