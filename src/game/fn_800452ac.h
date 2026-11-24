#ifndef AM3D_FN_800452AC_H
#define AM3D_FN_800452AC_H

#include <stdint.h>

/* Words written by 0x800452ac. Offsets are from the addresses in the body. */
typedef struct Fn800452acMem {
    uint32_t word_800d6a98;
    uint32_t word_800d6a9c;
    uint32_t word_800d6aa0;
    uint32_t word_800d6aa4;
    uint32_t word_800ae680;
    uint32_t word_800ae684;
} Fn800452acMem;

/* Returns 0x800b0000. When a0 is nonzero, stores -1 and 0 at
   0x800d6aa0 and 0x800d6aa4. Always stores the pair at 0x800ae680
   and writes 0x18 twice at 0x800d6a9c then 0x800d6a98. */
uint32_t fn_800452ac(uint32_t a0, Fn800452acMem *mem);

#endif
