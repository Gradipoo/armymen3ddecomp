/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80076274(u8 arg0) {
    ? sp10;
    s8 sp13;
    u8 sp14;
    s8 sp15;
    s8 sp16;
    s8 sp17;
    s16 sp18;
    s16 sp1A;
    s16 sp1C;
    s16 sp1E;
    s16 temp_a1;

    DrawSync(0);
    sp13 = 3;
    sp17 = 2;
    sp14 = arg0;
    sp15 = (s8) (arg0 >> 8);
    sp16 = (s8) (arg0 >> 0x10);
    sp18 = D_800E15B0.unkC->unk4 + D_800E15B0.unk1C;
    temp_a1 = D_800E15B0.unkC->unk8 + D_800E15B0.unk24;
    sp1C = D_800E15B0.unk20 - D_800E15B0.unk1C;
    sp1E = D_800E15B0.unk28 - D_800E15B0.unk24;
    sp1A = temp_a1;
    DrawPrim(&sp10, temp_a1, D_800E15B0.unk24, D_800E15B0.unk1C);
}
