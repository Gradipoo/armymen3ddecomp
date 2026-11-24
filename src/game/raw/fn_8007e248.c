/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_8007E248(s16 arg0) {
    s32 sp10;
    s16 sp14;
    s16 sp16;
    s16 sp18;
    s16 sp1A;
    s32 temp_a0;

    D_800E1A0C = arg0;
    temp_a0 = (s32) (arg0 << 0x10) >> 0x11;
    sp14 = (s16) temp_a0;
    sp16 = (s16) temp_a0;
    sp10 = 0xF;
    sp18 = 0;
    sp1A = 0;
    SpuSetCommonAttr(&sp10);
}
