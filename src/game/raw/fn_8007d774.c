/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8007D774(void) {
    memset(&D_800E19C0, 0, 0xC);
}

void func_8007D7A0(void) {
    ? (*temp_s2)();

    temp_s2 = D_800E19C0.unk4;
    D_800E19C0.unk4 = NULL;
    SpuSetTransferCallback(D_800E19C0.unk8);
    D_800E19C0.unk8 = 0;
    D_800E19C0.unk0 = 0;
    if (temp_s2 != NULL) {
        temp_s2();
    }
}
