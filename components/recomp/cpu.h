// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef AM3D_RECOMP_PILOT_CPU_H
#define AM3D_RECOMP_PILOT_CPU_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct CPU {
  uint32_t r[32];
  uint32_t hi;
  uint32_t lo;
  uint32_t pc;
  uint32_t resume;
} CPU;
void am3d_step(CPU *c, uint32_t pc);
void am3d_poll_interrupts(CPU *c);
void am3d_dispatch(CPU *c, uint32_t addr);
void am3d_bios(CPU *c, uint32_t table);
void am3d_mult(CPU *c, uint32_t rs, uint32_t rt);
void am3d_multu(CPU *c, uint32_t rs, uint32_t rt);
void am3d_add(CPU *c, int rd, uint32_t rs, uint32_t rt);
void am3d_sub(CPU *c, int rd, uint32_t rs, uint32_t rt);
void am3d_div(CPU *c, uint32_t rs, uint32_t rt);
void am3d_divu(CPU *c, uint32_t rs, uint32_t rt);
void am3d_syscall(CPU *c, uint32_t code);
void am3d_break(CPU *c, uint32_t code);
void am3d_cop(CPU *c, uint32_t word);
uint32_t am3d_lb(CPU *c, uint32_t addr);
uint32_t am3d_lbu(CPU *c, uint32_t addr);
uint32_t am3d_lh(CPU *c, uint32_t addr);
uint32_t am3d_lhu(CPU *c, uint32_t addr);
uint32_t am3d_lw(CPU *c, uint32_t addr);
void am3d_lwl(CPU *c, int rt, uint32_t addr);
void am3d_lwr(CPU *c, int rt, uint32_t addr);
void am3d_sb(CPU *c, uint32_t addr, uint32_t value);
void am3d_sh(CPU *c, uint32_t addr, uint32_t value);
void am3d_sw(CPU *c, uint32_t addr, uint32_t value);
void am3d_swl(CPU *c, int rt, uint32_t addr);
void am3d_swr(CPU *c, int rt, uint32_t addr);
uint32_t am3d_mfc0(CPU *c, int rd);
void am3d_mtc0(CPU *c, int rd, uint32_t value);
void am3d_rfe(CPU *c);
uint32_t am3d_get_hi(CPU *c);
void am3d_set_hi(CPU *c, uint32_t value);
uint32_t am3d_get_lo(CPU *c);
void am3d_set_lo(CPU *c, uint32_t value);
uint32_t am3d_get_fp(CPU *c);
void am3d_set_fp(CPU *c, uint32_t value);
#ifdef __cplusplus
}
#endif
#endif
