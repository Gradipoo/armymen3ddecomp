/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80065348(s32 arg0) {
    void *temp_v0;

    temp_v0 = (arg0 * 0x7C) + &D_800DD748;
    temp_v0->unkC = 0;
    temp_v0->unkD = 0;
    temp_v0->unkE = -0x80;
    temp_v0->unkF = -0x80;
    temp_v0->unk10 = 0x7F;
    temp_v0->unk11 = 0x7F;
    temp_v0->unk12 = 0;
    temp_v0->unk15 = 0;
    temp_v0->unk16 = 0;
    temp_v0->unk17 = -0x80;
    temp_v0->unk18 = -0x80;
    temp_v0->unk19 = 0x7F;
    temp_v0->unk1A = 0x7F;
    temp_v0->unk1B = 0;
}
