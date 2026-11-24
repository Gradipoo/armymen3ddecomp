/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80064D6C(s32 arg0) {
    s32 sp18;
    s32 sp1C;
    s32 sp20;
    s32 sp24;
    s32 sp28;
    ? *var_s1;
    s32 temp_a2;
    s32 temp_s3;
    s32 temp_t0;
    s32 temp_v0;
    s32 temp_v0_4;
    s32 var_fp;
    s32 var_s5;
    s32 var_s6;
    s32 var_s7;
    s32 var_v0;
    u16 temp_a0;
    u16 temp_a1;
    u16 temp_v0_3;
    u32 temp_v0_2;
    void *temp_s1;
    void *temp_s1_2;
    void *temp_s1_3;
    void *temp_s1_4;
    void *temp_s1_5;
    void *var_s0;
    void *var_s1_2;
    void *var_s4;

    if (arg0 != 0) {
        var_s5 = 0;
        var_fp = 1;
        var_s1 = &D_800E18D8;
        sp20 = 0;
        sp24 = 0;
        D_800DD708.unk38 = 0;
        sp18 = 0;
        do {
            temp_s1 = var_s1 + 1;
            if (var_s1->unk0 == 0) {
                if ((var_s1->unk1 & 0xF0) == 0x80) {
                    sp1C = 4;
                    var_s1_2 = temp_s1 + 1;
                } else {
                    sp1C = 1;
                    var_s1_2 = temp_s1 - 1;
                }
                var_s7 = 0;
                if (sp1C != 0) {
                    var_s0 = (var_s5 * 0x7C) + &D_800DD748;
                    temp_v0 = var_s5 * 4;
                    var_s4 = temp_v0 + &D_800DD708;
                    sp28 = temp_v0;
                    do {
                        var_s6 = 0;
                        temp_s3 = (sp18 * 0x10) | var_s7;
                        temp_v0_2 = PadGetState(temp_s3);
                        switch (temp_v0_2) {        /* switch 1 */
                        case 2:                     /* switch 1 */
                        case 3:                     /* switch 1 */
                        case 5:                     /* switch 1 */
                            break;
                        case 6:                     /* switch 1 */
                            var_s6 = 1;
                            /* fallthrough */
                        case 4:                     /* switch 1 */
                            if (!(var_s4->unkA & 1)) {
                                PadSetAct(temp_s3, sp28 + &D_800DD710, 2);
                                var_s4->unkA = (u16) (var_s4->unkA | 1);
                            }
                            if ((temp_v0_2 == 6) && !(var_s4->unkA & 2)) {
                                if (PadSetActAlign(temp_s3, &D_800B59AC) != 0) {
                                    var_s4->unkA = (u16) (var_s4->unkA | 2);
                                } else {
                                case 0:             /* switch 1 */
                                case 1:             /* switch 1 */
                                    var_s4->unkA = 0U;
                                }
                            }
                            break;
                        }
                        temp_s1_2 = var_s1_2 + 1;
                        if (var_s1_2->unk0 == 0) {
                            temp_a2 = var_s1_2->unk1 & 0xFF;
                            temp_s1_3 = temp_s1_2 + 1;
                            if ((temp_a2 == 0x41) || (temp_a2 == 0x73)) {
                                sp20 |= var_fp;
                                temp_a1 = temp_s1_2->unk1;
                                var_s1_2 = temp_s1_3 + 2;
                                temp_a0 = ~temp_a1;
                                if (D_800DD708.unk28 == 4) {
                                    if (temp_a0 & 0xFFF9) {
                                        D_800DD708.unk38 = 1;
                                    }
                                    goto block_49;
                                }
                                temp_v0_3 = var_s0->unk4;
                                var_s0->unk4 = temp_a0;
                                temp_v0_4 = temp_a0 ^ temp_v0_3;
                                var_s0->unk8 = (s16) (temp_v0_4 & temp_a1);
                                var_s0->unk6 = (s16) (temp_v0_4 & temp_a0);
                                if (temp_a2 == 0x73) {
                                    if (var_s6 != 0) {
                                        var_s0->unk0 = 4;
                                    } else {
                                        var_s0->unk0 = 2;
                                    }
                                    temp_s1_4 = var_s1_2 + 1;
                                    var_s0->unk13 = (s8) (temp_s1_3->unk2 + 0x80);
                                    temp_s1_5 = temp_s1_4 + 1;
                                    var_s0->unk14 = (s8) (var_s1_2->unk1 + 0x80);
                                    var_s0->unkA = (s8) (temp_s1_4->unk1 + 0x80);
                                    var_s0->unkB = (s8) (temp_s1_5->unk1 + 0x80);
                                    var_s0->unkA = func_800645E4(var_s0->unkA, var_s0->unkC, var_s0->unkE, var_s0->unk10, (s32) var_s0->unk12);
                                    var_s0->unkB = func_800645E4(var_s0->unkB, var_s0->unkD, var_s0->unkF, var_s0->unk11, (s32) var_s0->unk12);
                                    var_s0->unk13 = func_800645E4(var_s0->unk13, var_s0->unk15, var_s0->unk17, var_s0->unk19, (s32) var_s0->unk1B);
                                    var_s1_2 = temp_s1_5 + 1 + 1;
                                    var_s0->unk14 = func_800645E4(var_s0->unk14, var_s0->unk16, var_s0->unk18, var_s0->unk1A, (s32) var_s0->unk1B);
                                } else {
                                    var_v0 = 5;
                                    if (var_s6 == 0) {
                                        var_v0 = 1;
                                    }
                                    var_s0->unk0 = var_v0;
                                    var_s1_2 += 4;
                                    if (temp_a0 & 0x80) {
                                        var_s0->unkA = -0x80;
                                    } else if (temp_a0 & 0x20) {
                                        var_s0->unkA = 0x7F;
                                    } else {
                                        var_s0->unkA = 0;
                                    }
                                    if (temp_a0 & 0x10) {
                                        var_s0->unkB = -0x80;
                                    } else if (temp_a0 & 0x40) {
                                        var_s0->unkB = 0x7F;
                                    } else {
                                        var_s0->unkB = 0;
                                    }
                                    var_s0->unk13 = 0;
                                    var_s0->unk14 = 0;
                                }
                                func_8006471C(var_s5, arg0);
                                var_s0 += 0x7C;
                            } else {
                                if (D_800DD708.unk28 != 4) {
                                    func_800645A8(var_s5);
                                }
                                var_s1_2 = temp_s1_3 + 6;
                                sp24 |= var_fp;
                                goto block_49;
                            }
                        } else {
                            if (D_800DD708.unk28 != 4) {
                                func_800645A8(var_s5);
                            }
                            var_s1_2 = temp_s1_2 + 7;
block_49:
                            var_s0 += 0x7C;
                        }
                        var_s4 += 4;
                        var_s5 += 1;
                        var_fp *= 2;
                        var_s7 += 1;
                        sp28 += 4;
                    } while (var_s7 < sp1C);
                }
            }
            if (var_s5 == 0) {
                var_s5 = 1;
                if (D_800DD708.unk28 != 4) {
                    func_800645A8(0);
                    var_s5 = 1;
                }
                var_fp *= 2;
            }
            var_s1 = &D_800E18FA;
            temp_t0 = sp18 + 1;
            sp18 = temp_t0;
        } while (temp_t0 < 2);
        if ((D_800DD730 != 4) && (var_s5 < 8)) {
            do {
                func_800645A8(var_s5);
                var_s5 += 1;
            } while (var_s5 < 8);
        }
        D_800DD708.unk0 = sp20;
        D_800DD708.unk4 = sp24;
        switch (D_800DD708.unk28) {                 /* switch 2; irregular */
        case 1:                                     /* switch 2 */
            func_800649B0(arg0);
            return;
        case 4:                                     /* switch 2 */
            func_80064B80(arg0);
            break;
        }
    }
}
