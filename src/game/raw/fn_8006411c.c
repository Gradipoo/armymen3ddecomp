/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8006411C(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    ? sp18;
    s32 sp2C;
    s32 sp60;
    s32 sp64;
    s32 sp68;
    s32 temp_s0;
    s32 temp_v0;
    s32 temp_v0_2;
    s32 temp_v1;
    s32 var_fp;
    s32 var_s1;
    s32 var_s2;
    s32 var_s3;
    s32 var_s4;

    func_80075E10();
    var_fp = 3;
    func_8005BEF8();
    var_s4 = 0;
    func_8005C11C();
    func_8005BEF8();
loop_1:
    if (func_8007B3E4(&sp18, arg0, var_fp) != 0) {
        temp_v0 = func_80076B50(-1, sp38);
        var_s4 = temp_v0 == 0;
        temp_v0_2 = func_80076B50(-1, sp40);
        if (temp_v0_2 == 0) {
            var_s4 = 1;
        }
        if (var_s4 == 0) {
            var_s3 = 0;
            sp60 = func_80076480();
            sp64 = func_80076490();
            sp68 = func_800764A0();
            func_80076254();
            func_80075FDC(0x140, 0xF0, var_fp);
            func_800763E0(0);
            func_8007D40C(3);
            var_s1 = 0;
            func_80076164();
            func_80064D6C(1);
            func_80075D38(D_8009F820.unk68, D_8009F820.unk68);
            sp2C = arg3;
            func_8007D40C(3);
            var_s2 = func_8007D234(2);
            func_8007BBC8(&sp18, temp_v0, sp38, temp_v0_2, sp40);
loop_6:
            if (func_8007BFD8(&sp18) != 0) {
                temp_s0 = func_80076450(0);
                if (func_8007BCFC(&sp18, temp_s0, func_80076468(), var_s1) != 0) {
                    func_8007D40C(3);
                    func_80076164();
                    if (var_s3 == 0) {
                        var_s3 = 1;
                        func_80076234();
                    }
                }
                temp_v1 = var_s2;
                var_s2 = func_8007D234(2);
                var_s1 = var_s2 - temp_v1;
                if (var_s1 != 0) {
                    if (D_8007F9A8 != 0) {
                        M2C_BREAK(1);
                    }
                    func_80064D6C(var_s1);
                    if (((arg1 * 0x7C) + &D_800DD748)->unk6 & arg2) {
                        func_80064D6C(1);
                    } else {
                        goto loop_6;
                    }
                } else {
                    goto loop_6;
                }
            }
            func_80075D38(0, 0);
            func_8007BF38(&sp18);
            func_80076254();
            func_80075FDC(sp60, sp64, sp68);
            func_800763E0(0);
            func_8007D40C(3);
            func_80076164();
            func_80076234();
            func_8005BEF8();
            func_80075D38(D_8009F820.unk68, D_8009F820.unk68);
        }
        func_8007BF88(&sp18);
        if (temp_v0 != 0) {
            func_800770A4(temp_v0);
        }
        if (temp_v0_2 != 0) {
            func_800770A4(temp_v0_2);
        }
    }
    if (var_s4 != 0) {
        if (var_fp == 3) {
            var_fp = 2;
        } else {
            var_s4 = 0;
        }
        var_s4 = 0;
        if (var_s4 != 0) {
            goto loop_1;
        }
    }
}
