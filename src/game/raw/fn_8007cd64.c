/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8007CD64(s32 arg0) {
    s32 temp_a1;
    s32 temp_a1_2;
    s32 temp_s1;
    u32 var_s0;
    u32 var_v1;
    void *temp_s0;
    void *temp_s2;
    void *temp_v1;
    void *temp_v1_2;

    temp_s0 = (arg0 * 0xC) + &D_800E1940;
    temp_v1 = (arg0 * 0x14) + &D_800E1940;
    temp_s1 = temp_s0->unk50;
    if ((temp_v1->unk0 != 0) || ((temp_v1->unk10 == 0) && (temp_s0->unk58 == 0))) {
        if (temp_s0->unk5A != 0) {
            StopRCnt(temp_s1);
            temp_s0->unk5A = 0U;
        }
        SetRCnt(temp_s1, 0xFFFF, 0x1000);
        ResetRCnt(temp_s1);
        return;
    }
    temp_v1_2 = (arg0 * 0x14) + &D_800E1940;
    var_s0 = 0xFFFF;
    if (temp_v1_2->unk10 != 0) {
        temp_a1 = temp_v1_2->unkC;
        if ((temp_a1 != 0) && ((var_v1 = temp_a1 - temp_v1_2->unk8, ((var_v1 > 0xFFFFU) == 0)) || (var_v1 = var_v1 >> 1, ((var_v1 > 0xFFFFU) == 0)))) {
            var_s0 = var_v1;
        }
    }
    temp_s2 = (arg0 * 0xC) + &D_800E1940;
    temp_a1_2 = var_s0 & 0xFFFF;
    if (temp_s2->unk5A != temp_a1_2) {
        SetRCnt(temp_s1, temp_a1_2, 0x1000);
        ResetRCnt(temp_s1);
        StartRCnt(temp_s1);
        temp_s2->unk5A = (u16) var_s0;
    }
}
