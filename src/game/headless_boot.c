// SPDX-License-Identifier: GPL-3.0-or-later
#include "guest_mem.h"
#include "resolver.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

extern void am3d_headless_reset_scratch(uint32_t *words);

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
static uint32_t run_game_entry(GuestMem *mem, uint32_t initial_stack)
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
    return stack;
}

typedef struct StartupTable {
    uint32_t begin;
    uint32_t end;
} StartupTable;

static int read_table_word(GuestMem *mem, uint32_t address, uint32_t *value)
{
    if ((address & 3) != 0 || guest_phys(address) > GUEST_RAM_BYTES - 4)
        return -1;
    *value = guest_load_u32(mem, address);
    return 0;
}

// The lookup at 0x8007a4e4 returns the first descriptor for the dependency.
static uint32_t find_startup_descriptor(GuestMem *mem, StartupTable table, uint32_t callback)
{
    for (uint32_t slot = table.begin; slot < table.end; slot += 4) {
        uint32_t descriptor, entry;
        if (read_table_word(mem, slot, &descriptor) != 0 ||
            read_table_word(mem, descriptor, &entry) != 0)
            return 0;
        if (entry == callback)
            return descriptor;
    }
    return 0;
}

// A descriptor is ready once each callback in its zero-terminated list
// has a nonzero startup order. See call-8007a540.md.
static int startup_descriptor_ready(GuestMem *mem, StartupTable table, uint32_t descriptor)
{
    uint32_t list;
    if (read_table_word(mem, descriptor + 12, &list) != 0)
        return -1;
    for (uint32_t count = 0; count < (table.end - table.begin) / 4 + 1; ++count) {
        uint32_t callback, order;
        if (read_table_word(mem, list, &callback) != 0)
            return -1;
        if (callback == 0)
            return 1;
        uint32_t dependency = find_startup_descriptor(mem, table, callback);
        if (dependency == 0 || read_table_word(mem, dependency + 8, &order) != 0)
            return -1;
        if (order == 0)
            return 0;
        list += 4;
    }
    return -1;
}

// Memory-card work area initialization at 0x80059bc8.
static void initialize_card_work_area(GuestMem *mem)
{
    const uint32_t work_area = 0x800d8458u;
    memset(guest_ptr(mem, work_area), 0, 0x55c);
    for (uint32_t offset = 0x24; offset >= 8; offset -= 4)
        guest_store_u32(mem, work_area + offset, 0xffff0000u);
    guest_store_u32(mem, work_area + 4, guest_load_u32(mem, work_area + 4) | 0x10);
}

// The callback at 0x80064420 invokes the existing scratch reset.
static void reset_scratch_workspace(GuestMem *mem)
{
    uint32_t words[19];
    am3d_headless_reset_scratch(words);
    for (size_t i = 0; i < sizeof words / sizeof words[0]; ++i)
        guest_store_u32(mem, GUEST_SCRATCH_BASE + 0x380u + (uint32_t)(i * 4), words[i]);
}

// Select and move the next ready descriptor as in 0x8007a628.
static uint32_t run_startup_table(GuestMem *mem, uint32_t game_stack)
{
    StartupTable table = {guest_load_u32(mem, 0x8007f9b0u), guest_load_u32(mem, 0x8007f9b4u)};
    if (table.begin != 0x80010000u || table.end != 0x8001007cu)
        return 0;

    const uint32_t stack = game_stack - 0x20;
    guest_store_u32(mem, stack + 0x1c, 0x800252acu);
    guest_store_u32(mem, stack + 0x18, 0x80080000u);
    guest_store_u32(mem, stack + 0x14, 0x8009f820u);
    guest_store_u32(mem, stack + 0x10, 0x800a0000u);

    for (uint32_t slot = table.begin, order = 1; slot < table.end; slot += 4, ++order) {
        uint32_t selected_slot = slot;
        uint32_t descriptor;
        while (selected_slot < table.end) {
            if (read_table_word(mem, selected_slot, &descriptor) != 0)
                return 0;
            int ready = startup_descriptor_ready(mem, table, descriptor);
            if (ready < 0)
                return 0;
            if (ready)
                break;
            selected_slot += 4;
        }
        if (selected_slot == table.end)
            return 0;
        uint32_t callback;
        if (read_table_word(mem, descriptor, &callback) != 0)
            return 0;
        guest_store_u32(mem, selected_slot, guest_load_u32(mem, slot));
        guest_store_u32(mem, slot, descriptor);
        guest_store_u32(mem, descriptor + 8, order);
        if (callback != 0) {
            // Dispatch the translated startup callbacks in the order selected above.
            printf("startup call %08" PRIx32 " slot %08" PRIx32
                   " descriptor %08" PRIx32 " order %" PRIu32 "\n",
                   callback, slot, descriptor, order);
            if (callback == 0x80059bc8u) {
                initialize_card_work_area(mem);
                continue;
            }
            if (callback == 0x80062194u) {
                // call-80062194.md and its two sentinel stores.
                const uint32_t work_area = 0x800dd488u;
                memset(guest_ptr(mem, work_area), 0, 0x1e0);
                guest_store_u32(mem, work_area, UINT32_MAX);
                guest_store_u32(mem, work_area + 0xbc, UINT32_MAX);
                continue;
            }
            if (callback == 0x80063b08u) {
                // call-80063b08.md. Clear all three backup count words.
                memset(guest_ptr(mem, 0x800dd6e8u), 0, 12);
                continue;
            }
            if (callback == 0x80064420u) {
                reset_scratch_workspace(mem);
                continue;
            }
            if (callback == 0x8006447cu) {
                // call-8006447c.md. The scratch reset at 0x80070fb0
                // is identical to 0x8006f12c.
                reset_scratch_workspace(mem);
                guest_store_u32(mem, 0x800dd700u, 0);
                // call-800644a8.md.
                guest_store_u32(mem, 0x800dd6f8u, 0);
                guest_store_u32(mem, 0x800dd6fcu, 0);
                continue;
            }
            if (callback == 0x80073910u) {
                // call-80073910.md. The call clears this startup work area.
                memset(guest_ptr(mem, 0x800e14f0u), 0, 0x18);
                continue;
            }
            // The callback at 0x80076500 returns through ra; its delay slot is nop.
            if (callback == 0x80076500u)
                continue;
            // gap: dispatch the remaining startup callbacks.
            return callback;
        }
    }
    return 0;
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
    const uint32_t game_stack = run_game_entry(mem, initial_stack);
    const uint32_t blocked = run_startup_table(mem, game_stack);
    free(mem);

    if (blocked == 0) {
        fprintf(stderr, "startup table did not reach a callback, vblank 0, no uploads\n");
        return 1;
    }
    fprintf(stderr, "incomplete boot at 0x%08" PRIx32 ", vblank 0, no uploads\n", blocked);
    return 2;
}
