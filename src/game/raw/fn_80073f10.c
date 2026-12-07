/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_80073F10(void) {
    if (!(D_800E1508.unk24 & 0x40)) {
        if ((D_800E1508.unk30 == D_800E1508.unk34) && (D_800E1508.unk38 != D_800E1508.unk3C)) {
            D_800E1508.unk30 = func_80073EEC(D_800E1508.unk30, 0x800);
            D_800E1508.unk38 = (s32) (D_800E1508.unk38 + 0x800);
        }
        return D_800E1508.unk28 + D_800E1508.unk34;
    }
    return D_800E1508.unk4C + D_800E1508.unk60;
}
