#include "cd_loc.h"

#include <stdio.h>

static int read_ok(void *dest, int32_t words)
{
    (void)dest;
    (void)words;
    return 0;
}

static int read_fail(void *dest, int32_t words)
{
    (void)dest;
    (void)words;
    return 2;
}

int main(void)
{
    /* build/stage1-trace.log, site 0x80074920 in 0x8007490c. */
    static const uint8_t at_7490c[][3] = {
        {0x04, 0x35, 0x22},
        {0x04, 0x35, 0x23},
        {0x04, 0x35, 0x24},
    };
    static const int32_t expect_7490c[] = {20497, 20498, 20499};
    /* site 0x800754dc in 0x80075440. */
    static const uint8_t at_75440[][3] = {
        {0x00, 0x02, 0x00},
        {0x07, 0x27, 0x00},
        {0x09, 0x01, 0x00},
    };
    static const int32_t expect_75440[] = {0, 33375, 40425};
    int i;

    for (i = 0; i < 3; i++) {
        if (cd_pos_to_int(at_7490c[i]) != expect_7490c[i])
            return 1;
        if (cd_pos_to_int(at_75440[i]) != expect_75440[i])
            return 1;
    }
    if (cd_get_sector(0, 3, read_ok) != 1)
        return 1;
    if (cd_get_sector(0, 0x200, read_ok) != 1)
        return 1;
    if (cd_get_sector(0, 3, read_fail) != 0)
        return 1;
    printf("cd loc ok\n");
    return 0;
}
