#ifndef AM3D_FN_80045AA8_H
#define AM3D_FN_80045AA8_H

#include <stdint.h>

/* Words written by 0x80045aa8. The loop stores 0 at 0x800d6a94 then
   0x800d6a90. The delay of jr ra stores 0 at 0x800ae67c. */
typedef struct Fn80045aa8Mem {
    uint32_t word_800d6a90;
    uint32_t word_800d6a94;
    uint32_t word_800ae67c;
} Fn80045aa8Mem;

/* Returns 0x800b0000. a0 is unused. */
uint32_t fn_80045aa8(uint32_t a0, Fn80045aa8Mem *mem);

#endif
