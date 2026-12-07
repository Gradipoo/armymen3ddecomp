/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_800251F8(void) {
    ? *temp_s2;
    ? *var_a0;
    s32 *temp_v0_10;
    s32 temp_v0;
    s32 temp_v0_11;
    s32 temp_v0_12;
    s32 temp_v0_13;
    s32 temp_v0_14;
    s32 temp_v0_15;
    s32 temp_v0_16;
    s32 temp_v0_2;
    s32 temp_v0_3;
    s32 temp_v0_4;
    s32 temp_v0_5;
    s32 temp_v0_7;
    s32 temp_v0_8;
    s32 temp_v0_9;
    s32 temp_v1;
    s32 var_a0_2;
    s32 var_a2;
    s32 var_a3;
    s32 var_s0;
    u32 temp_v1_2;
    u32 temp_v1_3;
    void *temp_a2;
    void *temp_v0_6;

    func_8007FAF0();
    if (D_8007F9A8.unk0 != 0) {
        D_8007F9A8.unk28 = (s32) (D_8007F9A8.unk28 + 0x1400);
    }
    memset(&D_8009F820, 0, 0x9A4);
    D_800B5C9C.unk8 = 2;
    D_800B5C9C.unk18 = 0x1000;
    D_800B5C9C.unk38 = 0x1000;
    D_800B5C9C.unk4 = 0;
    D_800B5C9C.unk3C = 0x1E;
    D_800B5C9C.unk40 = 0x1400;
    D_800B5C9C.unk20 = 0x7EFF0;
    D_8009F820.unk30 = (s32) D_8007F9A8.unk0;
    func_8007A628(D_8007F9A8.unk0, 0x7EFF0);
    func_8007C334(0xDEADBEEF);
    D_8009F820.unk64 = 0x5FFF;
    D_8009F820.unk66 = 0x7FFF;
    D_8009F820.unk68 = 0x7FFF;
    D_8009F820.unk96C = 1;
    D_8009F820.unk5C = 1;
    D_8009F820.unk60 = 1;
    D_8009F820.unk0 = 3;
    D_8009F820.unk34 = -1;
    D_8009F820.unk38 = -1;
    D_8009F820.unk6E = 0x7F;
    D_8009F820.unk6F = 0x7F;
    D_8009F820.unk75 = 0x7F;
    D_8009F820.unk76 = 0x7F;
    D_8009F820.unk98C = &D_800C8518;
    D_8009F820.unk990 = &D_800CA918;
    D_8009F820.unk994 = &D_800CCD18;
    D_8009F820.unk40 = 0;
    D_8009F820.unk6C = -0x80;
    D_8009F820.unk6D = -0x80;
    D_8009F820.unk70 = 1U;
    D_8009F820.unk73 = -0x80;
    D_8009F820.unk74 = -0x80;
    D_8009F820.unk77 = 1U;
    D_8009F820.unk1C = 0;
    D_8009F820.unk20 = 1;
    D_8009F820.unk998 = &D_800CF118;
    func_80076254(1);
    func_80075FDC(0x200, 0xF0, 2);
    func_800760E8(&D_8009F510);
    func_800760E8(&D_8009F510 + 0xC);
    func_800763E0(0);
    func_80076234();
    func_8007C03C(D_8009F820.unk98C, 0x900);
    func_8007C03C(D_8009F820.unk990, 0x900);
    func_8007C03C(D_8009F820.unk994, 0x900);
    func_8007C03C(D_8009F820.unk998, 0x900);
    func_8007C03C(D_8009F528, 1);
    func_8007C03C(D_8009F52C, 1);
    func_8007E130(0x100, 0x78);
    func_8007E150(0x200);
    func_8007E17C(1, 0x8000);
    func_8007E1C8(0x100);
    func_8007E118(&D_800D1598);
    if (D_8007F9A8.unk0 != 0) {
        func_8007D52C(&D_800C8500);
        func_8007D52C(&D_800C8508);
        func_8007D52C(&D_800A01D4);
        func_8007D52C(&D_800A01DC);
        func_8007D52C(&D_800A01E4);
        func_8007D52C(&D_800A01EC);
    }
    func_80060AAC();
    D_8009F820.unk980 = 0;
    func_8007D3F8(&D_80022C1C);
    func_80064588();
    if (D_8007F9A8.unk0 != 0) {
        func_800621DC(D_800779F4);
        func_80077F68(&D_800BFE60);
        if (func_80063668(&D_800BFE7C) == 0) {
            func_80077F68(&D_800BFD80);
            D_8009F538 = 0x100;
        }
    }
    func_800621DC(func_80075198);
    func_800636B8(&D_800BFE8C);
    D_8009F820.unk97C = 0;
    func_800621DC(D_8005B3D4);
    if (D_8009F820.unk97C == 0) {
        func_80077FDC(&D_800638B8);
    }
    func_8007D12C(3);
    func_8007D12C(2);
    if (func_8001D590(&D_8009F444, D_8007F9A8.unk28, func_80063668(&D_8009F444)) != 0) {
        D_800C84F8.unk0 = func_80076450();
        D_800C84F8.unk2 = func_80076468();
        D_800C84F8.unk4 = func_80076480();
        D_800C84F8.unk6 = func_80076490();
        LoadImage(&D_800C84F8, D_8007F9A8.unk28 + 0x14);
        func_8007D40C(3);
        func_80076164();
        func_80076234();
        D_8009F458 = func_8007D234(2);
    }
    D_8009EAF0 = 0;
    func_80023848();
    D_8009F820.unk5C = (s32) D_8009F820.unk96C;
    func_80045374();
    func_80065894();
    func_80023930();
    func_800767D8(&D_800A01FC, D_8007F9A8.unk28, D_8007F9A8.unk2C, 0);
    if (D_8007F9A8.unk0 == 0) {
        do {

        } while ((u32) (func_8007D234(2) - D_8009F458) < 0xBB8U);
    }
    func_8006411C(&D_800BFE94, 0, 0, 0x1E);
    func_8006411C(&D_800BFEA4, 0, 0x4008, 0xF);
    func_800287C0();
    func_80028DD0(&D_800B3E88, NULL);
    func_80023B64();
    temp_s2 = &D_8009F820 + 0xC;
loop_15:
    D_800B5C9C.unk4 = 0x32000;
    D_800B5C9C.unk0 = func_80076BA0(&D_800A01FC, 0x32000);
    func_8007C1E8();
    func_8007C25C();
    func_80076020(0, 0x200, 0, 0xF0);
    func_8007E130(0x100, 0x78);
    func_8007C03C(D_8009F820.unk98C, 0x900);
    func_8007C03C(D_8009F820.unk990, 0x900);
    func_8007C03C(D_8009F820.unk994, 0x900);
    func_8007C03C(D_8009F820.unk998, 0x900);
    D_800A01D0 = 0;
    D_800A01CC = 0;
    D_8009F820.unk980 = 1;
    if (D_8009F544 != 0) {
        func_80023A1C();
    }
    func_8007FB5C();
    D_8009F820.unk48 = 0;
    temp_v0 = func_8007D234(2);
    D_8009F820.unk4C = temp_v0;
    D_8009F820.unk50 = temp_v0;
    D_800A01C8 = 0;
    D_8009F820.unk54 = 0U;
    if (D_8009F820.unk40 != 2) {
        var_s0 = 0;
        if ((D_8007F9A8.unk0 != 0) && (D_8009F544 != 0) && (func_80063ED8(&D_800BFEB8, &D_8009F820 + 4) != 0)) {
            var_s0 = func_80063ED8(&D_800BFEC4, &D_8009F820 + 8) != 0;
        }
        if (var_s0 == 0) {
            func_8002884C(0);
            func_8005D374(D_8009F544);
        }
    }
    func_8007C334(0xDEADBEEF);
    temp_v0_2 = func_8007D234(2);
    D_8009F820.unk4C = temp_v0_2;
    D_8009F820.unk50 = temp_v0_2;
    D_8009F820.unk54 = 0U;
    if (D_8009F820.unk0 == 1) {
        do {
            D_8009F820.unk4 = (s32) D_8009F820.unk5F0;
            temp_v0_3 = D_8009F820.unk5F0 + 1;
            D_8009F820.unk5F0 = temp_v0_3;
            D_8009F820.unk8 = (s32) D_8009F820.unk5F4;
            if (temp_v0_3 >= D_8009F820.unk7C) {
                temp_v0_4 = D_8009F820.unk5F4 + 1;
                D_8009F820.unk5F4 = temp_v0_4;
                D_8009F820.unk5F0 = 0;
                if (temp_v0_4 >= 8) {
                    D_8009F820.unk5F4 = 0;
                }
            }
            sprintf(temp_s2, &D_800BFDCC, ((D_8009F820.unk4 * 4) + &D_8009F820)->unkC4, D_8009F820.unk8 + 1);
        } while (func_80063668(temp_s2) == 0);
        temp_v1 = D_8009F820.unk5C;
        D_8009F820.unk5C = 1;
        D_800D259C = temp_v1;
    }
    if ((u32) D_8009F820.unk54 < 0x4B0U) {
        do {
            D_8009F820.unk50 = (s32) D_8009F820.unk4C;
            temp_v0_5 = func_8007D234(2);
            D_8009F820.unk4C = temp_v0_5;
            temp_v1_2 = D_8009F820.unk54 + (temp_v0_5 - D_8009F820.unk50);
            D_8009F820.unk54 = temp_v1_2;
        } while (temp_v1_2 < 0x4B0U);
    }
    func_8007D40C(3);
    D_8009F820.unk980 = 0;
    func_8007C17C();
    func_8007C03C(D_8009F820.unk98C, 0x900);
    func_8007C03C(D_8009F820.unk990, 0x900);
    func_8007C03C(D_8009F820.unk994, 0x900);
    func_8007C03C(D_8009F820.unk998, 0x900);
    func_800770A4(D_800B5C9C.unk0);
    D_800B5C9C.unk4 = 0x11800;
    D_800B5C9C.unk0 = func_80076BA0(&D_800A01FC, 0x11800);
    func_8007C1E8();
    func_8007C25C();
    D_800A0200 = 0;
    D_8009F820.unk980 = 1;
    D_800A0204 = 0;
    func_80023848();
    if (D_8009F820.unk0 == 2) {
        var_a0 = &D_8009F820 + 0xC;
        var_a2 = D_8009F820.unk5D8;
        var_a3 = D_8009F820.unk5DC + 1;
        D_8009F820.unk8 = (s32) D_8009F820.unk5DC;
        D_8009F820.unk24 = (s32) D_8009F820.unk5E0;
        D_8009F820.unk28 = (s32) D_8009F820.unk5E4;
        D_8009F820.unk18 = (s32) D_8009F820.unk5E8;
    } else {
        var_a0 = &D_8009F820 + 0xC;
        if (D_8009F820.unk0 == 4) {
            var_a2 = D_8009F820.unk444;
            temp_v0_6 = (D_8009F820.unk8 * 4) + &D_8009F820;
            D_8009F820.unk24 = (s32) temp_v0_6->unk4E8;
            D_8009F820.unk28 = (s32) temp_v0_6->unk510;
            var_a3 = D_8009F820.unk8 + 1;
            D_8009F820.unk18 = (s32) temp_v0_6->unk470;
        } else {
            temp_a2 = (D_8009F820.unk4 * 4) + &D_8009F820;
            D_8009F820.unk24 = (s32) temp_a2->unk404;
            D_8009F820.unk28 = (s32) temp_a2->unk424;
            D_8009F820.unk18 = (s32) ((D_8009F820.unk8 * 4) + (D_8009F820.unk4 << 5) + &D_8009F820)->unk204;
            var_a2 = temp_a2->unkC4;
            var_a3 = D_8009F820.unk8 + 1;
        }
    }
    sprintf(var_a0, &D_800BFECC, var_a2, var_a3);
    if (D_8009F820.unk0 != 1) {
        if (D_8009F820.unk948 == 1) {
            D_8009F820.unk0 = 3;
        }
        if (D_8009F820.unk948 == 2) {
            D_8009F820.unk0 = 4;
        }
    }
    if (D_8009F820.unk0 == 3) {
        if ((D_8009F820.unk4 == D_8009F820.unk34) && (D_8009F820.unk8 == D_8009F820.unk38)) {
            D_8009F820.unk3C = (s32) (D_8009F820.unk3C + 1);
        } else {
            D_8009F820.unk3C = 0;
            D_8009F820.unk34 = (s32) D_8009F820.unk4;
            D_8009F820.unk38 = (s32) D_8009F820.unk8;
        }
    } else {
        D_8009F820.unk3C = 0;
    }
    D_800A01CC = 0;
    func_80063780(temp_s2, &D_800BFED8);
    D_800A01D0 = func_80063668(temp_s2);
    func_80063780(temp_s2, &D_800BFEE0);
    D_800A01D0 += func_80063668(temp_s2);
    func_80063780(temp_s2, &D_800BFEE8);
    D_800A01D0 += func_80063668(temp_s2);
    func_80063780(temp_s2, &D_800BFEF0);
    D_800A01D0 += func_80063668(temp_s2);
    func_80063780(temp_s2, &D_800BFEF8);
    D_800A01D0 += func_80063668(temp_s2);
    func_80063780(temp_s2, &D_800BFEFC);
    D_800A01D0 += func_80063668(temp_s2);
    func_80063780(temp_s2, &D_800BFF04);
    D_800A01D0 += func_80063668(temp_s2);
    func_80063780(temp_s2, &D_800BFF0C);
    temp_v0_7 = func_80063668(temp_s2);
    D_800A01F8 = -1;
    D_800A01F4 = 0;
    D_800A01D0 += temp_v0_7;
    if (temp_s2->unk-C != 2) {
        func_80063780(temp_s2, &D_800BFF14);
        D_800A01D0 += func_80063668(temp_s2);
    } else {
        func_80063780(temp_s2, &D_800BFF1C);
        temp_v0_8 = strlen(temp_s2);
        D_800C84E8 = temp_v0_8;
        (temp_v0_8 + &D_8009F820)->unkD = 0;
        D_800A01F4 = 0;
loop_51:
        if ((u32) D_800A01F4 < 0xAU) {
            (D_800C84E8 + &D_8009F820)->unkC = (s8) ((u8) D_800A01F4 + 0x30);
            temp_v0_9 = func_80063668(&D_8009F820 + 0xC);
            D_800C84EC = temp_v0_9;
            if (temp_v0_9 != 0) {
                D_800A01D0 += temp_v0_9;
                D_800A01F4 += 1;
                goto loop_51;
            }
        }
    }
    func_80063780(temp_s2, &D_800BFF20);
    D_800A01D0 += func_80063668(temp_s2);
    if (temp_s2->unk-C == 1) {
        func_80063780(temp_s2, &D_800BFF28);
        D_800A01D0 += func_80063668(temp_s2);
    }
    if (D_8009F820.unk944 != 0) {
        D_8009F538 = D_8009F820.unk944;
    }
    D_8009F820.unk78 = (s32) (D_8009F820.unk94C != 0);
    if (temp_s2->unk-C == 2) {
        D_8009F820.unk78 = 1;
    }
    func_8002B31C();
    func_8003B568();
    func_8004EDF8();
    func_80022810();
    func_800124CC();
    func_8004B8A4();
    func_8004BF90();
    func_80026AE4();
    func_80026B4C();
    func_8004BEA0();
    func_8001B2B8(0);
    func_8004A640();
    func_80010E00();
    func_8004646C();
    D_800A01C4 = func_8004F9C0(&D_800BFF30);
    D_8009F508 = func_8004EE3C(func_8001B238(0x38));
    func_80057DE4();
    func_8004FB88();
    func_8003C534();
    func_80032204();
    func_8007F040(&D_800B5AE0);
    func_8001299C();
    func_80056218();
    func_8004C124();
    func_80032394();
    func_80032868();
    func_8003B7F0();
    func_8004C95C();
    func_8004B334();
    func_8002A218();
    func_80045590(1);
    func_80045AD4(0, D_800A8408->unk1C);
    if (temp_s2->unk-C == 4) {
        func_80045AD4(1, D_800A840C->unk1C);
    }
    if (D_8009F820.unk950 != 0) {
        func_800429D0(D_800A8408->unk1C, 4, D_8009F820.unk950, 0);
    }
    if (D_8009F820.unk954 != 0) {
        func_800429D0(D_800A8408->unk1C, 5, D_8009F820.unk954, 0);
    }
    if (D_8009F820.unk958 != 0) {
        func_800429D0(D_800A8408->unk1C, 2, D_8009F820.unk958, 0);
    }
    if (D_8009F820.unk95C != 0) {
        func_800429D0(D_800A8408->unk1C, 3, D_8009F820.unk95C, 0);
    }
    if (D_8009F820.unk960 != 0) {
        func_800429D0(D_800A8408->unk1C, 8, D_8009F820.unk960, 0);
    }
    if (temp_s2->unk-C == 4) {
        if (D_8009F820.unk950 != 0) {
            func_800429D0(D_800A840C->unk1C, 4, D_8009F820.unk950, 0);
        }
        if (D_8009F820.unk954 != 0) {
            func_800429D0(D_800A840C->unk1C, 5, D_8009F820.unk954, 0);
        }
        if (D_8009F820.unk958 != 0) {
            func_800429D0(D_800A840C->unk1C, 2, D_8009F820.unk958, 0);
        }
        if (D_8009F820.unk95C != 0) {
            func_800429D0(D_800A840C->unk1C, 3, D_8009F820.unk95C, 0);
        }
        if (D_8009F820.unk960 != 0) {
            func_800429D0(D_800A840C->unk1C, 8, D_8009F820.unk960, 0);
        }
    }
    func_80028DD0(NULL, NULL);
    D_8009F820.unk980 = 0;
    func_8007C17C();
    func_8007D40C(3);
    func_800652B4(0, 0xFFF9, 0, 0);
    func_800652B4(1, 0xFFF9, 0, 0);
    func_800653A4(0, 0, D_8009F820.unk6A, D_8009F820.unk6B, (s32) D_8009F820.unk6C, (s32) D_8009F820.unk6D, (s32) D_8009F820.unk6E, (s32) D_8009F820.unk6F, 0x19);
    func_800653A4(1, 0, D_8009F820.unk71, D_8009F820.unk72, (s32) D_8009F820.unk73, (s32) D_8009F820.unk74, (s32) D_8009F820.unk75, (s32) D_8009F820.unk76, 0x19);
    func_80064D6C(1);
    func_8007EFA8(0, D_8009F820.unk70 != 0);
    func_8007EFA8(1, D_8009F820.unk77 != 0);
    D_8009F540 = 0;
    D_800D2598 = D_8007F9A8.unk0;
    if (D_8009F820.unk0 == 1) {
        temp_v0_10 = func_80060A10(0);
        D_800D25C4 = temp_v0_10;
        D_800D25C8 = *temp_v0_10;
        func_8007F598(&D_800D25A8, func_800609E4(0), 0x1C);
        func_80063780(temp_s2, &D_800BFF28);
        temp_v0_11 = func_8001D508(temp_s2);
        D_8009F540 = temp_v0_11;
        if (temp_v0_11 != 0) {
            D_8007F9A8.unk0 = 0;
            func_8007EFA8(0, 0);
            func_8007EFA8(1, 0);
            func_80060A3C(0);
            func_80044084(D_800A8408->unk1C);
            func_800655FC(D_8009F540);
        }
    } else if (D_8009F820.unk0 == 3) {
        if (D_8009F820.unk968 != 0) {
            temp_v0_12 = func_80076B50(-1, 0x2000);
            D_8009F540 = temp_v0_12;
            if (temp_v0_12 != 0) {
                D_8007F9A8.unk0 = 0;
                func_8007EFA8(0, 0);
                func_8007EFA8(1, 0);
                func_80065428(1, 1, D_8009F540, 0x2000);
            }
        }
    }
    D_8009F820.unk40 = 0;
    func_80075198(0xD);
    func_80073E70();
    func_800463B8(D_8009F820.unk18);
    if (D_8009F820.unk0 == 4) {
        func_8001B870();
    }
    func_800770A4(D_800B5C9C.unk0);
    func_8007C03C(D_8009F820.unk98C, 0x900);
    func_8007C03C(D_8009F820.unk990, 0x900);
    func_8007C03C(D_8009F820.unk994, 0x900);
    func_8007C03C(D_8009F820.unk998, 0x900);
    temp_v0_13 = func_80077194(-1);
    D_800B5C9C.unk4 = temp_v0_13;
    D_800B5C9C.unk0 = func_80076BA0((? *)-1, temp_v0_13);
    func_8007C1E8();
    func_8007C25C();
    temp_v0_14 = func_8007D234(2);
    D_8009F820.unk4C = temp_v0_14;
    D_8009F820.unk50 = temp_v0_14;
    D_8009F820.unk54 = 0U;
    D_800A01C8 = 0;
    D_8009F820.unk58 = temp_v0_14;
    func_80023C18();
    func_80064D6C(1);
    if (D_8009F820.unk0 == 1) {
        D_8009F820.unk5C = (s32) D_800D259C;
        *D_800D25C4 = D_800D25C8;
        func_8007F598(func_800609E4(0, D_800D259C), &D_800D25A8, 0x1C);
    }
    if (D_8009F540 != 0) {
        if (func_800655E4() != 0) {
            func_8006558C();
        } else if (func_80065638() != 0) {
            func_80065624();
        }
        D_8007F9A8.unk0 = (s32) D_800D2598;
        if (D_8009F820.unk0 != 1) {
            func_80063780(temp_s2, &D_800BFF28);
            func_80062F98(temp_s2, D_8009F540, 0x2000);
        }
        func_800770A4(D_8009F540);
        D_8009F540 = 0;
    }
    func_80075BC8();
    func_8005C11C();
    func_80028DD0(&D_800B3E88, NULL);
    D_800A01D0 = 0;
    D_800A01CC = 0;
    var_a0_2 = 2;
    if (D_8009F534 == 0) {
        D_8009F820.unk980 = 1;
        temp_v0_15 = func_8007D234(2);
        D_8009F820.unk4C = temp_v0_15;
        D_8009F820.unk50 = temp_v0_15;
        D_8009F820.unk54 = 0U;
        do {
            D_8009F820.unk50 = (s32) D_8009F820.unk4C;
            temp_v0_16 = func_8007D234(2);
            var_a0_2 = D_8009F820.unk50;
            D_8009F820.unk4C = temp_v0_16;
            temp_v1_3 = D_8009F820.unk54 + (temp_v0_16 - var_a0_2);
            D_8009F820.unk54 = temp_v1_3;
        } while (temp_v1_3 < 0x4B0U);
    }
    func_80045A4C(var_a0_2);
    func_8003B6D0();
    func_8001B6C0();
    func_8002A2A0();
    D_8009EAF0 = 0;
    D_800A848C.unk0 = 0;
    D_800A848C.unk4 = 0;
    D_800A848C.unk8 = 0;
    D_800A848C.unkC = 0;
    func_8007FB44();
    D_8009F820.unk980 = 0;
    func_8007C17C();
    func_8007C03C(D_8009F820.unk98C, 0x900);
    func_8007C03C(D_8009F820.unk990, 0x900);
    func_8007C03C(D_8009F820.unk994, 0x900);
    func_8007C03C(D_8009F820.unk998, 0x900);
    func_800770A4(D_800B5C9C.unk0);
    D_800B5C9C.unk0 = 0;
    D_800B5C9C.unk4 = 0;
    func_800767D8(&D_800A01FC, D_8007F9A8.unk28, D_8007F9A8.unk2C, 0);
    if (D_8009F534 != 0) {
        func_8006411C(&D_800BFF38, 0, 0x4008, 0xF);
        D_8009F534 = 0;
    }
    D_8009F544 = 0;
    goto loop_15;
}
