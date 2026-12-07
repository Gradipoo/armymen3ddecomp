/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8007C384(void) {
    s32 temp_s0;
    s32 temp_s1;

    temp_s1 = (D_800B5C9C.unk1C + 7) & ~7;
    temp_s0 = temp_s1 + ((D_800B5C9C.unk20 + 7) & ~7);
    memset(&D_800E1920, 0, 0xC);
    D_800E1920.unk0 = temp_s1;
    D_800E1920.unk4 = temp_s1;
    D_800E1920.unk8 = temp_s0;
}
