/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "raw_types.h"
void func_800636B8(s32 arg0) {
    strcpy(&D_800DD4C0, arg0);
    D_800DD4C0.unk80 = strlen(arg0);
}
