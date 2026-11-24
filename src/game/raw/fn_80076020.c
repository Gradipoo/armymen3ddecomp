/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80076020(u32 arg0, u32 arg1, u32 arg2, u32 arg3) {
    if (arg0 < arg1) {
        D_800E15B0.unk1C = arg0;
        D_800E15B0.unk20 = arg1;
    } else {
        D_800E15B0.unk1C = arg1;
        D_800E15B0.unk20 = arg0;
    }
    if (arg2 < arg3) {
        D_800E15B0.unk24 = arg2;
        D_800E15B0.unk28 = arg3;
    } else {
        D_800E15B0.unk24 = arg3;
        D_800E15B0.unk28 = arg2;
    }
    if ((u32) D_800E15B0.unk10 < (u32) D_800E15B0.unk1C) {
        D_800E15B0.unk1C = (u32) D_800E15B0.unk10;
    }
    if ((u32) D_800E15B0.unk10 < (u32) D_800E15B0.unk20) {
        D_800E15B0.unk20 = (u32) D_800E15B0.unk10;
    }
    if ((u32) D_800E15B0.unk14 < (u32) D_800E15B0.unk24) {
        D_800E15B0.unk24 = (u32) D_800E15B0.unk14;
    }
    if ((u32) D_800E15B0.unk14 < (u32) D_800E15B0.unk28) {
        D_800E15B0.unk28 = (u32) D_800E15B0.unk14;
    }
}
