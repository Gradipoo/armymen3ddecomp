// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "../platform/gte_projection.hpp"
#include "runtime.hpp"
#include "../platform/gpu_control_write.hpp"
#include "../platform/prompt_words.hpp"

#include <setjmp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

namespace am3d::recomp::detail {

// State and diagnostics shared with the pilot's synthetic and retail drivers.
// Translated code uses cpu.h and host callers use runtime.hpp.
enum { AM3D_RAM = 2 * 1024 * 1024 };
extern int (*resume_hook)(CPU *, uint32_t);
extern uint8_t ram[AM3D_RAM];
extern uint32_t cop2[32];
extern uint32_t cop2c[32];
extern int failures;
extern int64_t steps;
extern int have_jump;
extern int record_on;
extern int override_hits;
extern int unresolved_count;
extern int entered_count;
extern uint32_t entered_addrs[1024];
extern uint32_t stop_caller;
extern uint32_t stop_target;
extern uint32_t snap_pc;
extern uint32_t snap_sp;
extern int rtps_seen;
extern uint32_t rtps_vxy0, rtps_vz0, rtps_sxy2;
extern uint32_t rtps_pass_sxy[4];
extern int rtps_rot0, rtps_tr0, rtps_of0;
extern uint32_t rtps_h, rtps_ofx, rtps_ofy;
extern uint32_t rtps_c0, rtps_c4, rtps_c7;
extern int scratch_on;
extern uint8_t scratch[0x400];
extern uint8_t scratch_kind[0x400];
extern int scratch_captured;
extern int returned_calls;
extern int entry_returned;
extern uint32_t after_epilogue;
extern int reached_24984;
extern uint32_t last_store_addr;
extern int cover_on;
extern uint8_t covered[AM3D_RAM];
extern int strict_missing;
extern uint32_t exception_hook;
extern uint16_t spu_ram[0x40000];
extern uint8_t cd_audio_matrix[4];
extern bool cd_motor_on;
extern uint16_t digital_pad_buttons;
extern bool digital_pad_connected;
extern uint16_t digital_pad2_buttons;
extern bool digital_pad2_connected;
extern uint32_t cd_sectors_read;
extern uint32_t cd_first_read_lba, cd_first_read_address;
extern uint32_t cd_getsector_calls;
extern uint32_t cd_getsector_words;
extern uint32_t cd_readn_first_lba;
extern uint32_t walk_enters;
extern uint32_t walk_fetches;
extern uint32_t wait_enters;
extern uint32_t walk_a0_min;
extern uint32_t walk_a0_max;
extern uint32_t hit_xxx_sprintf;
extern uint32_t hit_loader_jal;
extern bool pad_irq_auto_ack;
extern int hi_defined;
extern int lo_defined;
extern int fp_defined;
extern CPU *active_cpu;
extern int store_count;
extern uint32_t store_addr;
extern uint32_t store_value;
extern int unaligned_lwl_seen;
extern uint32_t unaligned_lwl_addr;
extern uint32_t unaligned_lwl_value;
extern int unaligned_lwr_seen;
extern uint32_t unaligned_lwr_addr;
extern uint32_t unaligned_lwr_value;
extern int unaligned_swl_count;
extern uint32_t unaligned_swl_addr;
extern int unaligned_swr_count;
extern uint32_t unaligned_swr_addr;
extern int slot_watch;
extern int slot_watch_done;
extern int slot_had_actor;
extern int slot_lines;
extern uint32_t slot_clobber_pc;
extern uint32_t slot_clobber_value;
extern uint32_t slot_clobber_width;
extern std::vector<uint32_t> gpu_data_words;
// Filled while RuntimeConfig::record_projections is set. A scene list
// of 256 words or more moves the projections made before it into
// gte_list_projections, which the host takes with that list's words.
extern std::vector<am3d::platform::GteProjection> gte_projections;
extern std::vector<am3d::platform::GteProjection> gte_list_projections;
// Full view with record_projections: each view's scene list, where it
// starts in gpu_data_words, and for view 0 the projections made before it.
struct FullViewList {
  std::size_t gp0_offset = 0;
  std::size_t words = 0;
  int view = -1;
  std::vector<am3d::platform::GteProjection> projections;
};
extern std::vector<FullViewList> full_view_lists;
extern std::vector<platform::GpuControlWrite> gpu_control_words;
// Keyboard prompts (docs/research/re/keyboard-prompts.md). While
// prompt_words_on is set, the text routines record the screen boxes of
// words that name a button. A list sent to the GPU takes the boxes made
// before it into prompt_words_ready, which the host takes for the picture.
// Presentation only: no guest state or time changes.
extern bool prompt_words_on;
extern std::vector<platform::PromptWordBox> prompt_words_ready;
extern int gpu_ctrl_stores;
extern uint32_t timer1_count;
extern int timer1_pair;
extern int timer1_reads;
extern int timer1_matched;
extern int call_depth;
extern uint32_t call_stack[128];
extern int vsync_armed;
extern uint32_t vsync_parent;
extern uint32_t vsync_grand;
extern int vsync_grand_index;
extern int vsync_loop_returns;
extern uint32_t dma2_chcr;
extern int dma2_chcr_busy_reads;
extern uint32_t dma2_madr;
extern uint32_t dma2_bcr;
extern uint32_t dma2_header;
extern uint32_t imask_half;
extern int imask_reads;
extern int imask_stores;
extern uint32_t imask_read_value;
extern uint32_t imask_write_value;
extern uint32_t dicr_word;
extern uint32_t dma6_madr;
extern uint32_t dma6_bcr;
extern uint32_t dma6_chcr;
extern uint32_t dma6_start;
extern int dma6_cleared;
extern int dma6_ram_writes;
extern int reload_seen;
extern uint32_t reload_word;
extern const uint32_t VSYNC_CB_SLOT;
extern int vsync_ticked;
extern int same_hits;
extern uint32_t vsync_cb_word;
extern const char *stop_kind;
extern const char *stop_why;
extern jmp_buf stop_jump;
extern FILE *boundary_fp;
extern int boundary_lines;
void log_boundary(uint32_t addr);
void note_enter(uint32_t addr);
void note_return(uint32_t addr);
void snap_cpu(CPU *c);
void record_unresolved(uint32_t caller, uint32_t target, const char *kind, const char *why);
void mark_covered(uint32_t addr, uint32_t size);
int gpu_data_count();
uint32_t slot_word(void);
uint32_t load_bytes(CPU *c, uint32_t addr, uint32_t size, int sign, const char *op);
void store_bytes(uint32_t addr, uint32_t size, uint32_t value, const char *op);
int quiet_word(uint32_t addr, uint32_t *out);
uint32_t gpr(CPU *c, uint32_t index);
void cop2_ctc2(uint32_t rd, uint32_t value);
uint32_t guest_word(uint32_t addr);
// Runs a guest function at addr with the registers as they are, past the
// host's own hooks. The caller keeps ra.
void guest_call(CPU *c, uint32_t addr);
// The toy mods (toys_guest.cpp). True when it ran the call itself.
bool toys_dispatch(CPU *c, uint32_t addr);
extern int cop_move_n;
uint32_t read32(uint32_t addr);
int map_exe(const char *path, uint32_t load, uint32_t size);
int map_image(const char *path);
uint32_t cop_mfc2(int rt, int rd);
uint32_t cop_mtc2(int rt, int rd);
uint32_t cop_lwc2(int rs, int rt, int off);
uint32_t cop_swc2(int rs, int rt, int off);
uint32_t cop_cfc2(int rt, int rd);
uint32_t cop_ctc2(int rt, int rd);
void cop_gpr_settle(CPU *c);
void print_measure(const char *phase);

} // namespace am3d::recomp::detail
