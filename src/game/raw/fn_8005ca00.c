/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void *func_8005CA00(void *arg0) {
    void *var_v0;

    var_v0 = arg0;
    if (toupper(arg0->unk0) == 0x43) {
        var_v0 = arg0;
        if (toupper(arg0->unk1) == 0x44) {
            var_v0 = arg0;
            if (arg0->unk2 == 0x3A) {
                var_v0 = arg0 + 3;
            }
        }
    }
    return var_v0;
}
