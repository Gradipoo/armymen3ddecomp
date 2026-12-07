/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80022F1C(void) {
    ? sp10;
    u8 sp78;
    u8 sp7C;
    u8 *sp80;
    s32 sp84;
    s32 sp88;
    u8 *sp8C;
    ? *var_s1;
    ? *var_s2_2;
    ? *var_s3;
    ? *var_s3_2;
    s32 *var_s1_2;
    s32 *var_s2_3;
    s32 temp_a3;
    s32 temp_s0_2;
    s32 temp_s0_3;
    s32 temp_s2;
    s32 temp_s3;
    s32 temp_v0;
    s32 temp_v0_2;
    s32 temp_v0_3;
    s32 temp_v0_4;
    s32 var_fp;
    s32 var_s0;
    s32 var_s0_2;
    s32 var_s0_3;
    s32 var_s0_4;
    s32 var_s0_5;
    s32 var_s4;
    s32 var_s4_2;
    s32 var_s5_2;
    s32 var_s6;
    s32 var_s6_2;
    s32 var_s6_3;
    s32 var_s6_4;
    u8 *temp_s0;
    u8 *temp_s1;
    u8 *temp_s1_2;
    u8 *temp_s1_3;
    u8 *var_s5;
    void *var_s2;

    memset(&D_8009F8C4, 0, 0x20);
    memset(&D_8009F8C4 + 0x20, 0, 0x20);
    memset(&D_8009F8C4 + 0x40, 0, 0x20);
    memset(&D_8009F8C4 + 0x60, 0, 0x100);
    memset(&D_8009F8C4 + 0x360, 0, 0x20);
    temp_s1 = &D_8009F8C4 + 0x380;
    memset(temp_s1, 0, 0x20);
    memset(&D_8009F8C4 + 0x3A4, 0, 0x28);
    memset(&D_8009F8C4 + 0x444, 0, 0x28);
    memset(&D_8009F8C4 + 0x46C, 0, 0x28);
    var_s6 = 0;
    temp_s0 = &D_8009F8C4 - 0xA4;
    var_s5 = temp_s0;
    var_fp = 0;
    var_s4 = 1;
    sp8C = temp_s1;
    temp_s0->unk93C = 0xC0B;
    temp_s0->unk940 = 0xEA6;
    temp_s0->unk7C = 0;
loop_1:
    if (var_s6 < 8) {
        sprintf(&sp10, &D_800BFA44, var_s4);
        temp_s0_2 = func_80063ED8(&sp10, NULL);
        sprintf(&sp10, &D_800BFA54, var_s4);
        temp_v0 = func_80063ED8(&sp10, NULL);
        if (temp_s0_2 != 0) {
            if (temp_v0 != 0) {
                temp_s0->unk7C = var_s4;
                var_s5->unkA4 = temp_s0_2;
                var_s5->unkC4 = temp_v0;
                sprintf(&sp10, &D_800BFA64, var_s4);
                func_80063ED8(&sp10, &(temp_s0 + 0xE4)[var_fp]);
                sprintf(&sp10, &D_800BFA7C, var_s4);
                func_80063ED8(&sp10, &(temp_s0 + 0x404)[var_fp]);
                sprintf(&sp10, &D_800BFA8C, var_s4);
                func_80063ED8(&sp10, sp8C);
                var_s0 = 0;
                temp_s3 = var_s6 << 5;
                sp80 = var_s5;
                var_s5->unk80 = 0;
loop_5:
                if (var_s0 < 8) {
                    temp_s2 = var_s0 + 1;
                    sprintf(&sp10, &D_800BFAA0, var_s4, temp_s2);
                    temp_v0_2 = func_80063ED8(&sp10, NULL);
                    if (temp_v0_2 != 0) {
                        temp_s0_3 = var_s0 * 4;
                        sp80->unk80 = temp_s2;
                        temp_s0[temp_s0_3 + temp_s3].unk104 = temp_v0_2;
                        sprintf(&sp10, &D_800BFABC, var_s4, temp_s2);
                        func_80063ED8(&sp10, temp_s3 + (temp_s0_3 + (temp_s0 + 0x204)));
                        sprintf(&sp10, &D_800BFADC, var_s4, temp_s2);
                        func_80063ED8(&sp10, temp_s3 + (temp_s0_3 + &D_8009FB24));
                        var_s0 = temp_s2;
                        goto loop_5;
                    }
                }
                var_s5 += 4;
                var_fp += 4;
                var_s4 += 1;
                var_s6 += 1;
                sp8C += 4;
                goto loop_1;
            }
        }
    }
    func_80063ED8(&D_800BFB00, &D_800A015C);
    func_80063ED8(&D_800BFB0C, &D_800A015C + 4);
    temp_s1_2 = &D_800A015C - 0x93C;
    temp_s1_2->unk5D8 = func_80063ED8(&D_800BFB18, NULL);
    func_80063ED8(&D_800BFB24, &D_800A015C - 0x360);
    temp_s1_2->unk5DC = (s32) (temp_s1_2->unk5DC - 1);
    func_80063ED8(&D_800BFB38, &D_800A015C - 0x35C);
    func_80063ED8(&D_800BFB48, &D_800A015C - 0x358);
    func_80063ED8(&D_800BFB5C, &D_800A015C - 0x354);
    func_80063ED8(&D_800BFB70, &D_800A015C - 0x350);
    memset(&D_800A015C - 0x4F4, 0, 0x28);
    temp_s1_2->unkA0 = 0;
    temp_v0_3 = func_80063ED8(&D_800BFB88, NULL);
    temp_s1_2->unk444 = temp_v0_3;
    if (temp_v0_3 != 0) {
        var_s6_2 = 0;
        var_s4_2 = 1;
        var_s5_2 = 0;
        sp84 = 0x10;
        sp88 = 0;
loop_12:
        if (var_s6_2 < 0xA) {
            sprintf(&sp10, &D_800BFB94, var_s4_2);
            temp_v0_4 = func_80063ED8(&sp10, NULL);
            if (temp_v0_4 != 0) {
                temp_s1_2->unkA0 = var_s4_2;
                temp_s1_2[var_s5_2].unk448 = temp_v0_4;
                sprintf(&sp10, &D_800BFBA8, var_s4_2);
                func_80063ED8(&sp10, &(temp_s1_2 + 0x470)[var_s5_2]);
                sprintf(&sp10, &D_800BFBC0, var_s4_2);
                func_80063ED8(&sp10, &(temp_s1_2 + 0x498)[var_s5_2]);
                sprintf(&sp10, &D_800BFBDC, var_s4_2);
                func_80063ED8(&sp10, &(temp_s1_2 + 0x4C0)[var_s5_2]);
                sprintf(&sp10, &D_800BFBF8, var_s4_2);
                func_80063ED8(&sp10, &(temp_s1_2 + 0x4E8)[var_s5_2]);
                sprintf(&sp10, &D_800BFC0C, var_s4_2);
                func_80063ED8(&sp10, var_s5_2 + &D_8009FD30);
                var_s0_2 = 0;
                var_s2 = &D_8009EAC8 + 0x30;
                var_s1 = &D_8009EAC8;
                do {
                    temp_a3 = var_s1->unk4;
                    var_s1 += 8;
                    var_s0_2 += 1;
                    sprintf(&sp10, &D_800BFC24, var_s6_2 + 1, temp_a3);
                    func_80063ED8(&sp10, sp88 + var_s2);
                    var_s2 += 4;
                } while (var_s0_2 < 3);
                sprintf(&sp10, &D_800BFC38, var_s4_2);
                func_80063ED8(&sp10, var_s5_2 + &D_8009FD58);
                sprintf(&sp10, &D_800BFC50, var_s4_2);
                func_80063ED8(&sp10, var_s5_2 + (&D_8009FD58 + 0x28));
                sprintf(&sp10, &D_800BFC68, var_s4_2);
                func_80063ED8(&sp10, var_s5_2 + (&D_8009FD58 + 0x50));
                sprintf(&sp10, &D_800BFC80, var_s4_2);
                func_80063ED8(&sp10, var_s5_2 + (&D_8009FD58 + 0x78));
                var_s3 = &D_8009EB70;
                var_s0_3 = 0;
                do {
                    var_s0_3 += 1;
                    sprintf(&sp10, &D_800BFC98, var_s4_2, var_s0_3);
                    temp_s1_3 = var_s3 + sp84;
                    func_80063ED8(&sp10, temp_s1_3);
                    sprintf(&sp10, &D_800BFCB0, var_s4_2, var_s0_3);
                    func_80063ED8(&sp10, temp_s1_3 + 4);
                    sprintf(&sp10, &D_800BFCC8, var_s4_2, var_s0_3);
                    func_80063ED8(&sp10, temp_s1_3 + 8);
                    sprintf(&sp10, &D_800BFCE0, var_s4_2, var_s0_3);
                    func_80063ED8(&sp10, temp_s1_3 + 0xC);
                    var_s3 += 0x270;
                } while (var_s0_3 < 2);
                var_s4_2 += 1;
                var_s5_2 += 4;
                sp84 += 0x10;
                var_s6_2 += 1;
                sp88 += 0xC;
                goto loop_12;
            }
        }
    }
    var_s6_3 = 0;
    var_s2_2 = &D_8009F554;
loop_20:
    var_s0_4 = 0;
    if (var_s6_3 < 0x18) {
        var_s1_2 = &D_8009F548;
loop_22:
        if (var_s0_4 < 3) {
            strcpy(&sp10, var_s2_2->unk0);
            strcat(&sp10, *var_s1_2);
            if (func_80063ED8(&sp10, &sp78) != 0) {
                *(var_s2_2->unk4 + var_s0_4) = sp78;
            }
            var_s1_2 += 4;
            var_s0_4 += 1;
            goto loop_22;
        }
        var_s2_2 += 8;
        var_s6_3 += 1;
        goto loop_20;
    }
    var_s6_4 = 0;
    var_s3_2 = &D_8009F614;
loop_28:
    var_s0_5 = 0;
    if (var_s6_4 < 0x3F) {
        var_s2_3 = &D_8009F548;
loop_30:
        if (var_s0_5 < 3) {
            strcpy(&sp10, var_s3_2->unk0);
            strcat(&sp10, *var_s2_3);
            if (func_80063ED8(&sp10, &sp7C) != 0) {
                *((var_s0_5 * 4) + var_s3_2->unk4) = (s32) sp7C;
            }
            var_s2_3 += 4;
            var_s0_5 += 1;
            goto loop_30;
        }
        var_s3_2 += 8;
        var_s6_4 += 1;
        goto loop_28;
    }
}
