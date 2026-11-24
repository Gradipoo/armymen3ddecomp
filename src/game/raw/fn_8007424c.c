/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8007424C(s32 arg0) {
    func_8005BE28(0);
    func_8005BE50(0);
    func_8005BE3C(0);
    D_800E1508.unk24 = (s32) (D_800E1508.unk24 & ~0x18);
    func_8005BE9C();
    if (!(D_800E1508.unk24 & 4)) {
        func_800741B8(arg0 & 0xFF);
    }
}
