/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8007CC18(void) {
    s32 var_s0;

    var_s0 = 0;
    if (D_800E1940.unk28 == 0) {
        var_s0 = 0x14;
        if (D_8007F9AC != 0x32) {
            var_s0 = 0x11;
            if (D_800E1940.unk68 >= 2) {
                var_s0 = 0x10;
                D_800E1940.unk68 = 0;
            } else {
                D_800E1940.unk68 = (s32) (D_800E1940.unk68 + 1);
            }
        }
        D_800E1940.unk2C = (s32) (D_800E1940.unk2C + var_s0);
    }
    if (D_800E1940.unk3C == 0) {
        D_800E1940.unk40 = (s32) (D_800E1940.unk40 + 1);
    }
    if ((D_800E1940.unk28 == 0) && (D_800E1940.unk38 != 0)) {
        if (D_800E1940.unk34 != 0) {
            func_8007CBBC(2, var_s0);
        }
    }
    if ((D_800E1940.unk3C == 0) && (D_800E1940.unk4C != 0)) {
        if (D_800E1940.unk48 != 0) {
            func_8007CBBC(3, 1);
        }
    }
    if (D_800E1940.unk6C != NULL) {
        D_800E1940.unk6C(D_800E1940.unk40, var_s0);
    }
}
