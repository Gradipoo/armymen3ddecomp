// SPDX-License-Identifier: GPL-3.0-or-later
#include "cpu.h"
#include "guest_mem.h"
#include "resolver.h"

#include <inttypes.h>
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct Replacement {
    uint32_t address;
    void (*run)(CPU *);
} Replacement;

typedef struct Hybrid {
    CPU cpu;
    GuestMem mem;
    uint8_t *bios;
    size_t bios_size;
    uint32_t cop0[32];
    uint32_t irq_status;
    uint32_t irq_mask;
    uint32_t dma_priority;
    uint32_t exception_hook;
    uint16_t timer1_mode;
    int clear_pad_irq;
    uint32_t remaining;
    unsigned dispatch_depth;
    jmp_buf stop;
    const Replacement *replacements;
    size_t replacement_count;
} Hybrid;

int am3d_dispatch_recompiled(CPU *cpu, uint32_t address);

static Hybrid *state(CPU *cpu)
{
    return (Hybrid *)cpu;
}

static void stop(CPU *cpu, const char *reason, uint32_t address)
{
    fprintf(stderr, "%s %08" PRIx32 " pc %08" PRIx32 " ra %08" PRIx32 "\n",
            reason, address, cpu->pc, cpu->r[31]);
    longjmp(state(cpu)->stop, 1);
}

void am3d_step(CPU *cpu, uint32_t pc)
{
    cpu->pc = pc;
    if (state(cpu)->remaining == 0)
        stop(cpu, "instruction limit at", pc);
    --state(cpu)->remaining;
}

void am3d_dispatch(CPU *cpu, uint32_t address)
{
    Hybrid *host = state(cpu);
    if (address == 0xa0 || address == 0xb0 || address == 0xc0) {
        am3d_bios(cpu, address);
        return;
    }
    for (size_t i = 0; i < host->replacement_count; ++i) {
        const Replacement *entry = &host->replacements[i];
        if (entry->address == address) {
            entry->run(cpu);
            return;
        }
    }
    if (host->dispatch_depth == 512)
        stop(cpu, "dispatch depth limit at", address);
    ++host->dispatch_depth;
    if (!am3d_dispatch_recompiled(cpu, address))
        stop(cpu, "missing translated entry", address);
    --host->dispatch_depth;
}

static uint8_t *memory(CPU *cpu, uint32_t address, unsigned width, int write)
{
    Hybrid *host = state(cpu);
    const uint32_t phys = guest_phys(address);
    if (phys <= GUEST_RAM_BYTES - width)
        return host->mem.ram + phys;
    if (phys >= GUEST_SCRATCH_BASE && phys <= GUEST_SCRATCH_BASE + GUEST_SCRATCH_BYTES - width)
        return host->mem.scratch + (phys - GUEST_SCRATCH_BASE);
    if (!write && phys >= 0x1fc00000u && phys - 0x1fc00000u <= host->bios_size - width)
        return host->bios + (phys - 0x1fc00000u);
    stop(cpu, write ? "unsupported platform write" : "unsupported platform read", address);
    return NULL;
}

static uint32_t read_le(const uint8_t *p, unsigned width)
{
    uint32_t value = 0;
    for (unsigned i = 0; i < width; ++i)
        value |= (uint32_t)p[i] << (i * 8);
    return value;
}

static void store_le(uint8_t *p, unsigned width, uint32_t value)
{
    for (unsigned i = 0; i < width; ++i)
        p[i] = (uint8_t)(value >> (i * 8));
}

uint32_t am3d_lbu(CPU *cpu, uint32_t address) { return read_le(memory(cpu, address, 1, 0), 1); }
uint32_t am3d_lb(CPU *cpu, uint32_t address) { return (uint32_t)(int32_t)(int8_t)am3d_lbu(cpu, address); }
static uint32_t load_bus(CPU *cpu, uint32_t address, unsigned width)
{
    const uint32_t phys = guest_phys(address);
    if (phys == 0x1f801070u)
        return state(cpu)->irq_status;
    if (phys == 0x1f801074u)
        return state(cpu)->irq_mask;
    if (phys == 0x1f8010f0u)
        return state(cpu)->dma_priority;
    if (phys == 0x1f801114u)
        return state(cpu)->timer1_mode;
    return read_le(memory(cpu, address, width, 0), width);
}

