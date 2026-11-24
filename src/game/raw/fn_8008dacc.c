/* STATUS: raw */
/* m2c draft. Not verified. Replay has not passed. */
#include "raw_types.h"
void func_8008DACC(void) {
    InitCARD();
    StartCARD();
    _bu_init();
}

void func_8008DAFC(void) {
    StopCARD();
}
