#include "resolver.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int read_file(const char *dir, const char *rel, uint8_t **out, size_t *size)
{
    char path[1024];
    FILE *file;
    long length;
    uint8_t *buf;
    int n;

    if (!dir || !dir[0] || !rel || !rel[0])
        return -1;
    n = snprintf(path, sizeof path, "%s/%s", dir, rel);
    if (n < 0 || (size_t)n >= sizeof path)
        return -1;
    file = fopen(path, "rb");
    if (!file)
        return -1;
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return -1;
    }
    length = ftell(file);
    if (length < 0) {
        fclose(file);
        return -1;
    }
    if (fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return -1;
    }
    buf = malloc((size_t)length + 1u);
    if (!buf) {
        fclose(file);
        return -1;
    }
    if (length > 0 && fread(buf, 1, (size_t)length, file) != (size_t)length) {
        free(buf);
        fclose(file);
        return -1;
    }
    fclose(file);
    buf[length] = 0;
    *out = buf;
    *size = (size_t)length;
    return 0;
}

int resolver_read(const char *mods_dir, const char *disc_dir, const char *rel_path,
                  uint8_t **out, size_t *size)
{
    if (read_file(mods_dir, rel_path, out, size) == 0)
        return 0;
    return read_file(disc_dir, rel_path, out, size);
}
