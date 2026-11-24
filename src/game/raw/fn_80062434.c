/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
s32 func_80062434(void *arg0, ? arg1) {
    s32 sp18;
    s32 sp1C;
    void *sp20;
    s32 sp24;
    s32 temp_v0;
    s32 temp_v0_2;
    s32 var_s3;
    void *temp_s0;

    strcpy(&D_800DD668);
    func_80061F80(arg1, &sp18, &sp1C, &sp20);
    var_s3 = 0;
    arg0->unk10 = 0;
    arg0->unk14 = 0;
    arg0->unk24 = 0;
    arg0->unk34 = 0;
    arg0->unk18 = 0;
    arg0->unk28 = 0;
    arg0->unk38 = 0;
    arg0->unk4 = sp1C;
    arg0->unk0 = sp18;
    if (sp18 != -1) {
        temp_s0 = &D_800DD488 + 0xC0;
        if (((sp18 * 4) + &D_800DD488)->unkC(4) != 0) {
            func_80062100(temp_s0, sp20);
            sp20 = temp_s0;
        }
        temp_v0 = ((sp18 * 4) + &D_800DD488)->unkC(5, sp1C, sp20, 2, &sp24);
        arg0->unk8 = temp_v0;
        if ((temp_v0 != 0) || (temp_v0_2 = ((sp18 * 4) + &D_800DD488)->unkC(5, sp1C, sp20, 0, &sp24), arg0->unk8 = temp_v0_2, (temp_v0_2 != 0))) {
            var_s3 = 1;
            arg0->unkC = sp24;
        }
    }
    return var_s3;
}
