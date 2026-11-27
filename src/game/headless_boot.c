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
static uint32_t run_entry(GuestMem *mem, const uint8_t *bios)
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
    return 0x80010c64u;
}

// Main begins with the startup frame and configuration stores described in
// docs/research/re/call-800251f8.md and call-80025264.md.
static void run_game_entry(GuestMem *mem, uint32_t initial_stack)
{
    const uint32_t stack = initial_stack - 0x50;
    memset(guest_ptr(mem, stack + 0x28), 0, 8 * sizeof(uint32_t));
    guest_store_u32(mem, stack + 0x48, initial_stack);
    guest_store_u32(mem, stack + 0x4c, 0x8007faecu);

    // The call at 0x80025220 returns without changing the guest state.
    const uint32_t bios_flag = guest_load_u32(mem, 0x8007f9a8u);
    if (bios_flag != 0) {
        const uint32_t value = guest_load_u32(mem, 0x8007f9d0u);
        guest_store_u32(mem, 0x8007f9d0u, value + 0x1400);
    }
    memset(guest_ptr(mem, 0x8009f820u), 0, 0x9a4);

    const uint32_t region_limit = 0x7eff0;
    guest_store_u32(mem, 0x800b5ca4u, 2);
    guest_store_u32(mem, 0x800b5cb4u, 0x1000);
    guest_store_u32(mem, 0x800b5cd4u, 0x1000);
    guest_store_u32(mem, 0x800b5ca0u, 0);
    guest_store_u32(mem, 0x800b5cd8u, 0x1e);
    guest_store_u32(mem, 0x800b5cdcu, 0x1400);
    guest_store_u32(mem, 0x800b5cbcu, region_limit);
    guest_store_u32(mem, 0x8009f850u, bios_flag);

    printf("entry 8007a628 a0 %" PRIx32 " a1 %" PRIx32 " a2 0 a3 0 vblank 0\n",
           bios_flag, region_limit);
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
    const uint32_t initial_stack = run_entry(mem, bios);
    free(bios);
    run_game_entry(mem, initial_stack);
    free(mem);

    // gap: run the initialization table walk after the call at 0x800252a4.
    fprintf(stderr, "incomplete boot at 0x8007a628, vblank 0, no uploads\n");
    return 2;
}
