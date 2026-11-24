#include "fn_800452ac.h"

uint32_t fn_800452ac(uint32_t a0, Fn800452acMem *mem)
{
    if (a0 != 0) {
        mem->word_800d6aa0 = 0xffffffffu;
        mem->word_800d6aa4 = 0;
    }
    mem->word_800ae680 = 0xffffffffu;
    mem->word_800ae684 = 0;
    mem->word_800d6a9c = 0x18;
    mem->word_800d6a98 = 0x18;
    return 0x800b0000u;
}