static void store_bus(CPU *cpu, uint32_t address, unsigned width, uint32_t value)
{
    const uint32_t phys = guest_phys(address);
    if (phys == 0x1f801070u) {
        // I_STAT acknowledges an IRQ by clearing its corresponding bit.
        state(cpu)->irq_status &= value;
    } else if (phys == 0x1f801074u) {
        state(cpu)->irq_mask = value & 0x7ffu;
    } else if (phys == 0x1f8010f0u) {
        state(cpu)->dma_priority = value;
    } else if (phys == 0x1f801114u) {
        state(cpu)->timer1_mode = (uint16_t)(value & 0x3ffu);
    } else {
        store_le(memory(cpu, address, width, 1), width, value);
    }
}

uint32_t am3d_lhu(CPU *cpu, uint32_t address) { return load_bus(cpu, address, 2); }
uint32_t am3d_lh(CPU *cpu, uint32_t address) { return (uint32_t)(int32_t)(int16_t)am3d_lhu(cpu, address); }
uint32_t am3d_lw(CPU *cpu, uint32_t address) { return load_bus(cpu, address, 4); }
void am3d_sb(CPU *cpu, uint32_t addr, uint32_t value) { store_le(memory(cpu, addr, 1, 1), 1, value); }
void am3d_sh(CPU *cpu, uint32_t addr, uint32_t value) { store_bus(cpu, addr, 2, value); }
void am3d_sw(CPU *cpu, uint32_t addr, uint32_t value) { store_bus(cpu, addr, 4, value); }

void am3d_lwl(CPU *cpu, int rt, uint32_t addr)
{
    unsigned bits = (3 - (addr & 3)) * 8;
    uint32_t word = am3d_lw(cpu, addr & ~3u);
    if (rt)
        cpu->r[rt] = (cpu->r[rt] & ~(UINT32_MAX << bits)) | (word << bits);
}

void am3d_lwr(CPU *cpu, int rt, uint32_t addr)
{
    unsigned bits = (addr & 3) * 8;
    uint32_t word = am3d_lw(cpu, addr & ~3u);
    if (rt)
        cpu->r[rt] = (cpu->r[rt] & ~(UINT32_MAX >> bits)) | (word >> bits);
}

void am3d_swl(CPU *cpu, int rt, uint32_t addr)
{
    unsigned bytes = (addr & 3) + 1;
    store_le(memory(cpu, addr & ~3u, bytes, 1), bytes, cpu->r[rt] >> ((4 - bytes) * 8));
}

void am3d_swr(CPU *cpu, int rt, uint32_t addr)
{
    unsigned bytes = 4 - (addr & 3);
    store_le(memory(cpu, addr, bytes, 1), bytes, cpu->r[rt]);
}

static void product(CPU *cpu, uint64_t value)
{
    cpu->lo = (uint32_t)value;
    cpu->hi = (uint32_t)(value >> 32);
}

void am3d_mult(CPU *cpu, uint32_t a, uint32_t b)
{
    product(cpu, (uint64_t)((int64_t)(int32_t)a * (int32_t)b));
}

void am3d_multu(CPU *cpu, uint32_t a, uint32_t b)
{
    product(cpu, (uint64_t)a * b);
}

void am3d_div(CPU *cpu, uint32_t a, uint32_t b)
{
    const int32_t dividend = (int32_t)a, divisor = (int32_t)b;
    if (divisor == 0) {
        cpu->hi = a;
        cpu->lo = dividend < 0 ? 1 : UINT32_MAX;
    } else {
        cpu->lo = (uint32_t)((int64_t)dividend / divisor);
        cpu->hi = (uint32_t)((int64_t)dividend % divisor);
    }
}

