#include "fn_80045aa8.h"

#include <stdio.h>
#include <string.h>

int main(void)
{
    Fn80045aa8Mem mem;
    uint32_t v0;

    memset(&mem, 0x5a, sizeof mem);
    /* build/stage1-trace.log: enter 80045aa8 a0 800d6a2c, leave v0 800b0000 */
    v0 = fn_80045aa8(0x800d6a2cu, &mem);
    if (v0 != 0x800b0000u)
        return 1;
    if (mem.word_800d6a94 != 0 || mem.word_800d6a90 != 0 || mem.word_800ae67c != 0)
        return 1;
    printf("fn_80045aa8 ok\n");
    return 0;
}
