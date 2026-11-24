/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void *func_80076680(u32 *arg0, void *arg1, s32 arg2, s32 arg3) {
    void **temp_a0;
    void *temp_v1;

    arg1->unk4 = arg2;
    temp_v1 = arg1 + ((arg2 & ~1) + 0xC);
    temp_v1->unk4 = arg3;
    temp_v1->unk8 = arg0;
    temp_v1->unk0 = arg1;
    temp_a0 = temp_v1 + ((arg3 & ~1) + 0xC);
    if ((u32) temp_a0 < (u32) *arg0) {
        *temp_a0 = temp_v1;
    }
    return temp_v1;
}
