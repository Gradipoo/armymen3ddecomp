/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_80062304(void) {
    s32 sp10;
    s32 sp14;
    s32 var_s0;

    var_s0 = 0;
    func_80061F80(&sp10, &sp14, 0);
    if (sp10 != -1) {
        var_s0 = ((sp10 * 4) + &D_800DD488)->unkC(2, sp14);
    }
    return var_s0;
}
