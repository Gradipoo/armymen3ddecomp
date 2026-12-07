/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80078020(s32 arg2) {
    ? (*temp_v0)(void *, ?, void *);
    ? var_t0;
    void *temp_a3;

    temp_a3 = D_800E1780.unk4;
    D_800E1780.unk4 = NULL;
    var_t0 = 0;
    if ((arg2 == 0x20) && (temp_a3->unk1C == 1) && (temp_a3->unk34 == 0x56414270)) {
        var_t0 = 1;
        temp_a3->unk8 = 0x800;
        temp_a3->unkC = (s32) ((temp_a3->unk46 << 9) + 0xA20);
        temp_a3->unk0 = (s32) ((temp_a3->unk46 * 4) + ((temp_a3->unk48 * 0x24) + 0xC));
        temp_a3->unk4 = (s32) (temp_a3->unk40 - temp_a3->unkC);
    } else {
        temp_a3->unkC = 0;
        temp_a3->unk0 = 0;
        temp_a3->unk4 = 0;
    }
    temp_v0 = temp_a3->unk18;
    temp_a3->unk1C = 0;
    if (temp_v0 != NULL) {
        temp_a3->unk18 = NULL;
        temp_v0(temp_a3, var_t0, temp_a3);
    }
}

s32 func_800780EC(void *arg0, u8 *arg2, s32 arg3) {
    s32 var_s4;
    u8 *(**temp_s1)(?, u8 *, u8 *);
    u8 *temp_v0;

    var_s4 = 0;
    if (D_800E1780 != NULL) {
        temp_s1 = &D_800E1780 + 0x18;
        strcpy((u8 *) temp_s1);
        temp_v0 = D_800E1780(0xF, (u8 *) temp_s1);
        if (*temp_v0 == 0) {
            strcpy(temp_v0, &D_800C5428);
        }
        arg0->unk58 = arg2;
        arg0->unk18 = arg3;
        if (D_800E1780(0, arg2, (u8 *) temp_s1) != NULL) {
            var_s4 = func_800781D0(arg0, arg2, arg3);
        }
    }
    return var_s4;
}
