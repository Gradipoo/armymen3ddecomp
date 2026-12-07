/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80073FB0(s32 arg0) {
    s32 var_v0;

    if (!(D_800E1508.unk24 & 0x40)) {
        var_v0 = D_800E1508.unk3C + 0x800;
        if (D_800E1508.unk38 == D_800E1508.unk3C) {
            var_v0 = arg0 + 0x800;
            D_800E1508.unk30 = 0;
            D_800E1508.unk38 = arg0;
        }
        D_800E1508.unk3C = var_v0;
        D_800E1508.unk34 = func_80073EEC(D_800E1508.unk34, 0x800);
    }
}
