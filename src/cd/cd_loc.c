#include "cd_loc.h"

static int bcd(uint8_t byte)
{
    return ((byte >> 4) * 10) + (byte & 0x0f);
}

int32_t cd_pos_to_int(const uint8_t loc[3])
{
    int minute = bcd(loc[0]);
    int second = bcd(loc[1]);
    int sector = bcd(loc[2]);
    return ((minute * 60) + second) * 75 + sector - 150;
}

int32_t cd_get_sector(void *dest, int32_t words, int32_t (*read)(void *, int32_t))
{
    (void)dest;
    (void)words;
    return read(dest, words) == 0;
}
