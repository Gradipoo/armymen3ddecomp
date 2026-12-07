/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80076164(void) {
    void *temp_s0;
    void *temp_s0_2;
    void *temp_v0;
    void *temp_v1;

    temp_v1 = D_800E15B0.unkC;
    D_800E15B0.unk8 = temp_v1;
    temp_v0 = temp_v1->unk0;
    D_800E15B0.unkC = temp_v0;
    if (temp_v0 == NULL) {
        D_800E15B0.unkC = (void *) D_800E15B0.unk4;
    }
    temp_s0 = &D_800E15B0 + 0x2C;
    SetDefDispEnv(temp_s0, temp_v1->unk4, temp_v1->unk8, D_800E15B0.unk10, D_800E15B0.unk14);
    D_800E15B0.unk3D = (s8) (D_800E15B0.unk18 == 3);
    PutDispEnv(temp_s0);
    temp_s0_2 = &D_800E15B0 + 0x40;
    SetDefDrawEnv(temp_s0_2, D_800E15B0.unkC->unk4 + D_800E15B0.unk1C, D_800E15B0.unkC->unk8 + D_800E15B0.unk24, D_800E15B0.unk20 - D_800E15B0.unk1C, D_800E15B0.unk28 - D_800E15B0.unk24);
    PutDrawEnv(temp_s0_2);
}
