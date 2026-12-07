#include "path_table.h"

#include <stdio.h>

static int fail(const char *msg)
{
    fprintf(stderr, "%s\n", msg);
    return 1;
}

static int expect(const char *path, uint32_t lba, uint32_t size)
{
    uint32_t got_lba = 0;
    uint32_t got_size = 0;
    uint32_t again_lba = 1;
    uint32_t again_size = 1;

    if (path_table_find("config/disc_files.tsv", path, &got_lba, &got_size) != 1)
        return fail(path);
    if (got_lba != lba || got_size != size)
        return fail(path);
    if (path_table_find("config/disc_files.tsv", path, &again_lba, &again_size) != 1)
        return fail("second open");
    if (again_lba != got_lba || again_size != got_size)
        return fail("second differs");
    return 0;
}

int main(void)
{
    uint32_t lba = 1;
    uint32_t size = 1;

    /* DATA/ALP1.MIS is a subdirectory row in config/disc_files.tsv. */
    if (expect("DATA/ALP1.MIS", 21785u, 2737u))
        return 1;
    /* DATA/TINKERT4.TIM is 17 characters. Its file part is 8.3.
       The table lookup keeps the directory path. */
    if (expect("DATA/TINKERT4.TIM", 20821u, 128u))
        return 1;
    /* The table is the uppercase names from the disc. Mixed case misses. */
    if (path_table_find("config/disc_files.tsv", "Data/Alp1.Mis", &lba, &size) != 0)
        return fail("mixed case");
    /* ASSUMED. The table returns 0 for a path it does not contain.
       This is not the game's reject at 0x8005c224. */
    if (path_table_find("config/disc_files.tsv", "DATA/VERYLONGNAME.BIN", &lba, &size) != 0)
        return fail("long missing ASSUMED");
    if (path_table_find("config/disc_files.tsv", "DATA/NO_SUCH.BIN", &lba, &size) != 0)
        return fail("missing ASSUMED");
    printf("path table ok\n");
    return 0;
}
