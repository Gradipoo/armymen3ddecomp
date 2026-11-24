/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_800638B8(u32 arg0, void *arg1, s32 arg2, s32 arg3) {
    s32 var_s0;
    void **temp_t0;
    void **temp_t0_10;
    void **temp_t0_11;
    void **temp_t0_2;
    void **temp_t0_3;
    void **temp_t0_4;
    void **temp_t0_5;
    void **temp_t0_6;
    void **temp_t0_7;
    void **temp_t0_8;
    void **temp_t0_9;

    var_s0 = 0;
    switch (arg0) {
    case 0:
        var_s0 = func_80062434((&arg1 + 4)->unk-4, arg1.unk4);
    default:
block_18:
        return var_s0;
    case 1:
        var_s0 = func_8006257C((&arg1 + 4)->unk-4, arg1.unk4);
        goto block_18;
    case 2:
        var_s0 = func_80062688(arg1.unk0);
        goto block_18;
    case 3:
        var_s0 = func_80062714(arg1.unk0);
        goto block_18;
    case 4:
        temp_t0 = &arg1 + 4;
        var_s0 = func_80062780(temp_t0->unk-4, (temp_t0 + 4)->unk-4, temp_t0->unk4);
        goto block_18;
    case 5:
        temp_t0_2 = &arg1 + 4;
        var_s0 = func_800627D4(temp_t0_2->unk-4, (temp_t0_2 + 4)->unk-4, temp_t0_2->unk4);
        goto block_18;
    case 6:
        temp_t0_3 = &arg1 + 4;
        var_s0 = func_80062B54(temp_t0_3->unk-4, (temp_t0_3 + 4)->unk-4, temp_t0_3->unk4);
        goto block_18;
    case 7:
        temp_t0_4 = &arg1 + 4;
        temp_t0_5 = temp_t0_4 + 4;
        var_s0 = func_80063064(temp_t0_4->unk-4, temp_t0_5->unk-4, (temp_t0_5 + 4)->unk-4, temp_t0_5->unk4);
        goto block_18;
    case 8:
        temp_t0_6 = &arg1 + 4;
        temp_t0_7 = temp_t0_6 + 4;
        var_s0 = func_8006326C(temp_t0_6->unk-4, temp_t0_7->unk-4, (temp_t0_7 + 4)->unk-4, temp_t0_7->unk4);
        goto block_18;
    case 9:
        temp_t0_8 = &arg1 + 4;
        temp_t0_9 = temp_t0_8 + 4;
        var_s0 = func_80063454(temp_t0_8->unk-4, temp_t0_9->unk-4, (temp_t0_9 + 4)->unk-4, temp_t0_9->unk4);
        goto block_18;
    case 10:
        var_s0 = func_800635C0((&arg1 + 4)->unk-4, arg1.unk4);
        goto block_18;
    case 11:
        func_80063608(arg1.unk0);
        return 0;
    case 12:
        temp_t0_10 = &arg1 + 4;
        var_s0 = func_80062E0C(temp_t0_10->unk-4, (temp_t0_10 + 4)->unk-4, temp_t0_10->unk4);
        goto block_18;
    case 13:
        temp_t0_11 = &arg1 + 4;
        var_s0 = func_80062F98(temp_t0_11->unk-4, (temp_t0_11 + 4)->unk-4, temp_t0_11->unk4);
        goto block_18;
    case 14:
        return arg1.unk0->unkC;
    case 15:
        var_s0 = func_80063700(arg1.unk0);
        goto block_18;
    }
}
