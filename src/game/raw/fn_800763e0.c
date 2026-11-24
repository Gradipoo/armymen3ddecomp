/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_800763E0(s32 arg0) {
    u32 var_s0;

    var_s0 = 0;
    if (D_800E15B0 != 0) {
        do {
            var_s0 += 1;
            func_80076164();
            func_80076274(arg0);
        } while (var_s0 < (u32) D_800E15B0);
    }
}

void func_80076448(void) {

}
