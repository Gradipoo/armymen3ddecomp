/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8007466C(void) {
    ? *var_s0;
    s32 temp_s1;
    s32 temp_v0;
    s32 temp_v1;
    s32 var_s2;
    s32 var_v0;
    s32 var_v1;
    u32 temp_a0;
    u32 temp_v1_2;

    func_8005BE3C(0);
    var_s0 = &D_800E1508;
    D_800E1508.unk10 = (s32) (D_800E1508.unk10 + 1);
    func_80073FB0(D_800E1508.unk6C);
    var_s2 = 0;
    if (!(D_800E1508.unk24 & 8)) {
        temp_s1 = ((u32) D_800E1508.unk24 >> 6) & 1;
        if (D_800E1508.unk4C != 0) {
            if (temp_s1 == 0) {
                func_8007F598(D_800E1508.unk4C, D_800E1508.unk70 + D_800E1508.unk54, D_800E1508.unk58);
                D_800E1508.unk4C = (s32) (D_800E1508.unk4C + D_800E1508.unk58);
            }
        }
        var_s0 = &D_800E1508;
        D_800E1508.unk54 = 0;
        temp_v1 = D_800E1508.unk60 + D_800E1508.unk58;
        D_800E1508.unk60 = temp_v1;
        if (temp_v1 < D_800E1508.unk50) {
            temp_v0 = D_800E1508.unk50 - temp_v1;
            D_800E1508.unk58 = temp_v0;
            var_s2 = 1;
            if (temp_v0 >= 0x801) {
                D_800E1508.unk58 = 0x800;
            }
        } else {
            D_800E1508.unk60 = (s32) D_800E1508.unk50;
            func_800741B8(2, D_800E1508.unk50);
            if (D_800E1508.unk24 & 4) {
                if (temp_s1 == 0) {
                    var_v1 = D_800E1508.unk30;
                    var_v0 = D_800E1508.unk34;
                    var_s2 = 0;
                    goto block_15;
                }
                goto block_12;
            }
block_12:
            if (!(D_800E1508.unk24 & 0x80)) {
                D_800E1508.unk24 = (u32) (D_800E1508.unk24 & ~0x40);
            } else {
                goto block_19;
            }
        }
    } else {
        var_v1 = D_800E1508.unk30;
        var_v0 = D_800E1508.unk34;
block_15:
        if ((var_v1 != var_v0) || (temp_v1_2 = var_s0->unk38, (temp_v1_2 == var_s0->unk3C)) || (temp_a0 = var_s0->unk68, ((temp_a0 < temp_v1_2) != 0)) || (temp_a0 >= (u32) (temp_v1_2 + 0x800))) {
block_19:
            var_s2 = 1;
        }
    }
    if (D_800E1508.unk24 & 0x10) {
        if (var_s2 != 0) {
            if (!(D_800E1508.unk24 & 0x100)) {
                D_800E1508.unk6C = (s32) (D_800E1508.unk6C + 0x800);
            }
            D_800E1508.unk24 = (u32) (D_800E1508.unk24 & ~0x100);
            if ((D_800E1508.unk24 & 4) && !(D_800E1508.unk24 & 0x40)) {
                D_800E1508.unk24 = (u32) (D_800E1508.unk24 | 8);
            }
        } else {
            if (D_800E1508.unk24 & 8) {
                D_800E1508.unk1C = (s32) (D_800E1508.unk1C + 1);
                D_800E1508.unk24 = (u32) (D_800E1508.unk24 & ~8);
            }
            if (((D_800E1508.unk24 & 6) == 6) && !(D_800E1508.unk24 & 0x48)) {
                func_8007424C(2);
            }
        }
    }
}
