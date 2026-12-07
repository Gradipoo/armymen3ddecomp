/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80060AAC(void) {
    D_800B593C = 0;
    D_800DD2F8.unk0 = 0;
    D_800DD2F8.unk4 = 0x1000;
    D_800DD2F8.unk2 = 0;
    D_800DD2F8.unk6 = 0;
    D_800DD2F8.unk8 = 0;
    D_800DD2F8.unkA = -0x1000;
    D_800DD2F8.unkC = 0;
    D_800DD2F8.unkE = 0;
    D_800DD2F8.unk10 = 0;
    D_800DD2B8.unk4 = 0;
    D_800DD2B8.unkA = 0;
    D_800DD2B8.unk10 = 0;
    func_80060B58(0x1000);
    func_8007ABF8(&D_800DD2D8, 0x1000, 0xA00, 0x1000);
    D_800DD2D8.unk14 = 0;
    D_800DD2D8.unk18 = 0;
    func_80060B4C(0x1000);
}
