/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80065894(void) {
    u8 *temp_s2;
    u8 *temp_v0;

    temp_v0 = func_80063ED8(&D_800C3EB4, 0);
    if (temp_v0 != NULL) {
        D_800DDB30 = *temp_v0;
    } else {
        D_800DDB30 = 0x41;
    }
    D_800DDB34 = func_80063ED8(&D_800C3EC4, 0);
    D_800DDB3C = func_80063ED8(&D_800C3ED4, 0);
    temp_s2 = func_80063ED8(&D_800C3EE8, 0);
    strcpy(&D_800DDBE8, &D_800B59B4);
    strcat(&D_800DDBE8, temp_s2);
    D_800DDB38 = func_80063ED8(&D_800C3EF4, 0);
    func_8005B6DC((s8) D_800DDB30, D_800DDB34);
    D_800DDBF8 = 0;
    D_800DDB28 = 1;
    func_80062E0C(D_800DDB38, &D_800DDC08, 0xE00);
    func_8007F598(&D_800DDB48, &D_800DDC08 + 0x14, 0x20);
    func_8007F598(&D_800DDB68, &D_800DDC08 + 0x40, 0x80);
    func_8005B708(&D_800DDB48, &D_800DDB68, 0, 0, D_800DDB3C, 0x1D18);
    func_80059CA4(1);
    memset(&D_800DEA18, 0, 0x1D18);
    D_800DEA18.unk0 = (s32) D_8009F820.unk5C;
    D_800DEA18.unk4 = (s32) D_8009F820.unk60;
    D_800DEA18.unk8 = (u16) D_8009F820.unk64;
    D_800DEA18.unkA = (u16) D_8009F820.unk66;
    D_800DEA18.unkC = (u16) D_8009F820.unk68;
    D_800DEA18.unkE = (u8) D_8009F820.unk70;
    D_800DEA18.unkF = (u8) D_8009F820.unk77;
    D_800DEA18.unk10 = (s32) *func_80060A10(0, D_8009F820.unk64, D_8009F820.unk66, D_8009F820.unk68);
    D_800DEA18.unk14 = (s32) *func_80060A10(1);
    func_8007F598(&D_800DEA18 + 0x18, func_800609E4(0), 0x1C);
    func_8007F598(&D_800DEA18 + 0x34, func_800609E4(1), 0x1C);
    D_800DEA08 = 0;
    D_800DEA18.unk50 = (s32) D_8009F820.unk974;
    D_800DEA18.unk54 = (s32) D_8009F820.unk978;
    if (func_80065FB8(0, 1, D_8009F820.unk978) != 0) {
        func_800660C0(0);
        if (func_80065FB8(1, 0) != 0) {
            func_800660C0(1);
        }
    }
}
