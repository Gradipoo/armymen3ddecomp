/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80059BC8(void) {
    s32 var_v0;
    void *var_s0;

    memset(&D_800D8458, 0, 0x55C);
    var_v0 = 7;
    var_s0 = &D_800D8458 + 0x1C;
    do {
        var_s0->unk8 = 0xFFFF0000;
        var_v0 -= 1;
        var_s0 -= 4;
    } while (var_v0 >= 0);
    D_800D8458.unk4 = (s32) (D_800D8458.unk4 | 0x10);
}
