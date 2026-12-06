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
    char mods[] = "resolver-fixture/mods";
    char disc[] = "resolver-fixture/disc";
    uint8_t *data = 0;
    size_t size = 0;
    guest_addr_t addr = 0x1f800010u;
    GuestMem *mem;

    if (sizeof(guest_addr_t) != 4)
        return fail("addr width");
    mem = calloc(1, sizeof *mem);
    if (!mem)
        return fail("alloc");
    if (!GUEST_IN_SCRATCH(addr))
        return fail("scratch");
    GUEST_PTR(mem, addr)[0] = 0x5a;
    if (mem->scratch[0x10] != 0x5a)
        return fail("scratch store");
    GUEST_STORE_U32(mem, 0x80010000u, 0x00010200u);
    if (GUEST_LOAD_U32(mem, 0x80010000u) != 0x00010200u)
        return fail("u32");
    free(mem);

    if (system("mkdir -p resolver-fixture/mods/DATA resolver-fixture/disc/DATA") != 0)
        return fail("mkdir");
    if (system("printf disc > resolver-fixture/disc/DATA/A.BIN") != 0)
        return fail("disc file");
    if (system("printf mods > resolver-fixture/mods/DATA/A.BIN") != 0)
        return fail("mods file");
    if (system("printf disc > resolver-fixture/disc/DATA/B.BIN") != 0)
        return fail("disc only");
    if (system("printf disc-txt > resolver-fixture/disc/DATA/MUL1.TXT") != 0)
        return fail("disc txt");
    if (system("printf disc-map > resolver-fixture/disc/DATA/MUL1.MAP") != 0)
        return fail("disc map");
    if (system("printf mod-txt > resolver-fixture/mods/DATA/MUL1.TXT") != 0)
        return fail("mod txt");
    if (resolver_read(mods, disc, "DATA/A.BIN", &data, &size) != 0)
        return fail("read");
    if (size != 4 || memcmp(data, "mods", 4) != 0)
        return fail("mods wins");
    free(data);
    if (resolver_read(mods, disc, "DATA/B.BIN", &data, &size) != 0)
        return fail("disc fallback");
    if (size != 4 || memcmp(data, "disc", 4) != 0)
        return fail("disc bytes");
    free(data);
    if (resolver_read(mods, disc, "DATA/MISSING.BIN", &data, &size) == 0)
        return fail("missing should fail");
    {
        const char *names[] = {"DATA/MUL1.TXT", "DATA/MUL1.MAP"};
        char hex_a[65];
        char hex_b[65];
        char hex_disc[65];
        char empty_hex[65];
        if (resolver_hash(mods, disc, names, 2, hex_a) != 0)
            return fail("hash a");
        if (resolver_hash(mods, disc, names, 2, hex_b) != 0)
            return fail("hash b");
        if (resolver_hash("resolver-fixture/missing", disc, names, 2, hex_disc) != 0)
            return fail("hash disc");
        if (strcmp(hex_a, hex_b) != 0)
            return fail("peer hash");
        if (strcmp(hex_a, hex_disc) == 0)
            return fail("override hash");
        if (resolver_hash(mods, disc, names, 0, empty_hex) != 0)
            return fail("empty hash");
        if (strcmp(empty_hex, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855") != 0)
            return fail("sha256 empty");
    }
    printf("resolver ok\n");
    return 0;
}
