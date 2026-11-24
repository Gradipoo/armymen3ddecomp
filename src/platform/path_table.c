#include "path_table.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int path_table_find(const char *tsv_path, const char *want, uint32_t *lba, uint32_t *size)
{
    FILE *file;
    char line[256];

    if (!tsv_path || !want || !lba || !size)
        return 0;
    file = fopen(tsv_path, "r");
    if (!file)
        return 0;
    if (!fgets(line, sizeof line, file)) {
        fclose(file);
        return 0;
    }
    while (fgets(line, sizeof line, file)) {
        char *tab;
        char *tab2;
        unsigned long file_lba;
        unsigned long file_size;
        char *end;

        tab = strchr(line, '\t');
        if (!tab)
            continue;
        *tab = 0;
        if (strcmp(line, want) != 0)
            continue;
        tab2 = strchr(tab + 1, '\t');
        if (!tab2)
            break;
        *tab2 = 0;
        file_lba = strtoul(tab + 1, &end, 10);
        if (end == tab + 1)
            break;
        file_size = strtoul(tab2 + 1, &end, 10);
        if (end == tab2 + 1)
            break;
        *lba = (uint32_t)file_lba;
        *size = (uint32_t)file_size;
        fclose(file);
        return 1;
    }
    fclose(file);
    return 0;
}
