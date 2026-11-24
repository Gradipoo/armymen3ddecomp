/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80064528(void) {
    u32 var_s0;

    D_800DD708.unk0 = 0;
    D_800DD708.unk4 = 0;
    D_800DD708.unk28 = 0;
    memset(&D_800DD748, 0, 0x3E0);
    var_s0 = 0;
    do {
        func_80065348(var_s0);
        var_s0 += 1;
    } while (var_s0 < 8U);
}
