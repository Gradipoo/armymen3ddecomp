#include "fn_800452ac.h"

#include <stdio.h>
#include <string.h>

int main(void)
{
    Fn800452acMem mem;
    uint32_t v0;
    memset(&mem, 0, sizeof mem);
    /* build/stage1-trace.log: enter 800452ac a0 800d6a2c a1 0, leave v0 800b0000 */
    v0 = fn_800452ac(0x800d6a2cu, &mem);
    if (v0 != 0x800b0000u)
        return 1;
    if (mem.word_800d6aa0 != 0xffffffffu || mem.word_800d6aa4 != 0)
        return 1;
    if (mem.word_800ae680 != 0xffffffffu || mem.word_800ae684 != 0)
        return 1;
    if (mem.word_800d6a98 != 0x18 || mem.word_800d6a9c != 0x18)
        return 1;
    memset(&mem, 0x5a, sizeof mem);
    v0 = fn_800452ac(0, &mem);
    if (v0 != 0x800b0000u)
        return 1;
    if (mem.word_800d6aa0 == 0xffffffffu)
        return 1;
    printf("fn_800452ac ok\n");
    return 0;
}
