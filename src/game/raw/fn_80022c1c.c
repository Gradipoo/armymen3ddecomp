/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80022C1C(? arg1) {
    s32 temp_a0;
    s32 temp_s1;
    s32 temp_v0;
    u32 temp_s0;

    func_8006ED3C();
    if ((D_8009F820.unk980 != 0) && ((func_8007C1A8() ^ 1) != 0) && (D_8009F820.unk97C == 0)) {
        temp_a0 = D_8009F820.unk990;
        temp_v0 = D_8009F820.unk98C;
        D_8009F820.unk9A0 = temp_v0;
        D_8009F820.unk98C = temp_a0;
        D_8009F820.unk990 = temp_v0;
        func_8007C03C(temp_a0, 0x900);
        func_8007C25C();
        func_800644A8();
        func_8007C2B8(func_8007630C(D_8009F820.unk98C + 0x23FC, func_8007C2A8(), 0));
        func_80076164();
        func_80029050(arg1, 1);
        func_80029864(D_8009F820.unk98C);
        if (D_800A01D0 != 0) {
            temp_s1 = func_8007C2A8();
            temp_s0 = (u32) (func_80076480() - 0xC8) >> 1;
            func_8007C2B8(func_8007393C(D_8009F820.unk98C, temp_s1, temp_s0, func_80076490() - 0x14, 0xC8, 0xA, D_800A01CC, D_800A01D0, 0, 0x3800, 0x6800));
        }
        func_8007C11C(D_8009F820.unk98C, 0x900);
    }
    if (D_8007F9A8 != 0) {
        M2C_BREAK(1);
    }
    func_8007A750(arg1);
    func_8006EEB8();
}
