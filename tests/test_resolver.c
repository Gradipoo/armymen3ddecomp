#include "guest_mem.h"
#include "resolver.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fail(const char *msg)
{
    fprintf(stderr, "%s\n", msg);
    return 1;
}

int main(void)
{
    char mods[] = "build/resolver-test/mods";
    char disc[] = "build/resolver-test/disc";
    uint8_t *data = 0;
    size_t size = 0;
    guest_addr_t addr = 0x1f800010u;
    GuestMem *mem;

    if (sizeof(guest_addr_t) != 4)
        return fail("addr width");
    mem = calloc(1, sizeof *mem);
    if (!mem)
        return fail("alloc");
    if (!guest_in_scratch(addr))
        return fail("scratch");
    guest_ptr(mem, addr)[0] = 0x5a;
    if (mem->scratch[0x10] != 0x5a)
        return fail("scratch store");
    free(mem);

    if (system("mkdir -p build/resolver-test/mods/DATA build/resolver-test/disc/DATA") != 0)
        return fail("mkdir");
    if (system("printf disc > build/resolver-test/disc/DATA/A.BIN") != 0)
        return fail("disc file");
    if (system("printf mods > build/resolver-test/mods/DATA/A.BIN") != 0)
        return fail("mods file");
    if (resolver_read(mods, disc, "DATA/A.BIN", &data, &size) != 0)
        return fail("read");
    if (size != 4 || memcmp(data, "mods", 4) != 0)
        return fail("mods wins");
    free(data);
    if (resolver_read(mods, disc, "DATA/MISSING.BIN", &data, &size) == 0)
        return fail("missing should fail");
    printf("resolver ok\n");
    return 0;
}
