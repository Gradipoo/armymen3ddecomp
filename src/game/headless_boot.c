// SPDX-License-Identifier: GPL-3.0-or-later
#include "guest_mem.h"
#include "resolver.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

enum { exe_header_size = 0x800, bios_size = 0x80000 };

static uint32_t read_le32(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8) |
           ((uint32_t)bytes[2] << 16) | ((uint32_t)bytes[3] << 24);
}

static int load_executable(GuestMem *mem, const char *directory)
{
    uint8_t *exe;
    size_t size;
    if (resolver_read(NULL, directory, "SLUS_004.91", &exe, &size) != 0)
        return -1;

    int ok = 0;
    if (size >= exe_header_size && memcmp(exe, "PS-X EXE", 8) == 0) {
        uint32_t load = read_le32(exe + 0x18);
        uint32_t length = read_le32(exe + 0x1c);
        if (read_le32(exe + 0x10) == 0x8007f9f8u && load == 0x80010000u &&
            length == 0xb5800u && length <= size - exe_header_size) {
            memcpy(guest_ptr(mem, load), exe + exe_header_size, length);
            ok = 1;
        }
    }
    free(exe);
    return ok ? 0 : -1;
}

// The retail byte compare stops on the EXE terminator, leaving the BIOS
// cursor there. See docs/research/re/entry-byte-compare.md.
static int bios_prefix_matches(const uint8_t *pattern, size_t pattern_size,
                               const uint8_t *bios, size_t *position)
{
    for (size_t i = 0; i < pattern_size && *position < bios_size; ++i) {
        if (pattern[i] == 0)
            return 1;
        if (pattern[i] != bios[(*position)++])
            return 0;
    }
    return 0;
}

// Boot prefix at 0x8007f9f8. See docs/research/re/entry.md and entry-after-third-compare.md.
static void run_entry(GuestMem *mem, const uint8_t *bios)
{
    memset(mem->scratch, 0x55, sizeof mem->scratch);
    memset(guest_ptr(mem, 0x8001007cu), 0x55, 0xc00);
    memset(guest_ptr(mem, 0x800c5458u), 0, 0x800e44e0u - 0x800c5458u);
    memset(guest_ptr(mem, 0x800e44e0u), 0x55, 0x80200000u - 0x800e44e0u);

    size_t first = 0x129;
    size_t second = 0x12c;
    size_t third = 0x12c;
    int bios_match = bios_prefix_matches(guest_ptr(mem, 0x8007f9d8u), 10, bios, &first);
    bios_match |= bios_prefix_matches(guest_ptr(mem, 0x8007f9e2u), 10, bios, &second);
    bios_match |= bios_prefix_matches(guest_ptr(mem, 0x8007f9ecu), 12, bios, &third);
    guest_store_u32(mem, 0x8007f9a8u, (uint32_t)bios_match);

    printf("entry 800251f8 a0 8007f9a8 a1 %08" PRIx32
           " a2 55555555 a3 0 vblank 0 bios_flag %d\n",
           (uint32_t)(0x1fc00000u + third), bios_match);
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: am3d_headless DISC_DIRECTORY BIOS_DIRECTORY\n");
        return 1;
    }
    GuestMem *mem = calloc(1, sizeof *mem);
    if (!mem) {
        fprintf(stderr, "failed to allocate guest memory\n");
        return 1;
    }
    if (load_executable(mem, argv[1]) != 0) {
        fprintf(stderr, "could not load the USA executable through the resolver\n");
        free(mem);
        return 1;
    }

    uint8_t *bios = NULL;
    size_t size;
    if (resolver_read(NULL, argv[2], "scph5501.bin", &bios, &size) != 0 ||
        size != bios_size) {
        fprintf(stderr, "expected a local 512 KiB scph5501.bin through the resolver\n");
        free(bios);
        free(mem);
        return 1;
    }
    run_entry(mem, bios);
    free(bios);
    free(mem);

    // gap: execute the game entry after the startup call at 0x8007fae4.
    fprintf(stderr, "incomplete boot at 0x800251f8, vblank 0, no uploads\n");
    return 2;
}
