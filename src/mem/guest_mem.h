#ifndef AM3D_GUEST_MEM_H
#define AM3D_GUEST_MEM_H

#include <stdint.h>
#include <string.h>

typedef uint32_t guest_addr_t;

enum {
    GUEST_RAM_BYTES = 0x200000,
    GUEST_SCRATCH_BYTES = 0x400,
    GUEST_SCRATCH_BASE = 0x1F800000u
};

typedef struct GuestMem {
    uint8_t ram[GUEST_RAM_BYTES];
    uint8_t scratch[GUEST_SCRATCH_BYTES];
} GuestMem;

_Static_assert(sizeof(guest_addr_t) == 4, "guest address is 32 bits");
_Static_assert(sizeof(((GuestMem *)0)->ram) == GUEST_RAM_BYTES, "ram is 2 MB");
_Static_assert(sizeof(((GuestMem *)0)->scratch) == GUEST_SCRATCH_BYTES, "scratchpad is 1 KB");

static inline uint32_t guest_phys(guest_addr_t addr)
{
    return addr & 0x1fffffffu;
}

static inline int guest_in_scratch(guest_addr_t addr)
{
    uint32_t phys = guest_phys(addr);
    return phys >= GUEST_SCRATCH_BASE && phys < GUEST_SCRATCH_BASE + GUEST_SCRATCH_BYTES;
}

static inline uint8_t *guest_ptr(GuestMem *mem, guest_addr_t addr)
{
    uint32_t phys = guest_phys(addr);
    if (guest_in_scratch(addr))
        return mem->scratch + (phys - GUEST_SCRATCH_BASE);
    if (phys < GUEST_RAM_BYTES)
        return mem->ram + phys;
    return 0;
}

static inline uint32_t guest_load_u32(GuestMem *mem, guest_addr_t addr)
{
    uint32_t value = 0;
    uint8_t *p = guest_ptr(mem, addr);
    if (p)
        memcpy(&value, p, 4);
    return value;
}

static inline void guest_store_u32(GuestMem *mem, guest_addr_t addr, uint32_t value)
{
    uint8_t *p = guest_ptr(mem, addr);
    if (p)
        memcpy(p, &value, 4);
}

#define GUEST_PHYS(addr) guest_phys(addr)
#define GUEST_IN_SCRATCH(addr) guest_in_scratch(addr)
#define GUEST_PTR(mem, addr) guest_ptr((mem), (addr))
#define GUEST_LOAD_U32(mem, addr) guest_load_u32((mem), (addr))
#define GUEST_STORE_U32(mem, addr, value) guest_store_u32((mem), (addr), (value))

#endif
