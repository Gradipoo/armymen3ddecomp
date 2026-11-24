/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8007562C(s32 arg0) {
    ? (*temp_s1)(s32);

    temp_s1 = D_800E1588.unk1C;
    D_800E1588.unk1C = NULL;
    func_8005BE28(0);
    D_800E1588.unk0 = (s32) (D_800E1588.unk0 | 2);
    if (temp_s1 != NULL) {
        temp_s1((arg0 & 0xFF) == 2);
    }
}
