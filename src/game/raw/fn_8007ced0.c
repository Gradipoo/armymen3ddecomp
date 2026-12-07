/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8007CED0(s32 arg0) {
    u16 temp_a1;
    void *temp_a0;

    temp_a0 = (arg0 * 0x14) + &D_800E1940;
    temp_a1 = ((arg0 * 0xC) + &D_800E1940)->unk5A;
    temp_a0->unk4 = (s32) (temp_a0->unk4 + temp_a1);
    if ((temp_a0->unk0 == 0) && (temp_a0->unk10 != 0) && (temp_a0->unkC != 0)) {
        func_8007CBBC(arg0, temp_a1);
    }
    func_8007CD64(arg0);
}

s32 func_8007CF60(void) {
    func_8007CED0(0);
    return 0;
}

s32 func_8007CF80(void) {
    func_8007CED0(1);
    return 0;
}
