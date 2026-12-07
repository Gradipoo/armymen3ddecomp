/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80095744(void) {
    D_800BE6E8 = 0;
    EnterCriticalSection();
    SysDeqIntRP(2, &D_800E3AB8);
    SysEnqIntRP(2, &D_800E3AB8);
    D_800BE710->unk0 = -2;
    D_800BE710->unk4 = (s32) (D_800BE710->unk4 | 1);
    ChangeClearRCnt(3, 0);
    ExitCriticalSection();
    D_800BE6B4(D_800BE6E4);
    D_800BE6B4(D_800BE6E4 + 0xF0);
    D_800E3AC8.unk4 = 0;
    D_800E3AC8.unk0 = 0;
    D_800BE6E8 = 1;
}