void am3d_divu(CPU *cpu, uint32_t a, uint32_t b)
{
    cpu->lo = b ? a / b : UINT32_MAX;
    cpu->hi = b ? a % b : a;
}

uint32_t am3d_mfc0(CPU *cpu, int rd) { return state(cpu)->cop0[rd]; }
void am3d_mtc0(CPU *cpu, int rd, uint32_t value) { state(cpu)->cop0[rd] = value; }
void am3d_rfe(CPU *cpu)
{
    uint32_t *status = &state(cpu)->cop0[12];
    *status = (*status & ~0xfu) | ((*status >> 2) & 0xfu);
}

void am3d_bios(CPU *cpu, uint32_t table)
{
    uint32_t operation = cpu->r[9];
    if (table == 0xb0 && operation == 0x19) {
        // HookEntryInt records the guest buffer used by exception delivery.
        state(cpu)->exception_hook = cpu->r[4];
        cpu->r[2] = 0;
        return;
    }
    if (table == 0xb0 && operation == 0x5b) {
        // ChangeClearPAD controls the BIOS pad IRQ acknowledgement flag.
        state(cpu)->clear_pad_irq = cpu->r[4] != 0;
        cpu->r[2] = 0;
        return;
    }
    if (table == 0xb0 && operation == 0x35 && cpu->r[4] == 1) {
        // The B0 write wrapper at 0x80080c5c uses handle 1 for terminal output.
        uint32_t address = cpu->r[5], length = cpu->r[6];
        if (guest_phys(address) > GUEST_RAM_BYTES ||
            length > GUEST_RAM_BYTES - guest_phys(address))
            stop(cpu, "invalid terminal write buffer", address);
        const uint8_t *bytes = state(cpu)->mem.ram + guest_phys(address);
        cpu->r[2] = (uint32_t)fwrite(bytes, 1, length, stdout);
        return;
    }
    stop(cpu, "unsupported BIOS call", (table << 8) | operation);
}
void am3d_syscall(CPU *cpu, uint32_t code) { stop(cpu, "unsupported syscall", code); }
void am3d_break(CPU *cpu, uint32_t code) { stop(cpu, "guest break", code); }
void am3d_cop(CPU *cpu, uint32_t word) { stop(cpu, "unsupported instruction", word); }

static int load(Hybrid *host, const char *disc, const char *bios)
{
    uint8_t *exe = NULL;
    size_t size = 0;
    if (resolver_read(NULL, disc, "SLUS_004.91", &exe, &size) != 0)
        return -1;
    const int valid = size == 745472 && memcmp(exe, "PS-X EXE", 8) == 0 &&
        read_le(exe + 0x10, 4) == 0x8007f9f8u &&
        read_le(exe + 0x18, 4) == 0x80010000u &&
        read_le(exe + 0x1c, 4) == size - 0x800;
    if (valid)
        memcpy(host->mem.ram + 0x10000, exe + 0x800, size - 0x800);
    free(exe);
    if (!valid)
        return -1;
    if (resolver_read(NULL, bios, "scph5501.bin", &host->bios, &host->bios_size) != 0 ||
        host->bios_size != 0x80000)
        return -1;
    host->cop0[12] = 0x0000ff01u;
    return 0;
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: am3d_hybrid DISC_DIRECTORY BIOS_DIRECTORY\n");
        return 1;
    }
    Hybrid *host = calloc(1, sizeof *host);
    if (!host)
        return 1;
    if (load(host, argv[1], argv[2]) != 0) {
        fprintf(stderr, "could not resolve the expected owner executable and BIOS\n");
        free(host->bios);
        free(host);
        return 1;
    }
    host->remaining = 50000000;
    if (setjmp(host->stop) == 0)
        am3d_dispatch(&host->cpu, 0x8007f9f8u);
    fprintf(stderr, "baseline incomplete, swaps %zu, no VRAM/display hash\n",
            host->replacement_count);
    free(host->bios);
    free(host);
    return 2;
}
