#ifndef AM3D_CD_LOC_H
#define AM3D_CD_LOC_H

#include <stdint.h>

/* 0x80081fcc. Three bytes at a0 are BCD minute, second, and sector.
   The traced file-layer calls return ((m * 60) + s) * 75 + f - 150. */
int32_t cd_pos_to_int(const uint8_t loc[3]);

/* 0x80081e44. Returns 1 when the sector read returns 0, else 0.
   The words in the buffer come from that read. This wrapper does not
   change them. Every traced file-layer call returned 1. */
int32_t cd_get_sector(void *dest, int32_t words, int32_t (*read)(void *, int32_t));

#endif
