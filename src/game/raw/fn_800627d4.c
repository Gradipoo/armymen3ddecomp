/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_800627D4(void *arg0, ? arg1, u32 arg2) {
    ? *var_a1;
    s32 temp_a1;
    s32 temp_s1;
    s32 temp_s2;
    s32 temp_s6;
    s32 temp_v0;
    s32 temp_v0_2;
    s32 temp_v1;
    s32 var_s5;
    u32 var_a3;

    D_800DD318 = arg0->unk10;
    temp_s6 = D_800A01CC;
    var_s5 = 0;
    if (D_800A019C != 0) {
        func_8007D190(3);
        func_80076234();
        D_800DD368 = 0;
        D_800DD318 = 0;
        if (arg2 >= 0x1400U) {
            var_a1 = &D_800C3E38;
            var_a3 = arg2 >> 0xA;
        } else {
            var_a1 = &D_800C3E44;
            var_a3 = arg2;
        }
        sprintf(&D_800DD328, var_a1, &D_800DD668, var_a3);
        func_80076164();
        temp_s1 = func_80076450();
        SetDefDrawEnv(&D_800DD378, temp_s1, func_80076468(), 0x200, 0xF0);
        func_80076164();
        PutDrawEnv(&D_800DD378);
        func_8007393C(0, 0, 0x10, 0x6A, 0x1E0, 0x18, 0x64, 0x64U, 0, 0xFFFFFF, 0x20);
        func_8007C4EC(0x20, 0x76, 0xFFFF, 0, 0, 0, &D_800DD328);
        func_8007393C(0, 0, 0x20, 0x6E, 0x1C0, 6, 0, 0x64U, 3, 0xFFFFFF, 0xFF);
    }
    D_800DD4BC = 0;
    if (func_8006326C(arg0, arg1, arg2, &D_800627C8) != 0) {
        if (D_800A019C != 0) {
loop_8:
            if (func_800635C0(arg0, 0) == 0) {
                func_8007D40C(3);
                if (!(D_800DD368 & 0x3F)) {
                    temp_v0 = func_80063580(arg0);
                    D_800DD318 = temp_v0;
                    func_8007393C(0, 0, 0x20, 0x6E, 0x1C0, 6, temp_v0, arg2, 3, 0xFFFFFF, 0xFF);
                }
                D_800DD368 += 1;
                goto loop_8;
            }
            func_8007D12C(3);
        } else {
            temp_s2 = func_8007D234(2);
loop_14:
            if (func_800635C0(arg0, 0) == 0) {
                temp_v0_2 = func_80063580(arg0);
                temp_a1 = D_800DD318;
                D_800DD31C = temp_v0_2;
                D_800DD318 = temp_v0_2;
                D_800A01CC += temp_v0_2 - temp_a1;
                if ((u32) (func_8007D234(2, temp_a1) - temp_s2) >= 0x2711U) {
                    var_s5 = 1;
                    func_80075198(0xD, arg0->unk8);
                } else {
                    goto loop_14;
                }
            }
            if (var_s5 == 0) {
                temp_v1 = arg0->unk10;
                D_800DD31C = temp_v1;
                D_800A01CC += temp_v1 - D_800DD318;
            } else {
                D_800A01CC = temp_s6;
            }
        }
    }
    return D_800DD4BC;
}
