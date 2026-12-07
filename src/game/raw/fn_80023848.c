/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "m2c_context.h"
void func_80023848(void) {
    if (D_8009F818 != 0) {
        func_80064110();
    }
    if (D_800A019C != 0) {
        func_800636B8(&D_800BFD80);
        func_80023794(&D_800BFD88, D_8009F818, 0);
        func_800236A4();
        func_80023794(&D_800BFD94, D_8009F818, 1);
        func_800636B8(&D_800BFDA0);
    } else {
        if (D_8007F9A8 != 0) {
            func_80023794(&D_800BFDAC, D_8009F818, 0);
            func_800236A4();
        }
        func_80023794(&D_800BFDBC, D_8009F818, 1);
    }
    func_80022F1C();
    D_8009F818 = 1;
}
