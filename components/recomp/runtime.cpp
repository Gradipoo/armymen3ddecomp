// SPDX-License-Identifier: GPL-3.0-or-later
#include "runtime_internal.hpp"

#include "cd_track.hpp"
#include "gp0_commands.hpp"
#include "ordering_table.hpp"
#include "spu_mixer.hpp"
#include "full_view.hpp"
#include "big_shoe.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <optional>

namespace am3d::recomp::detail {
uint8_t ram[AM3D_RAM];
uint32_t cop2[32];
uint32_t cop2c[32];
int failures;
int64_t steps;
int have_jump;
int record_on;
int override_hits;
int unresolved_count;
int entered_count;
uint32_t entered_addrs[1024];
uint32_t stop_caller;
uint32_t stop_target;
uint32_t snap_pc, snap_ra, snap_a0, snap_a1, snap_a2, snap_a3;
uint32_t snap_v0, snap_v1, snap_s0, snap_s1, snap_sp;
int rtps_seen;
uint32_t rtps_vxy0, rtps_vz0, rtps_sxy2, rtps_pc;
uint32_t rtps_pass_sxy[4];
int rtps_rot0, rtps_tr0, rtps_of0;
uint32_t rtps_h, rtps_ofx, rtps_ofy;
uint32_t rtps_c0, rtps_c4, rtps_c7;
int scratch_on;
uint8_t scratch[0x400];
/* 0 unknown, 1 retail capture, 2 written during this run. Not the RAM cover map. */
uint8_t scratch_kind[0x400];
int scratch_captured;
int returned_calls;
int entry_returned;
uint32_t after_epilogue;
int reached_24984;
uint32_t last_store_addr;
int cover_on;
uint8_t covered[AM3D_RAM];
int strict_missing;
uint32_t exception_hook;
bool pad_irq_auto_ack;
static uint32_t counter_irq_auto_ack[4];
static uint32_t cop0_status = 0x0000ff01u;
uint16_t spu_ram[0x40000];
static std::array<uint16_t, 0x200 / 2> spu_regs;
static std::array<uint16_t, 32> spu_fifo;
static unsigned spu_fifo_size;
static uint32_t spu_transfer_word;
uint8_t cd_audio_matrix[4];
bool cd_motor_on;
static std::optional<uint32_t> cd_next_lba;
static uint32_t cd_read_result;
uint32_t cd_sectors_read;
uint32_t cd_first_read_lba, cd_first_read_address;
uint32_t cd_getsector_calls;
uint32_t cd_getsector_words;
uint32_t cd_readn_first_lba;
uint32_t walk_enters;
uint32_t walk_fetches;
uint32_t wait_enters;
uint32_t walk_a0_min = 0xffffffffu;
uint32_t walk_a0_max;
uint32_t hit_xxx_sprintf;
uint32_t hit_loader_jal;
enum class EventStatus { free, disabled, active, ready };
struct BiosEvent {
  EventStatus status;
  uint32_t type;
  uint32_t spec;
  uint32_t mode;
  uint32_t callback;
};
static std::array<BiosEvent, 16> bios_events;
static constexpr uint32_t EVENT_HANDLE_BASE = 0xf1000000u;
static constexpr uint32_t EVENT_CALLBACK = 0x1000u;
static constexpr uint32_t EVENT_LATCH = 0x2000u;
enum class CardStatus { inactive, initialized, started, backup_ready };
static CardStatus card_status;
static unsigned card_info_vblanks;
static bool card_dummy_present;
static constexpr uint32_t CARD_IO_EVENT = 0xf0000011u;
static constexpr uint32_t CARD_DEVICE_EVENT = 0xf4000001u;
static constexpr uint32_t CARD_BUSY_WORD = 0x800e3678u;
static constexpr uint32_t CARD_LINK_WORD = 0x800dea08u;
static constexpr uint32_t EVENT_TIMEOUT = 0x100u;
static constexpr uint32_t EVENT_IO = 0x04u;
static constexpr uint32_t EVENT_NEW = 0x2000u;
int hi_defined;
int lo_defined;
int fp_defined;
CPU *active_cpu;
int (*resume_hook)(CPU *, uint32_t);
int store_count;
uint32_t store_addr;
uint32_t store_value;
/* First completed unaligned op in this process. The address is the
   instruction effective address. The value is the register after a load. */
int unaligned_lwl_seen;
uint32_t unaligned_lwl_addr;
uint32_t unaligned_lwl_value;
int unaligned_lwr_seen;
uint32_t unaligned_lwr_addr;
uint32_t unaligned_lwr_value;
int unaligned_swl_count;
uint32_t unaligned_swl_addr;
int unaligned_swr_count;
uint32_t unaligned_swr_addr;
/* Soldier-submit stack slot: sp 0x80010aa4 + 0x70. Trace stays off except the full image. */
int slot_watch;
int slot_watch_done;
int slot_had_actor;
int slot_lines;
uint32_t slot_clobber_pc;
uint32_t slot_clobber_value;
uint32_t slot_clobber_width;
std::vector<uint32_t> gpu_data_words;
std::vector<am3d::platform::GteProjection> gte_projections;
std::vector<am3d::platform::GteProjection> gte_list_projections;
std::vector<FullViewList> full_view_lists;
std::vector<platform::GpuControlWrite> gpu_control_words;
bool prompt_words_on = false;
std::vector<platform::PromptWordBox> prompt_words_ready;
static std::vector<platform::PromptWordBox> prompt_words_pending;
// The large font line being drawn: its words, and the box of the word
// whose letter is being drawn now.
struct PromptLine {
  uint32_t start = 0;
  std::vector<platform::PromptWord> words;
  std::vector<platform::PromptWordBox> boxes;
};
static PromptLine *prompt_line = nullptr;
// The briefing being drawn: the box index of each letter record in a word.
struct PromptBriefing {
  std::vector<std::pair<uint32_t, std::size_t>> letters;
  std::vector<platform::PromptWordBox> boxes;
};
static PromptBriefing *prompt_briefing = nullptr;
static platform::PromptWordBox *prompt_glyph_box = nullptr;
int gpu_ctrl_stores;
static std::optional<uint32_t> gpu_info_latch;
/* GPU status is a host stand-in, not a retail capture. Bit 31 is the published
   even/odd field (1 = odd). Bit 22 stays clear. Bit 26 is the published
   ready-to-receive-command flag. No command has been stored, so the idle GPU
   is ready and that bit is set. Control writes do not change this status
   word. The native startup profile decodes GPU information requests.
   The VSync bne does not test this word.
   Timers 0 through 2 keep 16-bit count, mode and target registers.
   Halfword and word accesses use those 16 bits. ResetRCnt stores 0 to a
   count. SetRCnt stores mode and target. StartRCnt and StopRCnt write
   I_MASK as a word at 0x1f801074.
   Fresh startup starts a virtual display clock in startIntrVSync.
   Captured replays retain the bounded Timer 1 sample and caller checks.
   DMA2 sends linked lists and upload blocks to the ordered GP0 stream.
   Unsupported transfers leave CHCR busy. The ninth busy read stops.
   The original I_MASK fixture stores and reads a full halfword. The
   native interrupt controller uses the 11 physical interrupt lines.
   0x1f8010f0 is the DMA control register. Published bit 27 (0x08000000)
   is the DMA6 OTC master enable. No value was captured. A word load
   returns the stored word. The first read is 0. A word store replaces
   that word and does not set an IRQ flag or call a handler. Byte and
   halfword accesses still stop. The check is the address and the width,
   not pc 0x80087a9c.
   DMA6 MADR at 0x1f8010e0, BCR at 0x1f8010e4, and CHCR at 0x1f8010e8
   each remember one word. A word load returns that word. The first
   read is 0. A word store of 0 leaves CHCR at 0. A manual start
   clears the ordering table backwards through the programmed word count
   before clearing busy. Byte and halfword accesses of
   these three addresses still stop. The check is the address and the
   width, not pc 0x80087ab8. */
static uint32_t gpustat_word = 0x84000000u;
static uint64_t gpu_idle_at;
static const uint32_t GPUSTAT_CMD_READY = 0x04000000u;
static FILE *span_log_fp;
// GTE trace: one id per projected vertex, carried through the screen XY
// FIFO so an SWC2 store names the projection that produced it.
static FILE *gte_trace_fp;
static unsigned gte_trace_list_index;
static uint32_t gte_trace_next_id = 1;
static uint32_t gte_sxy_id[3];
static uint32_t gte_trace_pc;
static bool gte_trace_on();
static bool span_open;
static uint32_t span_index;
static uint64_t span_start_cycles;
static uint64_t span_start_steps;
static uint64_t span_ram_loads;
static uint64_t span_io_loads;
static uint64_t span_gpustat_loads;
static uint64_t span_gte;
static uint64_t span_dma_words;
static uint32_t span_walk;
static uint32_t span_drawsync;
static uint32_t span_drawsync_wait;
static uint32_t span_vsync;
static const uint32_t DMA2_CHCR_BUSY = 0x01000000u;
static const uint32_t DMA2_CHCR_SYNC_MASK = 0x00000600u;
static const uint32_t DMA2_CHCR_SYNC_BLOCK = 0x00000200u;
static const uint32_t DMA2_CHCR_SYNC_LIST = 0x00000400u;
static const uint32_t DMA0_ENABLE = 1u << 3;
static const uint32_t DMA1_ENABLE = 1u << 7;
static const uint32_t DMA2_ENABLE = 1u << 11;
static const uint32_t DMA4_ENABLE = 1u << 19;
static const uint32_t DMA6_MANUAL_START = 0x11000000u;
static const uint32_t DMA6_ENABLE = 0x08000000u;
static const uint32_t IRQ_LINES = 0x07ffu;
static const uint32_t IRQ_VBLANK = 1u;
static const uint32_t IRQ_CD = 1u << 2;
static const uint32_t IRQ_DMA = 1u << 3;
static const uint32_t IRQ_PAD = 1u << 7;
static const uint32_t VBLANK_DISPATCH = 0x80085eb4u;
static const uint32_t DMA_DISPATCH = 0x80085fc8u;
static const uint32_t DMA3_FLAG = 1u << 27;
static const uint32_t TIMER_BASE = 0x1f801100u;
static constexpr uint64_t CYCLES_PER_FRAME = 564480;
static constexpr uint64_t SCANLINES_PER_FRAME = 263;
// Linked-list DMA copies into the GP0 stream in one store. DrawSync at
// 0x80088a38 tests GPUSTAT bit 26 and, while it is clear, waits through
// 0x80088b30. Charge submitted words so that bit can stay clear.
// 96 keeps a 12,730-word Alpine list busy across the next 850k-cycle
// CPU span so DrawSync crosses one VBlank. 128 delayed the first Up
// step by one host frame. A 209-frame hold still drops to scale 0x21
// after the matched first 15 host frames.
static constexpr uint64_t CYCLES_PER_GP0_WORD = 96;
// Pixel data of a CPU to VRAM transfer, by block DMA or inside a linked
// list, is a copy, not drawing. The original frontend uploads its 512 by
// 240 backdrop (61,440 data words) every frame. At 96 cycles per word
// DrawSync waited about ten VBlanks per menu frame and dropped short
// presses. This rate is not measured on retail. Two cycles per word
// puts that upload near a fifth of a frame.
static constexpr uint64_t CYCLES_PER_UPLOAD_WORD = 2;
// CPU time beyond one cycle per instruction. Without it an Alpine game
// loop took 0.81M native cycles and ran every 2 VBlanks. PCSX-Redux takes
// 1.15M and runs every 3. See docs/research/re/cpu-cycle-model.md.
// A data load from main RAM stalls the R3000A. MULT takes 6 to 13 cycles
// and DIV 36 (psx-spx). The scratchpad does not stall.
static constexpr uint64_t CYCLES_PER_RAM_LOAD_STALL = 4;
static constexpr uint64_t CYCLES_MULT_EXTRA = 8;
static constexpr uint64_t CYCLES_DIV_EXTRA = 35;
// Instruction fetch and cache refill, on average, in 32nds of a cycle per
// instruction. Calibrated on the Alpine Up walk of
// build/phase6/retail-final.tsv. Not measured per instruction.
static constexpr uint32_t FETCH_32NDS_PER_INSTRUCTION = 24;
static uint32_t fetch_fraction;
struct RootCounter {
  uint16_t count;
  uint16_t mode;
  uint16_t target;
  uint64_t start;
};
static RootCounter timers[3];
static uint64_t clock_offset;  // CPU cycles beyond one per instruction
// Cycles the clock skipped forward to a wait's end. Not CPU time, so the
// CPU speed does not scale it.
static uint64_t clock_skipped;
// CPU speed in percent of the console's. 100 keeps every charged cycle.
static uint32_t cpu_speed_percent = 100;
static uint64_t clock_now();
static uint64_t next_vblank;
static uint64_t cd_sync_due;
static uint64_t cd_data_due;
static uint8_t cd_mode;
static bool cd_reading;
static bool cd_playing;
// CD-DA as the host hears it. Not visible to the game.
static bool cd_audio_playing;
static uint32_t cd_audio_lba;
static uint32_t cd_audio_frame;
static bool cd_audio_have_sector;
static CdRawSector cd_audio_sector;
static SpuMixer spu_mixer;
static am3d::recomp::HostAudioSink audio_sink;
static void *audio_user;
static uint64_t audio_vblanks;
static bool cd_sector_ready;
static CdRawSector cd_pending_raw;
static uint32_t cd_pending_base;
static uint32_t cd_pending_offset;
static uint32_t cd_pending_length;
static uint32_t cd_dma_bcr;
static bool vsync_dispatching;
static uint32_t int_rp[4];
static const uint32_t DMA_IRQ_FORCE = 1u << 15;
static const uint32_t DMA_IRQ_MASTER_ENABLE = 1u << 23;
static const uint32_t DMA_IRQ_FLAGS = 0x7f000000u;
static const uint32_t DMA_IRQ_MASTER_FLAG = 1u << 31;
static const int TIMER1_READ_CAP = 8;
static const int DMA2_CHCR_READ_CAP = 8;
static const uint32_t VSYNC_BODY = 0x8008549cu;
static const uint32_t VSYNC_FALL = 0x800854e0u;
static const int VSYNC_CALLER_CAP = 4;
uint32_t timer1_count;
int timer1_pair;
int timer1_reads;
int timer1_matched;
uint32_t call_stack[128];
int call_depth;
int vsync_armed;
uint32_t vsync_parent;
uint32_t vsync_grand;
int vsync_grand_index = -1;
int vsync_loop_returns;
uint32_t dma2_chcr;
int dma2_chcr_busy_reads;
uint32_t dma2_madr;
uint32_t dma2_bcr;
uint32_t dma2_header;
// Full view: the view whose ordering table is being sent, or -1.
static int full_view_list = -1;
// The view whose world is being projected in full view, 0 or 1, else -1.
static int full_view_projecting_view = -1;
static uint32_t dma0_madr;
static uint32_t dma0_bcr;
static uint32_t dma0_chcr;
static uint32_t dma1_madr;
static uint32_t dma1_bcr;
static uint32_t dma1_chcr;
static uint32_t dma4_madr;
static uint32_t dma4_bcr;
static uint32_t dma4_chcr;
static uint32_t mdec_status = 0x80040000u;
static uint32_t mdec_control;
static uint32_t mdec_words;
uint32_t imask_half;
int imask_reads;
int imask_stores;
uint32_t imask_read_value;
uint32_t imask_write_value;
uint32_t dicr_word;
static uint32_t irq_status;
uint16_t digital_pad_buttons = 0xffff;
bool digital_pad_connected = true;
uint16_t digital_pad2_buttons = 0xffff;
bool digital_pad2_connected = false;
static std::mutex host_clock_mutex;
static std::condition_variable host_clock_cv;
static unsigned host_vsync_credits;
static bool host_vsync_waiting;
static bool host_pacing_active;
static std::atomic<bool> host_stop{false};
static bool guest_stopped;
struct PadSerial {
  uint16_t control;
  uint16_t mode;
  uint16_t baud;
  uint16_t packet_buttons;
  unsigned phase;
  uint8_t received;
  bool rx_ready;
  bool irq;
  uint64_t ack_at;
  uint64_t ack_until;
};
static PadSerial pad_serial;
static uint32_t dma_interrupt;
uint32_t dma6_madr;
uint32_t dma6_bcr;
uint32_t dma6_chcr;
uint32_t dma6_start;
int dma6_cleared;
int dma6_ram_writes;
int reload_seen;
uint32_t reload_word;
/* VSync callback pointer. VSyncCallback calls the setter with a0 4.
   The setter's base is 0x800b7508, so the slot is 0x800b7518.
   Each entry of FUN_8007d40c gets one original call of that word,
   at the second sample, when the word is still 0x8007cc18.
   A different word is not called. The same-sample count starts
   over on that entry. The wait stops after a few identical samples. */
const uint32_t VSYNC_CB_SLOT = 0x800b7518u;
static const uint32_t VSYNC_CB_BODY = 0x8007cc18u;
static const uint32_t COUNTER3_WAIT = 0x8007d40cu;
static const int COUNTER_SAME_CAP = 4;
int vsync_ticked;
int same_hits;
uint32_t vsync_cb_word;
void record_unresolved(uint32_t caller, uint32_t target, const char *kind, const char *why);
void snap_cpu(CPU *c);
const char *stop_kind = "none";
const char *stop_why = "none";
jmp_buf stop_jump;
static RuntimeConfig config;
static bool gte_trace_on() {
  return gte_trace_fp && gte_trace_list_index >= config.gte_trace_first &&
         gte_trace_list_index < config.gte_trace_first + config.gte_trace_lists;
}

static uint32_t stack_at(int index) {
  if (index < 0 || index >= call_depth || index >= 128) return 0;
  return call_stack[index];
}

static void vsync_loop_stop(CPU *c) {
  if (c) snap_cpu(c);
  fprintf(stderr, "diagnostic vsync-loop caller=0x%08x\n", vsync_parent);
  record_unresolved(c ? c->pc : 0u, vsync_parent, "return", "vsync-loop");
  failures++;
  if (have_jump) longjmp(stop_jump, 1);
}

FILE *boundary_fp;
int boundary_lines;

void log_boundary(uint32_t addr) {
  if (!boundary_fp || boundary_lines >= 500 || !active_cpu) return;
  if (config.boundary_watch && !config.boundary_watch(addr)) return;
  boundary_lines++;
  fprintf(boundary_fp,
          "enter addr=0x%08x depth=%d n=%d a0=0x%08x a1=0x%08x a2=0x%08x a3=0x%08x sp=0x%08x ra=0x%08x\n",
          addr, call_depth, boundary_lines, active_cpu->r[4], active_cpu->r[5],
          active_cpu->r[6], active_cpu->r[7], active_cpu->r[29], active_cpu->r[31]);
  fflush(boundary_fp);
}

void note_enter(uint32_t addr) {
  log_boundary(addr);
  /* A later entry must be allowed to tick once. The count is per entry. */
  if (addr == COUNTER3_WAIT) {
    vsync_ticked = 0;
    same_hits = 0;
  }
  if (call_depth < 128) call_stack[call_depth] = addr;
  call_depth++;
  for (int i = 0; i < entered_count; i++) {
    if (entered_addrs[i] == addr) return;
  }
  if (entered_count < 1024) entered_addrs[entered_count++] = addr;
}

/* A matched VSync wait clears the timer budget on return. The same direct
   caller, still under one frame, stops after a few of its own returns. */
void note_return(uint32_t addr) {
  returned_calls++;
  if (addr == VSYNC_BODY && !host_pacing_active && clock_now() < gpu_idle_at) {
    // Unpaced replays have no host VBlank credit. Finish the GPU budget
    // on this VSync(-1) so DrawSync does not trip vsync-loop.
    clock_skipped += gpu_idle_at - clock_now();
  }
  if (addr == VSYNC_BODY && timer1_matched) {
    timer1_reads = 0;
    timer1_matched = 0;
    uint32_t parent = stack_at(call_depth - 2);
    uint32_t grand = stack_at(call_depth - 3);
    int grand_index = call_depth >= 3 ? call_depth - 3 : -1;
    if (parent != vsync_parent || grand != vsync_grand || grand_index != vsync_grand_index) {
      vsync_parent = parent;
      vsync_grand = grand;
      vsync_grand_index = grand_index;
      vsync_loop_returns = 0;
    }
    vsync_armed = parent != 0u;
  }
  if (vsync_armed && addr == vsync_parent) {
    vsync_armed = 0;
    vsync_loop_returns++;
    if (vsync_loop_returns >= VSYNC_CALLER_CAP) vsync_loop_stop(active_cpu);
  }
  if (vsync_grand_index >= 0 && addr == vsync_grand && call_depth - 1 == vsync_grand_index) {
    vsync_loop_returns = 0;
    vsync_armed = 0;
    vsync_parent = 0;
    vsync_grand = 0;
    vsync_grand_index = -1;
  }
  if (call_depth > 0) call_depth--;
}

void snap_cpu(CPU *c) {
  snap_pc = c->pc;
  snap_ra = c->r[31];
  snap_a0 = c->r[4];
  snap_a1 = c->r[5];
  snap_a2 = c->r[6];
  snap_a3 = c->r[7];
  snap_v0 = c->r[2];
  snap_v1 = c->r[3];
  snap_s0 = c->r[16];
  snap_s1 = c->r[17];
  snap_sp = c->r[29];
}

static void note_fail(const char *kind, uint32_t addr) {
  fprintf(stderr, "diagnostic %s 0x%08x\n", kind, addr);
  if (strict_missing) {
    if (active_cpu) snap_cpu(active_cpu);
    record_unresolved(active_cpu ? active_cpu->pc : 0u, addr, kind, "fail");
  }
  failures++;
  if (have_jump) longjmp(stop_jump, 1);
}

void record_unresolved(uint32_t caller, uint32_t target, const char *kind, const char *why) {
  stop_caller = caller;
  stop_target = target;
  stop_kind = kind;
  stop_why = why;
  unresolved_count++;
  if (!record_on || config.unresolved_path[0] == 0) return;
  FILE *file = fopen(config.unresolved_path, "a");
  if (!file) return;
  fprintf(file, "0x%08x 0x%08x %s\n", caller, target, kind);
  fclose(file);
}

static int phys_of(uint32_t addr, uint32_t size, const char *op) {
  uint32_t phys = addr & 0x1fffffffu;
  if ((size == 4 && (addr & 3u)) || (size == 2 && (addr & 1u)) || phys > AM3D_RAM - size) {
    note_fail(op, addr);
    return -1;
  }
  return (int)phys;
}

static int scratch_off(uint32_t addr, uint32_t size) {
  if (!scratch_on) return -1;
  uint32_t phys = addr & 0x1fffffffu;
  if (phys < 0x1f800000u || phys >= 0x1f800400u) return -1;
  if (phys + size > 0x1f800400u) return -2;
  if ((size == 4u && (addr & 3u)) || (size == 2u && (addr & 1u))) return -2;
  return (int)(phys - 0x1f800000u);
}

void mark_covered(uint32_t addr, uint32_t size) {
  uint32_t phys = addr & 0x1fffffffu;
  if (phys > AM3D_RAM || size > AM3D_RAM - phys) return;
  memset(covered + phys, 1, size);
}

static int span_covered(uint32_t addr, uint32_t size) {
  uint32_t phys = addr & 0x1fffffffu;
  if ((size == 4u && (addr & 3u)) || (size == 2u && (addr & 1u))) return 0;
  if (phys > AM3D_RAM - size) return 0;
  for (uint32_t i = 0; i < size; i++) if (!covered[phys + i]) return 0;
  return 1;
}

static uint32_t first_uncovered(uint32_t addr, uint32_t size) {
  uint32_t phys = addr & 0x1fffffffu;
  if (phys > AM3D_RAM - size) return addr;
  for (uint32_t i = 0; i < size; i++) if (!covered[phys + i]) return addr + i;
  return addr;
}

static void missing_stop(CPU *c, uint32_t addr, const char *kind, const char *why) {
  if (c) snap_cpu(c);
  fprintf(stderr, "diagnostic %s %s 0x%08x pc=0x%08x\n", why, kind, addr, c ? c->pc : 0u);
  record_unresolved(c ? c->pc : 0u, addr, kind, why);
  failures++;
  if (have_jump) longjmp(stop_jump, 1);
}

static int hits_scratch(uint32_t addr, uint32_t size) {
  uint32_t phys = addr & 0x1fffffffu;
  if (size == 0u || phys > 0xffffffffu - size) return 0;
  return phys < 0x1f800400u && phys + size > 0x1f800000u;
}

/* 1: the access sits inside the hardware page. -1: it touches that page
   and is not a clean register access. 0: not I/O. */
static int io_phys(uint32_t addr, uint32_t size, uint32_t *phys_out) {
  uint32_t phys = addr & 0x1fffffffu;
  if (size == 0u || phys > 0xffffffffu - size) return 0;
  uint32_t end = phys + size;
  if (end <= 0x1f801000u || phys >= 0x1f802000u) return 0;
  if (phys < 0x1f801000u || end > 0x1f802000u) return -1;
  if ((size == 4u && (addr & 3u)) || (size == 2u && (addr & 1u))) return -1;
  *phys_out = phys;
  return 1;
}

static void io_stop(CPU *c, uint32_t addr, const char *op, const char *why) {
  missing_stop(c, addr, op, why);
}

static constexpr uint32_t SPU_BASE = 0x1f801c00u;
static constexpr uint32_t SPU_MASTER_LEFT = 0x180u;
static constexpr uint32_t SPU_MASTER_RIGHT = 0x182u;
static constexpr uint32_t SPU_KEY_ON = 0x188u;
static constexpr uint32_t SPU_KEY_OFF = 0x18cu;
static constexpr uint32_t SPU_CD_LEFT = 0x1b0u;
static constexpr uint32_t SPU_CD_RIGHT = 0x1b2u;
static constexpr uint32_t SPU_REVERB_WORK_AREA = 0x1a2u;
static constexpr uint32_t SPU_TRANSFER_ADDRESS = 0x1a6u;
static constexpr uint32_t SPU_TRANSFER_FIFO = 0x1a8u;
static constexpr uint32_t SPU_CONTROL = 0x1aau;
static constexpr uint32_t SPU_TRANSFER_CONTROL = 0x1acu;
static constexpr uint32_t SPU_STATUS = 0x1aeu;
static constexpr uint32_t SPU_LAST_REGISTER = SPU_BASE + 0x1feu;

static bool spu_config_register(uint32_t offset) {
  return offset <= 0x19au || offset == SPU_REVERB_WORK_AREA || offset == SPU_TRANSFER_ADDRESS ||
      offset == SPU_CONTROL || offset == SPU_TRANSFER_CONTROL ||
      (offset >= 0x1b0u && offset <= 0x1b6u) ||
      (offset >= 0x1c0u && offset <= 0x1feu);
}

static bool spu_load(uint32_t offset, uint16_t &value) {
  if (offset == SPU_STATUS) {
    // Manual transfers finish in the host call. Low status bits follow SPUCNT.
    value = spu_regs[SPU_CONTROL / 2u] & 0x3fu;
    return true;
  }
  if (!spu_config_register(offset)) return false;
  value = spu_regs[offset / 2u];
  return true;
}

static bool spu_store(uint32_t offset, uint16_t value) {
  if (offset == SPU_TRANSFER_FIFO) {
    if (spu_fifo_size == spu_fifo.size()) return false;
    spu_fifo[spu_fifo_size++] = value;
    return true;
  }
  if (!spu_config_register(offset)) return false;
  // Key on and key off reach the host mixer as events. The registers
  // still hold what the game wrote.
  if (audio_sink && offset >= SPU_KEY_ON && offset <= SPU_KEY_OFF + 2u) {
    const uint32_t mask = (offset & 2u) != 0u ? uint32_t(value & 0xffu) << 16u : uint32_t(value);
    if (offset < SPU_KEY_OFF) spu_mixer.key_on(mask, spu_regs.data());
    else spu_mixer.key_off(mask);
  }
  if (offset == SPU_TRANSFER_ADDRESS) {
    spu_transfer_word = uint32_t(value) * 4u;
  } else if (offset == SPU_CONTROL) {
    const unsigned transfer_mode = (value >> 4u) & 3u;
    if ((value & 0x40u) != 0u) return false;
    if (transfer_mode == 1u && spu_fifo_size != 0u) {
      if (spu_regs[SPU_TRANSFER_CONTROL / 2u] != 4u) return false;
      for (unsigned index = 0; index < spu_fifo_size; ++index) {
        spu_ram[spu_transfer_word] = spu_fifo[index];
        spu_transfer_word = (spu_transfer_word + 1u) & 0x3ffffu;
      }
      spu_fifo_size = 0;
    }
  }
  spu_regs[offset / 2u] = value;
  return true;
}

static int timer_slot(uint32_t phys, unsigned *timer, unsigned *reg) {
  if (phys < TIMER_BASE || phys > TIMER_BASE + 0x28u) return 0;
  const unsigned off = phys - TIMER_BASE;
  const unsigned index = off / 16u;
  const unsigned field = off % 16u;
  if (index > 2u || field > 8u || (field % 4u) != 0u) return 0;
  *timer = index;
  *reg = field / 4u;
  return 1;
}

static uint64_t clock_now() {
  const uint64_t cpu = uint64_t(steps) + clock_offset;
  return (cpu_speed_percent == 100u ? cpu : cpu * 100u / cpu_speed_percent) + clock_skipped;
}

// CPU time beyond one cycle per instruction. Interrupt handlers stay at one
// cycle per instruction: libpad checks the scanline counter in the VBlank
// handler, and our counter is not aligned to the frame.
static void charge_cpu(uint64_t cycles) {
  if (!vsync_dispatching) clock_offset += cycles;
}

// GTE command cycles from the psx-spx command table, less the issue cycle.
static uint64_t gte_extra_cycles(uint32_t cmd) {
  switch (cmd) {
    case 0x01u: return 14;  // RTPS 15
    case 0x06u: return 7;   // NCLIP 8
    case 0x0cu: return 5;   // OP 6
    case 0x12u: return 7;   // MVMVA 8
    case 0x1eu: return 13;  // NCS 14
    case 0x28u: return 4;   // SQR 5
    case 0x30u: return 22;  // RTPT 23
    case 0x3du: return 4;   // GPF 5
    case 0x3eu: return 4;   // GPL 5
    default: return 0;
  }
}

static void occupy_gpu(uint64_t words, uint64_t upload_words = 0) {
  if (words == 0) return;
  const uint64_t now = clock_now();
  if (now >= gpu_idle_at) gpu_idle_at = now;
  gpu_idle_at += ((words - upload_words) * CYCLES_PER_GP0_WORD +
                  upload_words * CYCLES_PER_UPLOAD_WORD) * 100u / cpu_speed_percent;
  if (span_open) span_dma_words += words;
  if (span_log_fp && words > 16u) {
    fprintf(span_log_fp, "gpu occupy words=%llu now=%llu idle_at=%llu span=%d\n",
            (unsigned long long)words, (unsigned long long)now,
            (unsigned long long)gpu_idle_at, span_open ? 1 : 0);
    fflush(span_log_fp);
  }
}

static uint32_t gpu_status() {
  uint32_t word = gpustat_word;
  if (clock_now() < gpu_idle_at) word &= ~GPUSTAT_CMD_READY;
  return word;
}

static void span_begin() {
  span_open = true;
  span_start_cycles = clock_now();
  span_start_steps = uint64_t(steps);
  span_ram_loads = 0;
  span_io_loads = 0;
  span_gpustat_loads = 0;
  span_gte = 0;
  span_dma_words = 0;
  span_walk = 0;
  span_drawsync = 0;
  span_drawsync_wait = 0;
  span_vsync = 0;
}

static void span_finish() {
  if (!span_open || !span_log_fp) {
    span_open = false;
    return;
  }
  span_index++;
  const uint64_t now = clock_now();
  fprintf(span_log_fp,
          "span n=%u start=%llu cycles=%llu steps=%llu ram_loads=%llu io_loads=%llu "
          "gpustat=%llu gte=%llu dma_words=%llu walk=%u drawsync=%u "
          "drawsync_wait=%u vsync=%u gpu_idle_left=%llu\n",
          span_index, (unsigned long long)span_start_cycles,
          (unsigned long long)(now - span_start_cycles),
          (unsigned long long)(uint64_t(steps) - span_start_steps),
          (unsigned long long)span_ram_loads,
          (unsigned long long)span_io_loads,
          (unsigned long long)span_gpustat_loads,
          (unsigned long long)span_gte,
          (unsigned long long)span_dma_words,
          span_walk, span_drawsync, span_drawsync_wait, span_vsync,
          (unsigned long long)(now < gpu_idle_at ? gpu_idle_at - now : 0));
  fflush(span_log_fp);
  span_open = false;
}

static void update_pad_irq() {
  if (pad_serial.ack_at == 0 || clock_now() < pad_serial.ack_at) return;
  pad_serial.ack_until = pad_serial.ack_at + 100u;
  pad_serial.ack_at = 0;
  if ((pad_serial.control & 0x1000u) != 0u && !pad_serial.irq) {
    pad_serial.irq = true;
    irq_status |= IRQ_PAD;
  }
}

static void pad_exchange(uint8_t sent) {
  if ((pad_serial.control & 1u) == 0u) return;
  uint8_t reply = 0xffu;
  bool ack = false;
  const uint32_t slot = pad_serial.control & 0x2002u;
  const bool connected =
      (slot == 2u && digital_pad_connected) || (slot == 0x2002u && digital_pad2_connected);
  const uint16_t buttons = slot == 0x2002u ? digital_pad2_buttons : digital_pad_buttons;
  if (connected) {
    switch (pad_serial.phase) {
      case 0:
        if (sent == 1u) {
          pad_serial.packet_buttons = buttons;
          pad_serial.phase = 1;
          ack = true;
        }
        break;
      case 1:
        if (sent == 0x42u) {
          reply = 0x41u;
          pad_serial.phase = 2;
          ack = true;
        } else {
          pad_serial.phase = 5;
        }
        break;
      case 2: reply = 0x5au; pad_serial.phase = 3; ack = true; break;
      case 3: reply = uint8_t(pad_serial.packet_buttons); pad_serial.phase = 4; ack = true; break;
      case 4: reply = uint8_t(pad_serial.packet_buttons >> 8u); pad_serial.phase = 5; break;
      default: break;
    }
  }
  pad_serial.received = reply;
  pad_serial.rx_ready = true;
  if (ack) pad_serial.ack_at = clock_now() + 100u;
}

static void pad_set_control(uint16_t value) {
  if ((value & 0x40u) != 0u) {
    pad_serial = {};
    return;
  }
  if (((value ^ pad_serial.control) & 0x2002u) != 0u) {
    pad_serial.phase = 0;
    pad_serial.ack_at = 0;
    pad_serial.ack_until = 0;
  }
  if ((value & 0x10u) != 0u && clock_now() >= pad_serial.ack_until) pad_serial.irq = false;
  pad_serial.control = value & 0x3f2fu;
}

static bool load_pad_serial(uint32_t address, uint32_t size, uint32_t &value) {
  if (address == 0x1f801040u && size == 1u) {
    value = pad_serial.rx_ready ? pad_serial.received : 0xffu;
    pad_serial.rx_ready = false;
    return true;
  }
  if (address == 0x1f801044u && (size == 2u || size == 4u)) {
    value = 5u | (pad_serial.rx_ready ? 2u : 0u) |
        (clock_now() < pad_serial.ack_until ? 0x80u : 0u) | (pad_serial.irq ? 0x200u : 0u);
    return true;
  }
  if (size != 2u) return false;
  switch (address) {
    case 0x1f801048u: value = pad_serial.mode; return true;
    case 0x1f80104au: value = pad_serial.control; return true;
    case 0x1f80104eu: value = pad_serial.baud; return true;
    default: return false;
  }
}

static bool store_pad_serial(uint32_t address, uint32_t size, uint32_t value) {
  if (address == 0x1f801040u && size == 1u) {
    pad_exchange(uint8_t(value));
    return true;
  }
  if (size != 2u) return false;
  switch (address) {
    case 0x1f801048u: pad_serial.mode = uint16_t(value & 0x013fu); return true;
    case 0x1f80104au: pad_set_control(uint16_t(value)); return true;
    case 0x1f80104eu: pad_serial.baud = uint16_t(value); return true;
    default: return false;
  }
}

static uint64_t counter_ticks(unsigned timer, uint16_t mode, uint64_t cycles) {
  if (timer == 1u && (mode & 0x100u) != 0u) {
    return cycles * SCANLINES_PER_FRAME / CYCLES_PER_FRAME;
  }
  if (timer == 2u && (mode & 0x200u) != 0u) return cycles / 8u;
  return cycles;
}

static bool take_host_vsync_credit();

// A volume register in fixed mode holds volume / 2 in bits 14 to 0.
static int32_t fixed_volume(uint16_t value) {
  if ((value & 0x8000u) != 0u) return 0;  // gap: volume sweep is not rendered
  return int32_t(int16_t(uint16_t(value << 1u)));
}

static int16_t clamp_sample(int32_t value) {
  return int16_t(std::clamp(value, -32768, 32767));
}

// One VBlank of host sound: NTSC VBlanks come 60000 / 1001 times a
// second, so the count alternates between 735 and 736 frames.
static void mix_vblank_sound() {
  if (!audio_sink) return;
  const uint64_t rate = am3d::recomp::host_audio_rate;
  const size_t count = size_t((audio_vblanks + 1u) * rate * 1001u / 60000u - audio_vblanks * rate * 1001u / 60000u);
  audio_vblanks++;
  static std::vector<int32_t> mix;
  static std::vector<int16_t> frames;
  mix.assign(count * 2u, 0);
  frames.resize(count * 2u);
  const uint16_t control = spu_regs[SPU_CONTROL / 2u];
  const bool spu_on = (control & 0x8000u) != 0u;
  const bool unmuted = (control & 0x4000u) != 0u;
  if (spu_on) spu_mixer.mix(spu_regs.data(), spu_ram, mix.data(), count);
  // CD-DA enters the SPU mixer through the CD input volume when SPUCNT
  // bit 0 is set. See psx-spx, SPU volume and CD audio input.
  if (cd_audio_playing && spu_on && (control & 1u) != 0u) {
    const int32_t cd_left = int16_t(spu_regs[SPU_CD_LEFT / 2u]);
    const int32_t cd_right = int16_t(spu_regs[SPU_CD_RIGHT / 2u]);
    for (size_t index = 0; index < count && cd_audio_playing; ++index) {
      if (!cd_audio_have_sector) {
        cd_audio_have_sector = read_cd_audio_sector(cd_audio_lba, cd_audio_sector);
        if (!cd_audio_have_sector) {
          cd_audio_playing = false;
          break;
        }
      }
      const uint8_t *bytes = cd_audio_sector.data() + cd_audio_frame * 4u;
      const int32_t left = int16_t(uint16_t(bytes[0] | bytes[1] << 8u));
      const int32_t right = int16_t(uint16_t(bytes[2] | bytes[3] << 8u));
      mix[index * 2u] += left * cd_left >> 15;
      mix[index * 2u + 1u] += right * cd_right >> 15;
      if (++cd_audio_frame == cd_audio_sector.size() / 4u) {
        cd_audio_frame = 0;
        cd_audio_lba++;
        cd_audio_have_sector = false;
      }
    }
  }
  const int32_t master_left = unmuted ? fixed_volume(spu_regs[SPU_MASTER_LEFT / 2u]) : 0;
  const int32_t master_right = unmuted ? fixed_volume(spu_regs[SPU_MASTER_RIGHT / 2u]) : 0;
  for (size_t index = 0; index < count; ++index) {
    frames[index * 2u] = clamp_sample(clamp_sample(mix[index * 2u]) * master_left >> 15);
    frames[index * 2u + 1u] = clamp_sample(clamp_sample(mix[index * 2u + 1u]) * master_right >> 15);
  }
  audio_sink(frames.data(), count, audio_user);
}

static uint32_t clamp_speed(uint32_t percent) {
  return percent < 100u ? 100u : percent > 200u ? 200u : percent;
}

static bool raise_vblank() {
  while (next_vblank != 0 && clock_now() >= next_vblank) {
    if (host_pacing_active && !take_host_vsync_credit()) {
      if (have_jump) longjmp(stop_jump, 1);
      return false;
    }
    next_vblank += CYCLES_PER_FRAME;
    mix_vblank_sound();
    gpustat_word ^= 0x80000000u;
    irq_status |= IRQ_VBLANK;
    if (span_open) span_vsync++;
  }
  return true;
}

static int timer1_load(CPU *c, uint32_t addr, const char *op, uint32_t *out) {
  if (timer1_reads >= TIMER1_READ_CAP) {
    io_stop(c, addr, op, "timer-cap");
    return 0;
  }
  *out = timer1_count & 0xffffu;
  timer1_reads++;
  timer1_pair++;
  if (timer1_pair >= 2) {
    timer1_pair = 0;
    timer1_count = (timer1_count + 1u) & 0xffffu;
  }
  return 1;
}

static int load_timer(CPU *c, uint32_t addr, uint32_t phys, uint32_t size, int sign, const char *op,
                      uint32_t *out) {
  unsigned timer = 0;
  unsigned reg = 0;
  if (!timer_slot(phys, &timer, &reg)) return 0;
  const auto &counter = timers[timer];
  if (reg == 0u) {
    if (next_vblank == 0 && timer == 1u && size == 4u) return timer1_load(c, addr, op, out);
    if (next_vblank == 0) {
      *out = counter.count;
    } else {
      const uint64_t ticks = counter_ticks(timer, counter.mode, clock_now()) -
                             counter_ticks(timer, counter.mode, counter.start);
      const uint32_t period = (counter.mode & 8u) != 0u && counter.target != 0u
          ? counter.target : 0x10000u;
      *out = uint32_t((counter.count + ticks) % period);
    }
  } else {
    *out = reg == 1u ? counter.mode : counter.target;
  }
  if (sign && (*out & 0x8000u)) *out |= 0xffff0000u;
  return 1;
}

static int store_timer(uint32_t phys, uint32_t value) {
  unsigned timer = 0;
  unsigned reg = 0;
  if (!timer_slot(phys, &timer, &reg)) return 0;
  auto &counter = timers[timer];
  if (reg == 2u) {
    counter.target = uint16_t(value);
  } else {
    if (reg == 1u) counter.mode = uint16_t(value);
    counter.count = reg == 0u ? uint16_t(value) : 0;
    counter.start = clock_now();
    if (timer == 1u) {
      timer1_count = counter.count;
      timer1_pair = 0;
    }
  }
  return 1;
}

static bool is_timer_register(uint32_t phys) {
  unsigned timer = 0;
  unsigned reg = 0;
  return timer_slot(phys, &timer, &reg) != 0;
}

static int dma2_chcr_load(CPU *c, uint32_t addr, const char *op, uint32_t *out) {
  if ((dma2_chcr & DMA2_CHCR_BUSY) != 0u) {
    if (dma2_chcr_busy_reads >= DMA2_CHCR_READ_CAP) {
      io_stop(c, addr, op, "dma-cap");
      return 0;
    }
    dma2_chcr_busy_reads++;
  }
  *out = dma2_chcr;
  return 1;
}

int gpu_data_count() {
  return static_cast<int>(gpu_data_words.size());
}

static void latch_gpu_info(uint32_t command) {
  const uint32_t opcode = command >> 24u;
  if (opcode < 0x10u || opcode > 0x1fu) return;

  switch (command & 0x0fu) {
    case 2: case 3: case 4: case 5:
      // These replies need drawing environment state from the GP0 decoder.
      gpu_info_latch.reset();
      break;
    case 7:
      gpu_info_latch = 2; // Retail v2 GPU profile.
      break;
    case 8:
      gpu_info_latch = 0;
      break;
    default:
      break; // No reply. Keep the previous readback value.
  }
}

static void update_dma_irq() {
  const bool previous = (dma_interrupt & DMA_IRQ_MASTER_FLAG) != 0;
  const bool pending = (dma_interrupt & DMA_IRQ_FORCE) != 0 ||
      ((dma_interrupt & DMA_IRQ_MASTER_ENABLE) != 0 && (dma_interrupt & DMA_IRQ_FLAGS) != 0);
  dma_interrupt &= ~DMA_IRQ_MASTER_FLAG;
  if (pending) {
    dma_interrupt |= DMA_IRQ_MASTER_FLAG;
    if (!previous) irq_status |= IRQ_DMA;
  }
}

static void write_dma_interrupt(uint32_t value) {
  const uint32_t flags = dma_interrupt & DMA_IRQ_FLAGS & ~value;
  const uint32_t controls = value & 0x00ff8000u;
  dma_interrupt = (dma_interrupt & DMA_IRQ_MASTER_FLAG) | flags | controls;
  update_dma_irq();
}

static void finish_dma_irq(unsigned channel) {
  if (config.native_interrupts && (dma_interrupt & (1u << (16u + channel))) != 0) {
    dma_interrupt |= 1u << (24u + channel);
    update_dma_irq();
  }
}

static uint32_t dma_ram_word(size_t index) {
  const uint8_t *bytes = ram + index * 4u;
  return uint32_t(bytes[0]) | (uint32_t(bytes[1]) << 8u) |
         (uint32_t(bytes[2]) << 16u) | (uint32_t(bytes[3]) << 24u);
}

static void store_mdec_control(uint32_t value) {
  mdec_control = value;
  if ((value & 0x80000000u) != 0u) mdec_status = 0x80040000u;
}

static void dma0_chcr_store(uint32_t value) {
  dma0_chcr = value;
  if ((value & DMA2_CHCR_BUSY) == 0u || (value & 1u) == 0u) return;
  if ((value & DMA2_CHCR_SYNC_MASK) != DMA2_CHCR_SYNC_BLOCK || (value & 0x102u) != 0u) return;
  const uint32_t phys = dma0_madr & 0x1fffffffu;
  const uint32_t block_words = dma0_bcr & 0xffffu;
  const uint32_t encoded_blocks = dma0_bcr >> 16u;
  if ((dicr_word & DMA0_ENABLE) == 0u || (dma0_madr & 3u) != 0u || phys >= AM3D_RAM ||
      block_words == 0u) {
    return;
  }
  const uint32_t blocks = encoded_blocks == 0u ? 0x10000u : encoded_blocks;
  const uint32_t words = blocks * block_words;
  if (words > (AM3D_RAM - phys) / 4u) return;
  mdec_words += words;
  dma0_madr = phys + words * 4u;
  dma0_bcr = block_words;
  dma0_chcr = value & ~DMA2_CHCR_BUSY;
  finish_dma_irq(0);
}

static void dma1_chcr_store(uint32_t value) {
  dma1_chcr = value;
  if ((value & DMA2_CHCR_BUSY) == 0u || (value & 1u) != 0u) return;
  if ((value & DMA2_CHCR_SYNC_MASK) != DMA2_CHCR_SYNC_BLOCK || (value & 0x102u) != 0u) return;
  const uint32_t phys = dma1_madr & 0x1fffffffu;
  const uint32_t block_words = dma1_bcr & 0xffffu;
  const uint32_t encoded_blocks = dma1_bcr >> 16u;
  if ((dicr_word & DMA1_ENABLE) == 0u || (dma1_madr & 3u) != 0u || phys >= AM3D_RAM ||
      block_words == 0u) {
    return;
  }
  const uint32_t blocks = encoded_blocks == 0u ? 0x10000u : encoded_blocks;
  const uint32_t words = blocks * block_words;
  if (words > (AM3D_RAM - phys) / 4u) return;
  std::memset(ram + phys, 0, words * 4u);
  mark_covered(phys, words * 4u);
  dma1_madr = phys + words * 4u;
  dma1_bcr = block_words;
  dma1_chcr = value & ~DMA2_CHCR_BUSY;
  finish_dma_irq(1);
}

static void dma4_chcr_store(uint32_t value) {
  dma4_chcr = value;
  if ((value & DMA2_CHCR_BUSY) == 0u) return;
  if ((value & DMA2_CHCR_SYNC_MASK) != DMA2_CHCR_SYNC_BLOCK || (value & 0x102u) != 0u) return;
  const uint32_t phys = dma4_madr & 0x1fffffffu;
  const uint32_t block_words = dma4_bcr & 0xffffu;
  const uint32_t encoded_blocks = dma4_bcr >> 16u;
  if ((dicr_word & DMA4_ENABLE) == 0u || (dma4_madr & 3u) != 0u || phys >= AM3D_RAM ||
      block_words == 0u) {
    return;
  }
  const uint32_t blocks = encoded_blocks == 0u ? 0x10000u : encoded_blocks;
  const uint32_t words = blocks * block_words;
  if (words > (AM3D_RAM - phys) / 4u) return;
  const bool to_ram = (value & 1u) == 0u;
  for (uint32_t index = 0; index < words; ++index) {
    const uint32_t dest = phys + index * 4u;
    const uint32_t lo = spu_transfer_word;
    const uint32_t hi = (spu_transfer_word + 1u) & 0x3ffffu;
    if (to_ram) {
      const uint32_t sample = uint32_t(spu_ram[lo]) | (uint32_t(spu_ram[hi]) << 16u);
      ram[dest] = uint8_t(sample);
      ram[dest + 1u] = uint8_t(sample >> 8u);
      ram[dest + 2u] = uint8_t(sample >> 16u);
      ram[dest + 3u] = uint8_t(sample >> 24u);
    } else {
      const uint32_t sample = dma_ram_word(dest / 4u);
      spu_ram[lo] = uint16_t(sample);
      spu_ram[hi] = uint16_t(sample >> 16u);
    }
    spu_transfer_word = (spu_transfer_word + 2u) & 0x3ffffu;
  }
  if (to_ram) mark_covered(phys, words * 4u);
  dma4_madr = phys + words * 4u;
  dma4_bcr = block_words;
  dma4_chcr = value & ~DMA2_CHCR_BUSY;
  finish_dma_irq(4);
}

static bool upload_dma2_blocks(uint32_t address) {
  const uint32_t block_words = dma2_bcr & 0xffffu;
  const uint32_t encoded_blocks = dma2_bcr >> 16u;
  if (block_words == 0u || block_words > 16u || (dicr_word & DMA2_ENABLE) == 0u) return false;
  const uint32_t blocks = encoded_blocks == 0u ? 0x10000u : encoded_blocks;
  const uint32_t words = blocks * block_words;
  if (words > (AM3D_RAM - address) / 4u) return false;
  gpu_info_latch.reset();
  gpu_data_words.reserve(gpu_data_words.size() + words);
  for (uint32_t index = 0; index < words; ++index) {
    gpu_data_words.push_back(dma_ram_word(address / 4u + index));
  }
  // A block transfer carries LoadImage pixel data, so it moves at the
  // copy rate.
  occupy_gpu(words, words);
  dma2_madr = address + words * 4u;
  dma2_bcr = block_words;
  return true;
}

static void dma2_chcr_store(uint32_t value) {
  dma2_chcr = value;
  dma2_chcr_busy_reads = 0;
  if ((value & DMA2_CHCR_BUSY) == 0u || (value & 1u) == 0u) return;
  const uint32_t mode = value & DMA2_CHCR_SYNC_MASK;
  const uint32_t phys = dma2_madr & 0x1fffffffu;
  if ((dma2_madr & 3u) != 0u || phys > (uint32_t)AM3D_RAM - 4u) return;
  if (mode == DMA2_CHCR_SYNC_BLOCK && config.native_libgpu) {
    if ((value & 0x102u) != 0u || !upload_dma2_blocks(phys)) return;
  } else if (mode == DMA2_CHCR_SYNC_LIST) {
    dma2_header = dma_ram_word(phys / 4u);
    std::vector<uint32_t> payload;
    if (!am3d::platform::read_ordering_table(phys, AM3D_RAM / 4u, dma_ram_word, payload)) return;
    if (gte_trace_fp) {
      // A list closes the projections before it. Log its packets so the
      // trace can map packet words back to projections.
      if (gte_trace_on()) {
        fprintf(gte_trace_fp, "L %u %08x %zu\n", gte_trace_list_index, phys, payload.size());
        uint32_t link = phys;
        for (unsigned nodes = 0; nodes < 65536u; ++nodes) {
          const uint32_t tag = dma_ram_word(link / 4u);
          const uint32_t count = tag >> 24;
          if (count) fprintf(gte_trace_fp, "N %08x %u\n", link, count);
          const uint32_t next = tag & 0x00ffffffu;
          if (next == 0x00ffffffu || next / 4u >= AM3D_RAM / 4u) break;
          link = next;
        }
      }
      ++gte_trace_list_index;
      fflush(gte_trace_fp);
    }
    if (config.record_projections && payload.size() >= 256u && full_view_list >= 0) {
      // Full view: a picture is two lists, and the game projects the next
      // picture before the second, so only view 0's list ends a picture.
      FullViewList list{gpu_data_words.size(), payload.size(), full_view_list, {}};
      if (full_view_list == 0) {
        list.projections.swap(gte_projections);
        gte_projections.clear();
      }
      full_view_lists.push_back(std::move(list));
    } else if (config.record_projections && payload.size() >= 256u) {
      // The game projects frame N+1 after it sends list N and before the
      // next VBlank, so the projections that belong to a scene list are
      // the ones before its submission.
      gte_list_projections.swap(gte_projections);
      gte_projections.clear();
    }
    if (!payload.empty()) gpu_info_latch.reset();
    if (!prompt_words_pending.empty()) {
      prompt_words_ready.insert(prompt_words_ready.end(), prompt_words_pending.begin(),
                                prompt_words_pending.end());
      prompt_words_pending.clear();
    }
    // The other player's view keeps its words and GPU time, so both
    // peers stay in step, but draws nothing here.
    if (config.full_view && config.shown_view >= 0 && full_view_list >= 0 &&
        full_view_list != config.shown_view)
      am3d::recomp::detail::hide_drawing(payload);
    gpu_data_words.insert(gpu_data_words.end(), payload.begin(), payload.end());
    occupy_gpu(payload.size(),
               am3d::platform::gp0_upload_data_words(payload.data(), payload.size()));
  } else {
    return;
  }
  dma2_chcr = value & ~DMA2_CHCR_BUSY;
  finish_dma_irq(2);
}

static uint32_t dma6_word_count(uint32_t count) {
  const uint32_t words = count & 0xffffu;
  return words == 0u ? 0x10000u : words;
}

static bool clear_reverse_ordering_table(uint32_t address, uint32_t words) {
  const uint32_t last = address & 0x1fffffffu;
  if ((last & 3u) != 0u || last > AM3D_RAM - 4u || words > last / 4u + 1u) return false;
  const uint32_t first = last - (words - 1u) * 4u;
  for (uint32_t i = 0; i < words; ++i) {
    uint32_t addr = last - i * 4u;
    uint32_t link = addr == first ? am3d::platform::ordering_table_end : addr - 4u;
    for (unsigned byte = 0; byte < 4; ++byte) {
      ram[addr + byte] = (uint8_t)(link >> (byte * 8u));
    }
  }
  mark_covered(first, words * 4u);
  return true;
}

static void dma6_chcr_store(uint32_t value) {
  dma6_chcr = value;
  if ((value & DMA6_MANUAL_START) != DMA6_MANUAL_START || (dicr_word & DMA6_ENABLE) == 0u) return;
  dma6_start = value;
  dma6_cleared = 0;
  const uint32_t words = dma6_word_count(dma6_bcr);
  if (!clear_reverse_ordering_table(dma6_madr, words)) return;
  dma6_ram_writes += (int)words;
  dma6_chcr &= ~DMA2_CHCR_BUSY;
  dma6_cleared = 1;
  finish_dma_irq(6);
}

static int deny_missing(CPU *c, uint32_t addr, uint32_t size, const char *op) {
  if (!strict_missing) return 0;
  if (hits_scratch(addr, size)) {
    if (!scratch_on) {
      missing_stop(c, addr, "scratch", "scratchpad");
      return 1;
    }
    return 0;
  }
  uint32_t phys = addr & 0x1fffffffu;
  if (size == 0u || size > (uint32_t)AM3D_RAM || phys > (uint32_t)AM3D_RAM - size) {
    missing_stop(c, addr, "outside", "outside");
    return 1;
  }
  return 0;
}

static void uncovered_load(CPU *c, uint32_t addr, const char *op) {
  snap_cpu(c);
  fprintf(stderr, "diagnostic uncovered %s 0x%08x pc=0x%08x\n", op, addr, c->pc);
  record_unresolved(c->pc, addr, op, "uncovered");
  failures++;
  if (have_jump) longjmp(stop_jump, 1);
}

static uint32_t scratch_byte_addr(uint32_t addr, int pad, uint32_t index) {
  uint32_t seg = addr & 0xe0000000u;
  return seg | (0x1f800000u + (uint32_t)pad + index);
}

static void note_store(uint32_t addr, uint32_t value) {
  if (!strict_missing) return;
  if (store_count == 0) {
    store_addr = addr;
    store_value = value;
  }
  last_store_addr = addr;
  store_count++;
}

static int slot_overlap(uint32_t addr, uint32_t size) {
  uint32_t phys = addr & 0x1fffffffu;
  const uint32_t slot = 0x00010b14u;
  if (size == 0u || phys > 0xffffffffu - size) return 0;
  return phys < slot + 4u && slot < phys + size;
}

uint32_t slot_word(void) {
  const uint32_t slot = 0x00010b14u;
  return (uint32_t)ram[slot] | ((uint32_t)ram[slot + 1] << 8) |
         ((uint32_t)ram[slot + 2] << 16) | ((uint32_t)ram[slot + 3] << 24);
}

static void trace_slot(uint32_t addr, uint32_t size, uint32_t value, const char *op) {
  if (!slot_watch || slot_watch_done || !slot_overlap(addr, size)) return;
  uint32_t word = slot_word();
  if (word == 0x80139f54u) slot_had_actor = 1;
  if (!slot_had_actor) return;
  uint32_t pc = active_cpu ? active_cpu->pc : 0u;
  uint32_t insn = 0u;
  uint32_t ip = pc & 0x1fffffffu;
  if (ip <= (uint32_t)AM3D_RAM - 4u) {
    insn = (uint32_t)ram[ip] | ((uint32_t)ram[ip + 1] << 8) |
           ((uint32_t)ram[ip + 2] << 16) | ((uint32_t)ram[ip + 3] << 24);
  }
  uint32_t rs = (insn >> 21) & 31u;
  uint32_t rt = (insn >> 16) & 31u;
  int32_t imm = (int16_t)(insn & 0xffffu);
  uint32_t rs_val = (active_cpu && rs != 0u) ? active_cpu->r[rs] : 0u;
  uint32_t rt_val = (active_cpu && rt != 0u) ? active_cpu->r[rt] : 0u;
  uint32_t sp = active_cpu ? active_cpu->r[29] : 0u;
  uint32_t ra = active_cpu ? active_cpu->r[31] : 0u;
  fprintf(stderr,
          "slot pc=0x%08x insn=0x%08x op=%s width=%u addr=0x%08x value=0x%08x word=0x%08x rs=%u rs_val=0x%08x rt=%u rt_val=0x%08x imm=%d sp=0x%08x ra=0x%08x\n",
          pc, insn, op, size, addr, value, word, rs, rs_val, rt, rt_val, (int)imm, sp, ra);
  slot_lines++;
  if (word != 0x80139f54u) {
    slot_clobber_pc = pc;
    slot_clobber_value = value;
    slot_clobber_width = size;
    slot_watch_done = 1;
  }
}

uint32_t load_bytes(CPU *c, uint32_t addr, uint32_t size, int sign, const char *op) {
  uint32_t iophys = 0;
  int io = io_phys(addr, size, &iophys);
  if (io != 0) {
    if (io < 0) { io_stop(c, addr, op, "unimplemented"); return 0; }
    uint32_t value = 0;
    if (config.retail_startup && load_pad_serial(iophys, size, value)) {
      const uint32_t sign_bit = 1u << (size * 8u - 1u);
      return sign && size < 4u && (value & sign_bit) ? value | ~(sign_bit * 2u - 1u) : value;
    }
    if (config.retail_startup && size == 2u && iophys >= SPU_BASE && iophys <= SPU_LAST_REGISTER) {
      uint16_t sample;
      if (spu_load(iophys - SPU_BASE, sample)) {
        return sign && (sample & 0x8000u) ? 0xffff0000u | sample : sample;
      }
    }
    if (config.retail_startup && config.native_libgpu && size == 4u &&
        iophys == 0x1f801810u && gpu_info_latch) value = *gpu_info_latch;
    else if (size == 4u && iophys == 0x1f801814u) {
      if (span_open) span_gpustat_loads++;
      value = gpu_status();
    }
    else if (size == 4u && iophys == 0x1f801820u) value = 0;
    else if (size == 4u && iophys == 0x1f801824u) value = mdec_status;
    else if ((size == 2u || size == 4u) && is_timer_register(iophys)) {
      if (!load_timer(c, addr, iophys, size, sign, op, &value)) return 0;
    } else if (size == 4u && iophys == 0x1f801080u) {
      value = dma0_madr;
    } else if (size == 4u && iophys == 0x1f801084u) {
      value = dma0_bcr;
    } else if (size == 4u && iophys == 0x1f801088u) {
      value = dma0_chcr;
    } else if (size == 4u && iophys == 0x1f801090u) {
      value = dma1_madr;
    } else if (size == 4u && iophys == 0x1f801094u) {
      value = dma1_bcr;
    } else if (size == 4u && iophys == 0x1f801098u) {
      value = dma1_chcr;
    } else if (size == 4u && iophys == 0x1f8010a8u) {
      if (!dma2_chcr_load(c, addr, op, &value)) return 0;
    } else if (size == 4u && iophys == 0x1f8010a0u) {
      value = dma2_madr;
    } else if (size == 4u && iophys == 0x1f8010a4u) {
      value = dma2_bcr;
    } else if (size == 4u && iophys == 0x1f8010c0u) {
      value = dma4_madr;
    } else if (size == 4u && iophys == 0x1f8010c4u) {
      value = dma4_bcr;
    } else if (size == 4u && iophys == 0x1f8010c8u) {
      value = dma4_chcr;
    } else if (config.native_interrupts && (size == 2u || size == 4u) && iophys == 0x1f801070u) {
      value = irq_status;
    } else if ((size == 2u || size == 4u) && iophys == 0x1f801074u) {
      value = imask_half & 0xffffu;
      if (imask_reads == 0) imask_read_value = value;
      imask_reads++;
      if (sign && (value & 0x8000u)) value |= 0xffff0000u;
    } else if (config.native_interrupts && size == 4u && iophys == 0x1f8010f4u) {
      value = dma_interrupt;
    } else if (size == 4u && iophys == 0x1f8010f0u) {
      value = dicr_word;
    } else if (size == 4u && iophys == 0x1f8010e0u) {
      value = dma6_madr;
    } else if (size == 4u && iophys == 0x1f8010e4u) {
      value = dma6_bcr;
    } else if (size == 4u && iophys == 0x1f8010e8u) {
      value = dma6_chcr;
    } else {
      io_stop(c, addr, op, "unimplemented");
      return 0;
    }
    if (span_open) span_io_loads++;
    return value;
  }
  if (deny_missing(c, addr, size, op)) return 0;
  int pad = scratch_off(addr, size);
  const uint8_t *src = ram;
  int off;
  if (pad == -2) { note_fail(op, addr); return 0; }
  if (pad >= 0) {
    for (uint32_t i = 0; i < size; i++) {
      if (scratch_kind[pad + i] == 0) {
        missing_stop(c, scratch_byte_addr(addr, pad, i), op, "scratchpad");
        return 0;
      }
    }
    src = scratch;
    off = pad;
  } else {
    if (cover_on && !span_covered(addr, size)) {
      uncovered_load(c, first_uncovered(addr, size), op);
      return 0;
    }
    off = phys_of(addr, size, op);
    if (off < 0) return 0;
  }
  uint32_t value = 0;
  for (uint32_t i = 0; i < size; i++) value |= (uint32_t)src[off + i] << (8u * i);
  if (sign && size < 4 && (value & (1u << (size * 8 - 1))))
    value |= 0xffffffffu << (size * 8);
  if (pad < 0) {
    charge_cpu(CYCLES_PER_RAM_LOAD_STALL);
    if (span_open) span_ram_loads++;
  }
  return value;
}

void store_bytes(uint32_t addr, uint32_t size, uint32_t value, const char *op) {
  uint32_t iophys = 0;
  int io = io_phys(addr, size, &iophys);
  if (io != 0) {
    if (io < 0) { io_stop(active_cpu, addr, op, "unimplemented"); return; }
    if (config.retail_startup && store_pad_serial(iophys, size, value)) {
      note_store(addr, value);
      return;
    }
    if (config.retail_startup && size == 2u && iophys >= SPU_BASE && iophys <= SPU_LAST_REGISTER &&
        spu_store(iophys - SPU_BASE, uint16_t(value))) {
      note_store(addr, uint16_t(value));
      return;
    }
    if (size == 4u && iophys == 0x1f801810u) {
      // A new GP0 command may start a VRAM read, which needs the decoder.
      gpu_info_latch.reset();
      gpu_data_words.push_back(value);
      occupy_gpu(1);
      note_store(addr, value);
      return;
    }
    if (size == 4u && iophys == 0x1f801814u) {
      if (config.retail_startup && config.native_libgpu) latch_gpu_info(value);
      if (config.trace_gpu_display && (value >> 24u) <= 8u) {
        gpu_control_words.push_back({gpu_data_words.size(), value});
      }
      gpu_ctrl_stores++;
      note_store(addr, value);
      return;
    }
    if (size == 4u && iophys == 0x1f801820u) {
      note_store(addr, value);
      return;
    }
    if (size == 4u && iophys == 0x1f801824u) {
      store_mdec_control(value);
      note_store(addr, value);
      return;
    }
    if ((size == 2u || size == 4u) && store_timer(iophys, value)) {
      note_store(addr, value);
      return;
    }
    if (size == 4u && iophys == 0x1f801080u) {
      dma0_madr = value;
      note_store(addr, value);
      return;
    }
    if (size == 4u && iophys == 0x1f801084u) {
      dma0_bcr = value;
      note_store(addr, value);
      return;
    }
    if (size == 4u && iophys == 0x1f801088u) {
      dma0_chcr_store(value);
      note_store(addr, value);
      return;
    }
    if (size == 4u && iophys == 0x1f801090u) {
      dma1_madr = value;
      note_store(addr, value);
      return;
    }
    if (size == 4u && iophys == 0x1f801094u) {
      dma1_bcr = value;
      note_store(addr, value);
      return;
    }
    if (size == 4u && iophys == 0x1f801098u) {
      dma1_chcr_store(value);
      note_store(addr, value);
      return;
    }
    if (size == 4u && iophys == 0x1f8010a8u) {
      dma2_chcr_store(value);
      note_store(addr, value);
      return;
    }
    if (size == 4u && iophys == 0x1f8010a0u) {
      dma2_madr = value;
      note_store(addr, value);
      return;
    }
    if (size == 4u && iophys == 0x1f8010a4u) {
      dma2_bcr = value;
      note_store(addr, value);
      return;
    }
    if (size == 4u && iophys == 0x1f8010c0u) {
      dma4_madr = value;
      note_store(addr, value);
      return;
    }
    if (size == 4u && iophys == 0x1f8010c4u) {
      dma4_bcr = value;
      note_store(addr, value);
      return;
    }
    if (size == 4u && iophys == 0x1f8010c8u) {
      dma4_chcr_store(value);
      note_store(addr, value);
      return;
    }
    if (config.native_interrupts && (size == 2u || size == 4u) && iophys == 0x1f801070u) {
      irq_status &= value;
      note_store(addr, value);
      return;
    }
    if ((size == 2u || size == 4u) && iophys == 0x1f801074u) {
      imask_half = value & (config.native_interrupts ? IRQ_LINES : 0xffffu);
      if (imask_stores == 0) imask_write_value = imask_half;
      imask_stores++;
      note_store(addr, imask_half);
      return;
    }
    if (config.native_interrupts && size == 4u && iophys == 0x1f8010f4u) {
      write_dma_interrupt(value);
      note_store(addr, value);
      return;
    }
    if (size == 4u && iophys == 0x1f8010f0u) {
      dicr_word = value;
      note_store(addr, value);
      return;
    }
    if (size == 4u && iophys == 0x1f8010e0u) {
      dma6_madr = value;
      note_store(addr, value);
      return;
    }
    if (size == 4u && iophys == 0x1f8010e4u) {
      dma6_bcr = value;
      note_store(addr, value);
      return;
    }
    if (size == 4u && iophys == 0x1f8010e8u) {
      dma6_chcr_store(value);
      note_store(addr, value);
      return;
    }
    io_stop(active_cpu, addr, op, "unimplemented");
    return;
  }
  if (deny_missing(active_cpu, addr, size, op)) return;
  int pad = scratch_off(addr, size);
  uint8_t *dst = ram;
  int off;
  if (pad == -2) { note_fail(op, addr); return; }
  if (pad >= 0) { dst = scratch; off = pad; }
  else {
    off = phys_of(addr, size, op);
    if (off < 0) return;
  }
  for (uint32_t i = 0; i < size; i++) dst[off + i] = (uint8_t)(value >> (8u * i));
  if (pad >= 0) {
    for (uint32_t i = 0; i < size; i++) scratch_kind[off + i] = 2;
  } else if (cover_on) {
    mark_covered(addr, size);
  }
  note_store(addr, value);
  trace_slot(addr, size, value, op);
}

int quiet_word(uint32_t addr, uint32_t *out) {
  uint32_t phys = addr & 0x1fffffffu;
  if ((addr & 3u) || phys > AM3D_RAM - 4u) return 0;
  *out = (uint32_t)ram[phys] | ((uint32_t)ram[phys + 1] << 8) |
         ((uint32_t)ram[phys + 2] << 16) | ((uint32_t)ram[phys + 3] << 24);
  return 1;
}

uint32_t gpr(CPU *c, uint32_t index) {
  return index == 0 ? 0u : c->r[index];
}

static void flag_set(uint32_t bit);
static void flag_finish(void);

/* NCLIP clears FLAG like every GTE command. MAC0 keeps the low 32 bits
   and FLAG bits 16 and 15 record a positive or negative overflow. */
static void nclip_run(void) {
  cop2c[31] = 0;
  int32_t sx0 = (int16_t)cop2[12];
  int32_t sy0 = (int16_t)(cop2[12] >> 16);
  int32_t sx1 = (int16_t)cop2[13];
  int32_t sy1 = (int16_t)(cop2[13] >> 16);
  int32_t sx2 = (int16_t)cop2[14];
  int32_t sy2 = (int16_t)(cop2[14] >> 16);
  int64_t mac = (int64_t)sx0 * sy1 + (int64_t)sx1 * sy2 + (int64_t)sx2 * sy0
              - (int64_t)sx0 * sy2 - (int64_t)sx1 * sy0 - (int64_t)sx2 * sy1;
  if (mac > 2147483647LL) flag_set(16);
  if (mac < -2147483648LL) flag_set(15);
  cop2[24] = (uint32_t)mac;
  flag_finish();
}

static int ctrl_half(uint32_t rd) {
  return rd == 4u || rd == 12u || rd == 20u || rd == 26u || rd == 27u ||
         rd == 29u || rd == 30u;
}

void cop2_ctc2(uint32_t rd, uint32_t value) {
  if (ctrl_half(rd)) value = (uint32_t)(int32_t)(int16_t)value;
  if (rd == 31u) {
    value &= 0x7ffff000u;
    if (value & 0x7f87e000u) value |= 0x80000000u;
  }
  cop2c[rd] = value;
}

/* A result count is always at least one. Zero marks an empty stage. */
static uint32_t lzcr_pipeline[3];

static void lzcr_tick(void) {
  if (lzcr_pipeline[2] != 0u) cop2[31] = lzcr_pipeline[2];
  lzcr_pipeline[2] = lzcr_pipeline[1];
  lzcr_pipeline[1] = lzcr_pipeline[0];
  lzcr_pipeline[0] = 0u;
}

static uint32_t count_leading_zeroes(uint32_t bits) {
  uint32_t count = 0;
  for (uint32_t mask = 0x80000000u; mask != 0u && (bits & mask) == 0u; mask >>= 1) {
    ++count;
  }
  return count;
}

/* GTE data register widths, from the psx-spx GTE register list.
   VZ0-VZ2 and IR0-IR3 hold a signed halfword. OTZ and SZ0-SZ3 hold an
   unsigned halfword. A move or lwc2 keeps only those 16 bits, so a read
   returns the sign or zero extension. The hand-written packet builder at
   0x8006f19c moves whole words into SZ1-SZ3 and sorts by the largest one.
   The upper half would put its ordering table index past the table. */
static bool cop2_signed_half(uint32_t rd) {
  return rd == 1u || rd == 3u || rd == 5u || (rd >= 8u && rd <= 11u);
}

static bool cop2_unsigned_half(uint32_t rd) {
  return rd == 7u || (rd >= 16u && rd <= 19u);
}

static int32_t orgb_channel(uint32_t ir) {
  return std::clamp((int32_t)(int16_t)ir >> 7, 0, 0x1f);
}

/* SXYP reads SXY2. IRGB and ORGB both read IR1-IR3 divided by 0x80,
   saturated to five bits. */
static uint32_t cop2_read_data(uint32_t rd) {
  if (rd == 15u) return cop2[14];
  if (rd == 28u || rd == 29u) {
    return (uint32_t)(orgb_channel(cop2[9]) | (orgb_channel(cop2[10]) << 5) |
                      (orgb_channel(cop2[11]) << 10));
  }
  return cop2[rd];
}

static void cop2_write_data(uint32_t rd, uint32_t value) {
  if (rd == 29u || rd == 31u) return; /* ORGB and LZCR are read-only. */
  if (cop2_signed_half(rd)) value = (uint32_t)(int32_t)(int16_t)value;
  if (cop2_unsigned_half(rd)) value &= 0xffffu;
  if (rd == 15u) {
    /* A write to SXYP pushes the screen XY FIFO. */
    cop2[12] = cop2[13];
    cop2[13] = cop2[14];
    cop2[14] = value;
    gte_sxy_id[0] = gte_sxy_id[1];
    gte_sxy_id[1] = gte_sxy_id[2];
    gte_sxy_id[2] = 0;
  }
  if (rd >= 12u && rd <= 14u) gte_sxy_id[rd - 12u] = 0;
  if (rd == 28u) {
    /* IRGB expands three 5-bit fields into IR1-IR3. */
    value &= 0x7fffu;
    cop2[9] = (value & 0x1fu) << 7;
    cop2[10] = ((value >> 5) & 0x1fu) << 7;
    cop2[11] = ((value >> 10) & 0x1fu) << 7;
  }
  cop2[rd] = value;
  if (rd == 30u) {
    const uint32_t bits = (value & 0x80000000u) != 0u ? ~value : value;
    /* Cached code can read the new result after two intervening instructions. */
    lzcr_pipeline[0] = count_leading_zeroes(bits);
  }
}

static void flag_set(uint32_t bit) { cop2c[31] |= 1u << bit; }

static void flag_finish(void) {
  cop2c[31] &= 0x7ffff000u;
  if (cop2c[31] & 0x7f87e000u) cop2c[31] |= 0x80000000u;
}

static uint8_t unr_byte(int index) {
  int value = (0x40000 / (index + 0x100) + 1) / 2 - 0x101;
  return (uint8_t)(value < 0 ? 0 : value);
}

static uint32_t gte_divide(uint16_t h, uint16_t sz) {
  if (sz == 0 || (uint32_t)h >= ((uint32_t)sz << 1)) {
    flag_set(17);
    return 0x1ffffu;
  }
  uint32_t zeros = count_leading_zeroes(sz) - 16u;
  uint32_t n = (uint32_t)h << zeros;
  uint32_t d = (uint32_t)sz << zeros;
  uint32_t u = (uint32_t)unr_byte((int)((d - 0x7fc0u) >> 7)) + 0x101u;
  d = (0x2000080u - d * u) >> 8;
  d = (0x80u + d * u) >> 8;
  uint64_t wide = (((uint64_t)n * (uint64_t)d) + 0x8000u) >> 16;
  if (wide > 0x1ffffu) return 0x1ffffu;
  return (uint32_t)wide;
}

static int32_t mac_low(int64_t sum, int shift, int pos_bit, int neg_bit) {
  if (sum > 0x7ffffffffffLL) flag_set((uint32_t)pos_bit);
  if (sum < -0x80000000000LL) flag_set((uint32_t)neg_bit);
  return (int32_t)(uint32_t)(uint64_t)(sum >> shift);
}

static int32_t mac_store(int64_t flagged, int64_t stored, int shift, int pos_bit, int neg_bit) {
  if (flagged > 0x7ffffffffffLL) flag_set((uint32_t)pos_bit);
  if (flagged < -0x80000000000LL) flag_set((uint32_t)neg_bit);
  return (int32_t)(uint32_t)(uint64_t)(stored >> shift);
}

static int32_t sat_ir(int64_t value, int lm, int bit) {
  int32_t lo = lm ? 0 : -32768;
  if (value > 32767) { flag_set((uint32_t)bit); return 32767; }
  if (value < lo) { flag_set((uint32_t)bit); return lo; }
  return (int32_t)value;
}

static int32_t sat_box(int32_t value, int32_t lo, int32_t hi, int bit) {
  if (value > hi) { flag_set((uint32_t)bit); return hi; }
  if (value < lo) { flag_set((uint32_t)bit); return lo; }
  return value;
}

static int32_t elem_lo(uint32_t word) { return (int16_t)word; }
static int32_t elem_hi(uint32_t word) { return (int16_t)(word >> 16); }

static uint32_t project_vertex(uint32_t word, unsigned xy_register) {
  int sf = (word >> 19) & 1;
  int lm = (word >> 10) & 1;
  int shift = sf ? 12 : 0;
  int32_t vx = elem_lo(cop2[xy_register]);
  int32_t vy = elem_hi(cop2[xy_register]);
  int32_t vz = elem_lo(cop2[xy_register + 1]);
  int32_t rt11 = elem_lo(cop2c[0]);
  int32_t rt12 = elem_hi(cop2c[0]);
  int32_t rt13 = elem_lo(cop2c[1]);
  int32_t rt21 = elem_hi(cop2c[1]);
  int32_t rt22 = elem_lo(cop2c[2]);
  int32_t rt23 = elem_hi(cop2c[2]);
  int32_t rt31 = elem_lo(cop2c[3]);
  int32_t rt32 = elem_hi(cop2c[3]);
  int32_t rt33 = (int32_t)cop2c[4];
  int64_t trx = (int32_t)cop2c[5];
  int64_t try_ = (int32_t)cop2c[6];
  int64_t trz = (int32_t)cop2c[7];
  int64_t sum1 = trx * 4096 + (int64_t)rt11 * vx + (int64_t)rt12 * vy + (int64_t)rt13 * vz;
  int64_t sum2 = try_ * 4096 + (int64_t)rt21 * vx + (int64_t)rt22 * vy + (int64_t)rt23 * vz;
  int64_t sum3 = trz * 4096 + (int64_t)rt31 * vx + (int64_t)rt32 * vy + (int64_t)rt33 * vz;
  int32_t mac1 = mac_low(sum1, shift, 30, 27);
  int32_t mac2 = mac_low(sum2, shift, 29, 26);
  int32_t mac3 = mac_low(sum3, shift, 28, 25);
  cop2[25] = (uint32_t)mac1;
  cop2[26] = (uint32_t)mac2;
  cop2[27] = (uint32_t)mac3;
  int32_t ir1 = sat_ir(sum1 >> shift, lm, 24);
  int32_t ir2 = sat_ir(sum2 >> shift, lm, 23);
  int64_t ir3_full = sum3 >> shift;
  int64_t sz_src = sum3 >> 12;
  if (sz_src > 32767 || sz_src < -32768) flag_set(22);
  int32_t ir3_lo = lm ? 0 : -32768;
  int32_t ir3 = ir3_full > 32767 ? 32767 : (ir3_full < ir3_lo ? ir3_lo : (int32_t)ir3_full);
  cop2[9] = (uint32_t)ir1;
  cop2[10] = (uint32_t)ir2;
  cop2[11] = (uint32_t)ir3;
  uint32_t sz3;
  if (sz_src < 0) { sz3 = 0; flag_set(18); }
  else if (sz_src > 65535) { sz3 = 65535u; flag_set(18); }
  else sz3 = (uint32_t)sz_src;
  cop2[16] = cop2[17];
  cop2[17] = cop2[18];
  cop2[18] = cop2[19];
  cop2[19] = sz3;
  uint32_t quot = gte_divide((uint16_t)cop2c[26], (uint16_t)sz3);
  int64_t mac0 = (int64_t)quot * ir1 + (int32_t)cop2c[24];
  if (mac0 > 2147483647LL) flag_set(16);
  if (mac0 < -2147483648LL) flag_set(15);
  cop2[24] = (uint32_t)(int32_t)mac0;
  int32_t sx = sat_box((int32_t)cop2[24] >> 16, -1024, 1023, 14);
  mac0 = (int64_t)quot * ir2 + (int32_t)cop2c[25];
  if (mac0 > 2147483647LL) flag_set(16);
  if (mac0 < -2147483648LL) flag_set(15);
  cop2[24] = (uint32_t)(int32_t)mac0;
  int32_t sy = sat_box((int32_t)cop2[24] >> 16, -1024, 1023, 13);
  cop2[12] = cop2[13];
  cop2[13] = cop2[14];
  cop2[14] = ((uint32_t)sy << 16) | ((uint32_t)sx & 0xffffu);
  cop2[15] = cop2[14];
  return quot;
}

static void project_depth(uint32_t quot) {
  int64_t mac0 = (int64_t)quot * (int32_t)(int16_t)cop2c[27] + (int32_t)cop2c[28];
  if (mac0 > 2147483647LL) flag_set(16);
  if (mac0 < -2147483648LL) flag_set(15);
  cop2[24] = (uint32_t)(int32_t)mac0;
  cop2[8] = (uint32_t)sat_box((int32_t)cop2[24] >> 12, 0, 0x1000, 12);
}

// After a projection pushed SXY2: record it for frame blending, and in
// the trace give it an id and log its inputs.
static void note_projection(unsigned xy_register) {
  gte_sxy_id[0] = gte_sxy_id[1];
  gte_sxy_id[1] = gte_sxy_id[2];
  gte_sxy_id[2] = 0;
  // In full view the other player's view is not shown, so its points are
  // not blended.
  const bool hidden_view = config.full_view && config.shown_view >= 0 &&
                           full_view_projecting_view >= 0 &&
                           full_view_projecting_view != config.shown_view;
  if (prompt_glyph_box) {
    // The point just projected is SXY2.
    const int x = (int16_t)(cop2[14] & 0xffffu), y = (int16_t)(cop2[14] >> 16);
    prompt_glyph_box->x0 = std::min(prompt_glyph_box->x0, x);
    prompt_glyph_box->y0 = std::min(prompt_glyph_box->y0, y);
    prompt_glyph_box->x1 = std::max(prompt_glyph_box->x1, x);
    prompt_glyph_box->y1 = std::max(prompt_glyph_box->y1, y);
  }
  if (config.record_projections && !hidden_view) {
    gte_projections.push_back({gte_trace_pc, cop2[xy_register], cop2[xy_register + 1],
                               (int32_t)cop2c[5], (int32_t)cop2c[6], (int32_t)cop2c[7], cop2[14]});
  }
  if (!gte_trace_on()) return;
  const uint32_t id = gte_trace_next_id++;
  gte_sxy_id[2] = id;
  fprintf(gte_trace_fp, "V %u %08x %08x %08x %08x %08x %08x %d %d %d %08x %08x %08x %04x\n", id,
          gte_trace_pc, cop2c[0], cop2c[1], cop2c[2], cop2c[3], cop2c[4], (int32_t)cop2c[5],
          (int32_t)cop2c[6], (int32_t)cop2c[7], cop2[xy_register], cop2[xy_register + 1],
          cop2[14], cop2[19] & 0xffffu);
}

static void rtps_run(CPU *c, uint32_t word) {
  cop2c[31] = 0;
  project_depth(project_vertex(word, 0));
  note_projection(0);
  flag_finish();
  if (rtps_seen < 4) rtps_pass_sxy[rtps_seen] = cop2[14];
  if (rtps_seen == 0) {
    rtps_vxy0 = cop2[0];
    rtps_vz0 = cop2[1];
    rtps_sxy2 = cop2[14];
    rtps_pc = c->pc;
    rtps_rot0 = (cop2c[0] | cop2c[1] | cop2c[2] | cop2c[3] | cop2c[4]) == 0u;
    rtps_tr0 = (cop2c[5] | cop2c[6] | cop2c[7]) == 0u;
    rtps_of0 = (cop2c[24] | cop2c[25]) == 0u;
    rtps_h = cop2c[26];
    rtps_ofx = cop2c[24];
    rtps_ofy = cop2c[25];
    rtps_c0 = cop2c[0];
    rtps_c4 = cop2c[4];
    rtps_c7 = cop2c[7];
  }
  rtps_seen++;
}

static void rtpt_run(uint32_t word) {
  cop2c[31] = 0;
  project_vertex(word, 0);
  note_projection(0);
  project_vertex(word, 2);
  note_projection(2);
  project_depth(project_vertex(word, 4));
  note_projection(4);
  flag_finish();
}

static void mvmva_run(uint32_t word) {
  int sf = (word >> 19) & 1;
  int lm = (word >> 10) & 1;
  int mx = (word >> 17) & 3;
  int v = (word >> 15) & 3;
  int cv = (word >> 13) & 3;
  int shift = sf ? 12 : 0;
  int32_t m11, m12, m13, m21, m22, m23, m31, m32, m33;
  if (mx == 3) {
    int32_t red = (int32_t)((cop2[6] & 0xffu) << 4);
    int32_t ir0 = elem_lo(cop2[8]);
    int32_t rt13 = elem_lo(cop2c[1]);
    int32_t rt22 = elem_lo(cop2c[2]);
    m11 = -red;
    m12 = red;
    m13 = ir0;
    m21 = rt13;
    m22 = rt13;
    m23 = rt13;
    m31 = rt22;
    m32 = rt22;
    m33 = rt22;
  } else {
    uint32_t base = (uint32_t)mx * 8u;
    m11 = elem_lo(cop2c[base]);
    m12 = elem_hi(cop2c[base]);
    m13 = elem_lo(cop2c[base + 1u]);
    m21 = elem_hi(cop2c[base + 1u]);
    m22 = elem_lo(cop2c[base + 2u]);
    m23 = elem_hi(cop2c[base + 2u]);
    m31 = elem_lo(cop2c[base + 3u]);
    m32 = elem_hi(cop2c[base + 3u]);
    m33 = (int32_t)cop2c[base + 4u];
  }
  int32_t vx, vy, vz;
  if (v == 3) {
    vx = elem_lo(cop2[9]);
    vy = elem_lo(cop2[10]);
    vz = elem_lo(cop2[11]);
  } else {
    vx = elem_lo(cop2[(uint32_t)v * 2u]);
    vy = elem_hi(cop2[(uint32_t)v * 2u]);
    vz = elem_lo(cop2[(uint32_t)v * 2u + 1u]);
  }
  int64_t tx = 0;
  int64_t ty = 0;
  int64_t tz = 0;
  if (cv == 0) {
    tx = (int32_t)cop2c[5];
    ty = (int32_t)cop2c[6];
    tz = (int32_t)cop2c[7];
  } else if (cv == 1) {
    tx = (int32_t)cop2c[13];
    ty = (int32_t)cop2c[14];
    tz = (int32_t)cop2c[15];
  } else if (cv == 2) {
    tx = (int32_t)cop2c[21];
    ty = (int32_t)cop2c[22];
    tz = (int32_t)cop2c[23];
  }
  cop2c[31] = 0;
  int64_t full1 = tx * 4096 + (int64_t)m11 * vx + (int64_t)m12 * vy + (int64_t)m13 * vz;
  int64_t full2 = ty * 4096 + (int64_t)m21 * vx + (int64_t)m22 * vy + (int64_t)m23 * vz;
  int64_t full3 = tz * 4096 + (int64_t)m31 * vx + (int64_t)m32 * vy + (int64_t)m33 * vz;
  int64_t use1 = full1;
  int64_t use2 = full2;
  int64_t use3 = full3;
  if (cv == 2) {
    use1 = (int64_t)m12 * vy + (int64_t)m13 * vz;
    use2 = (int64_t)m22 * vy + (int64_t)m23 * vz;
    use3 = (int64_t)m32 * vy + (int64_t)m33 * vz;
  }
  cop2[25] = (uint32_t)mac_store(full1, use1, shift, 30, 27);
  cop2[26] = (uint32_t)mac_store(full2, use2, shift, 29, 26);
  cop2[27] = (uint32_t)mac_store(full3, use3, shift, 28, 25);
  cop2[9] = (uint32_t)sat_ir(use1 >> shift, lm, 24);
  cop2[10] = (uint32_t)sat_ir(use2 >> shift, lm, 23);
  cop2[11] = (uint32_t)sat_ir(use3 >> shift, lm, 22);
  flag_finish();
}

static int32_t sat_rgb(int32_t mac, int bit) {
  int32_t value = mac >> 4;
  if (value > 255) { flag_set((uint32_t)bit); return 255; }
  if (value < 0) { flag_set((uint32_t)bit); return 0; }
  return value;
}

static void ncs_mac_ir(int64_t full1, int64_t full2, int64_t full3, int shift, int lm) {
  cop2[25] = (uint32_t)mac_low(full1, shift, 30, 27);
  cop2[26] = (uint32_t)mac_low(full2, shift, 29, 26);
  cop2[27] = (uint32_t)mac_low(full3, shift, 28, 25);
  cop2[9] = (uint32_t)sat_ir(full1 >> shift, lm, 24);
  cop2[10] = (uint32_t)sat_ir(full2 >> shift, lm, 23);
  cop2[11] = (uint32_t)sat_ir(full3 >> shift, lm, 22);
}

static void ncs_run(uint32_t word) {
  int sf = (word >> 19) & 1;
  int lm = (word >> 10) & 1;
  int shift = sf ? 12 : 0;
  int32_t l11 = elem_lo(cop2c[8]);
  int32_t l12 = elem_hi(cop2c[8]);
  int32_t l13 = elem_lo(cop2c[9]);
  int32_t l21 = elem_hi(cop2c[9]);
  int32_t l22 = elem_lo(cop2c[10]);
  int32_t l23 = elem_hi(cop2c[10]);
  int32_t l31 = elem_lo(cop2c[11]);
  int32_t l32 = elem_hi(cop2c[11]);
  int32_t l33 = (int32_t)cop2c[12];
  int32_t vx = elem_lo(cop2[0]);
  int32_t vy = elem_hi(cop2[0]);
  int32_t vz = elem_lo(cop2[1]);
  cop2c[31] = 0;
  ncs_mac_ir((int64_t)l11 * vx + (int64_t)l12 * vy + (int64_t)l13 * vz,
             (int64_t)l21 * vx + (int64_t)l22 * vy + (int64_t)l23 * vz,
             (int64_t)l31 * vx + (int64_t)l32 * vy + (int64_t)l33 * vz,
             shift, lm);
  int32_t ir1 = (int32_t)cop2[9];
  int32_t ir2 = (int32_t)cop2[10];
  int32_t ir3 = (int32_t)cop2[11];
  int32_t c11 = elem_lo(cop2c[16]);
  int32_t c12 = elem_hi(cop2c[16]);
  int32_t c13 = elem_lo(cop2c[17]);
  int32_t c21 = elem_hi(cop2c[17]);
  int32_t c22 = elem_lo(cop2c[18]);
  int32_t c23 = elem_hi(cop2c[18]);
  int32_t c31 = elem_lo(cop2c[19]);
  int32_t c32 = elem_hi(cop2c[19]);
  int32_t c33 = (int32_t)cop2c[20];
  int64_t rbk = (int32_t)cop2c[13];
  int64_t gbk = (int32_t)cop2c[14];
  int64_t bbk = (int32_t)cop2c[15];
  ncs_mac_ir((rbk << 12) + (int64_t)c11 * ir1 + (int64_t)c12 * ir2 + (int64_t)c13 * ir3,
             (gbk << 12) + (int64_t)c21 * ir1 + (int64_t)c22 * ir2 + (int64_t)c23 * ir3,
             (bbk << 12) + (int64_t)c31 * ir1 + (int64_t)c32 * ir2 + (int64_t)c33 * ir3,
             shift, lm);
  int32_t red = sat_rgb((int32_t)cop2[25], 21);
  int32_t green = sat_rgb((int32_t)cop2[26], 20);
  int32_t blue = sat_rgb((int32_t)cop2[27], 19);
  uint32_t code = cop2[6] & 0xff000000u;
  cop2[20] = cop2[21];
  cop2[21] = cop2[22];
  cop2[22] = code | ((uint32_t)blue << 16) | ((uint32_t)green << 8) | (uint32_t)red;
  flag_finish();
}

static void gpf_run(uint32_t word) {
  int sf = (word >> 19) & 1;
  int lm = (word >> 10) & 1;
  int shift = sf ? 12 : 0;
  int32_t ir0 = elem_lo(cop2[8]);
  int32_t ir1 = elem_lo(cop2[9]);
  int32_t ir2 = elem_lo(cop2[10]);
  int32_t ir3 = elem_lo(cop2[11]);
  cop2c[31] = 0;
  ncs_mac_ir((int64_t)ir1 * ir0, (int64_t)ir2 * ir0, (int64_t)ir3 * ir0, shift, lm);
  int32_t red = sat_rgb((int32_t)cop2[25], 21);
  int32_t green = sat_rgb((int32_t)cop2[26], 20);
  int32_t blue = sat_rgb((int32_t)cop2[27], 19);
  uint32_t code = cop2[6] & 0xff000000u;
  cop2[20] = cop2[21];
  cop2[21] = cop2[22];
  cop2[22] = code | ((uint32_t)blue << 16) | ((uint32_t)green << 8) | (uint32_t)red;
  flag_finish();
}

static void gpl_run(uint32_t word) {
  int sf = (word >> 19) & 1;
  int lm = (word >> 10) & 1;
  int shift = sf ? 12 : 0;
  int32_t ir0 = elem_lo(cop2[8]);
  int32_t ir1 = elem_lo(cop2[9]);
  int32_t ir2 = elem_lo(cop2[10]);
  int32_t ir3 = elem_lo(cop2[11]);
  int64_t mac1 = (int32_t)cop2[25];
  int64_t mac2 = (int32_t)cop2[26];
  int64_t mac3 = (int32_t)cop2[27];
  cop2c[31] = 0;
  ncs_mac_ir((mac1 << shift) + (int64_t)ir1 * ir0,
             (mac2 << shift) + (int64_t)ir2 * ir0,
             (mac3 << shift) + (int64_t)ir3 * ir0,
             shift, lm);
  int32_t red = sat_rgb((int32_t)cop2[25], 21);
  int32_t green = sat_rgb((int32_t)cop2[26], 20);
  int32_t blue = sat_rgb((int32_t)cop2[27], 19);
  uint32_t code = cop2[6] & 0xff000000u;
  cop2[20] = cop2[21];
  cop2[21] = cop2[22];
  cop2[22] = code | ((uint32_t)blue << 16) | ((uint32_t)green << 8) | (uint32_t)red;
  flag_finish();
}

static void op_run(uint32_t word) {
  int sf = (word >> 19) & 1;
  int lm = (word >> 10) & 1;
  int shift = sf ? 12 : 0;
  int32_t ir1 = elem_lo(cop2[9]);
  int32_t ir2 = elem_lo(cop2[10]);
  int32_t ir3 = elem_lo(cop2[11]);
  int32_t d1 = elem_lo(cop2c[0]);
  int32_t d2 = elem_lo(cop2c[2]);
  int32_t d3 = elem_lo(cop2c[4]);
  cop2c[31] = 0;
  ncs_mac_ir((int64_t)ir3 * d2 - (int64_t)ir2 * d3,
             (int64_t)ir1 * d3 - (int64_t)ir3 * d1,
             (int64_t)ir2 * d1 - (int64_t)ir1 * d2,
             shift, lm);
  flag_finish();
}

static void sqr_run(uint32_t word) {
  int sf = (word >> 19) & 1;
  int lm = (word >> 10) & 1;
  int shift = sf ? 12 : 0;
  int32_t ir1 = elem_lo(cop2[9]);
  int32_t ir2 = elem_lo(cop2[10]);
  int32_t ir3 = elem_lo(cop2[11]);
  cop2c[31] = 0;
  ncs_mac_ir((int64_t)ir1 * ir1, (int64_t)ir2 * ir2, (int64_t)ir3 * ir3,
             shift, lm);
  flag_finish();
}

uint32_t guest_word(uint32_t addr) {
  uint32_t phys = addr & 0x1fffffffu;
  if ((addr & 3u) || phys > (uint32_t)AM3D_RAM - 4u) return 0;
  return (uint32_t)ram[phys] | ((uint32_t)ram[phys + 1] << 8) |
         ((uint32_t)ram[phys + 2] << 16) | ((uint32_t)ram[phys + 3] << 24);
}

static void same_sample_stop(CPU *c) {
  snap_cpu(c);
  fprintf(stderr, "diagnostic same-sample 0x%08x cb=0x%08x\n", c->pc, vsync_cb_word);
  record_unresolved(c->pc, c->pc, "same-sample", "counter-wait");
  failures++;
  if (have_jump) longjmp(stop_jump, 1);
}

/* The loop head at 0x8007d45c is the second sample. The first sample is
   already in s0. One callback tick runs before that jal's delay slot.
   note_enter of FUN_8007d40c clears the once-only flag, so this is once
   per entry, not once per run. Later visits of this entry only count. */
static void counter3_between(CPU *c) {
  if (!vsync_ticked) {
    vsync_ticked = 1;
    vsync_cb_word = guest_word(VSYNC_CB_SLOT);
    if (vsync_cb_word == VSYNC_CB_BODY) am3d_dispatch(c, vsync_cb_word);
    return;
  }
  same_hits++;
  if (same_hits >= COUNTER_SAME_CAP) same_sample_stop(c);
}

static void cop_stop(CPU *c, uint32_t word) {
  snap_cpu(c);
  fprintf(stderr, "diagnostic cop word=0x%08x pc=0x%08x\n", word, c->pc);
  record_unresolved(c->pc, word, "cop", "unsupported-cop");
  failures++;
  if (have_jump) longjmp(stop_jump, 1);
}

/* MFC2 and CFC2 post the GPR after the following instruction.
   The instruction after the move still reads the old register.
   stage 0 is waiting for that instruction. stage 1 has entered it. */
struct CopMove {
  int rt;
  uint32_t value;
  int stage;
};
static CopMove cop_move_q[16];
int cop_move_n;

static void cop_move_tick(CPU *c) {
  CopMove next[16];
  int n = 0;
  for (int i = 0; i < cop_move_n; i++) {
    if (cop_move_q[i].stage == 1) {
      int rt = cop_move_q[i].rt;
      if (rt > 0 && rt < 32) c->r[rt] = cop_move_q[i].value;
    } else {
      next[n] = cop_move_q[i];
      next[n].stage = 1;
      n++;
    }
  }
  for (int i = 0; i < n; i++) cop_move_q[i] = next[i];
  cop_move_n = n;
}

static void cop_move_issue(int rt, uint32_t value) {
  if (rt <= 0 || rt >= 32) return;
  int keep = 0;
  for (int i = 0; i < cop_move_n; i++) {
    if (cop_move_q[i].rt != rt) cop_move_q[keep++] = cop_move_q[i];
  }
  cop_move_n = keep;
  if (cop_move_n >= 16) {
    note_fail("mfc2", (uint32_t)rt);
    return;
  }
  cop_move_q[cop_move_n].rt = rt;
  cop_move_q[cop_move_n].value = value;
  cop_move_q[cop_move_n].stage = 0;
  cop_move_n++;
}

static bool interrupt_enabled(uint32_t line) {
  constexpr uint32_t irq_enable = (1u << 10) | 1u;
  return !vsync_dispatching && cop_move_n == 0 && (imask_half & line) != 0u &&
      (cop0_status & irq_enable) == irq_enable;
}

static void walk_int_rp(CPU *c) {
  const CPU saved = *c;
  for (uint32_t priority = 0; priority < 4u; ++priority) {
    uint32_t node = int_rp[priority];
    for (int guard = 0; node != 0u && guard < 8; ++guard) {
      const uint32_t next = am3d_lw(c, node);
      const uint32_t func = am3d_lw(c, node + 4u);
      const uint32_t physical = func & 0x1fffffffu;
      if (physical >= 4u && physical < AM3D_RAM) {
        *c = saved;
        c->r[4] = node;
        am3d_dispatch(c, func);
      }
      node = next;
    }
  }
  *c = saved;
}

static void enqueue_int_rp(CPU *c) {
  const uint32_t priority = c->r[4];
  const uint32_t node = c->r[5];
  if (priority >= 4u || node == 0u) {
    note_fail("int-rp", priority);
    return;
  }
  const uint32_t previous = int_rp[priority];
  int_rp[priority] = node;
  am3d_sw(c, node, previous);
  c->r[2] = 0;
}

static void dequeue_int_rp(CPU *c) {
  const uint32_t priority = c->r[4];
  const uint32_t node = c->r[5];
  if (priority >= 4u || node == 0u) {
    note_fail("int-rp", priority);
    return;
  }
  uint32_t current = int_rp[priority];
  if (current == node) {
    int_rp[priority] = am3d_lw(c, node);
    c->r[2] = 0;
    return;
  }
  for (int guard = 0; current != 0u && guard < 8; ++guard) {
    const uint32_t next = am3d_lw(c, current);
    if (next == node) {
      am3d_sw(c, current, am3d_lw(c, node));
      break;
    }
    current = next;
  }
  c->r[2] = 0;
}

template <typename Handler>
static void dispatch_interrupt(CPU *c, uint32_t line, Handler handler) {
  const CPU saved = *c;
  const int saved_hi_defined = hi_defined;
  const int saved_lo_defined = lo_defined;
  const int saved_fp_defined = fp_defined;
  const uint32_t saved_status = cop0_status;
  irq_status &= ~line;
  cop0_status &= ~1u;
  vsync_dispatching = true;
  handler(saved);
  vsync_dispatching = false;
  *c = saved;
  cop_move_n = 0;
  hi_defined = saved_hi_defined;
  lo_defined = saved_lo_defined;
  fp_defined = saved_fp_defined;
  cop0_status = saved_status;
}

static void deliver_event(CPU *c, uint32_t type, uint32_t spec);

static uint32_t card_completion_spec(CPU *c) {
  // FUN_800656f4 clears 0x800dea08 before Continue. FUN_80065b14
  // then probes bk0: with that word still 0. NewCard lets original
  // FUN_80059de4 return 7 so Continue reaches FUN_80065fb8. That
  // call probes again and stores 3. A later Exist must not report
  // NewCard or FUN_80065728 clears 3.
  if (!card_dummy_present) return EVENT_TIMEOUT;
  const uint32_t cmd = am3d_lw(c, CARD_BUSY_WORD);
  const uint32_t link = am3d_lw(c, CARD_LINK_WORD);
  uint32_t spec = EVENT_TIMEOUT;
  if (cmd == 2u) spec = EVENT_IO;
  else if (cmd == 1u && (link == 3u || link == 7u)) spec = EVENT_IO;
  else if (cmd == 1u) spec = EVENT_NEW;
  return spec;
}

static void dispatch_vblank(CPU *c) {
  dispatch_interrupt(c, IRQ_VBLANK, [c](const CPU &saved) {
    if (card_info_vblanks != 0 && --card_info_vblanks == 0) {
      const uint32_t spec = card_completion_spec(c);
      deliver_event(c, CARD_IO_EVENT, spec);
      *c = saved;
      deliver_event(c, CARD_DEVICE_EVENT, spec);
      *c = saved;
    }
    am3d_dispatch(c, VBLANK_DISPATCH);
    *c = saved;
    walk_int_rp(c);
  });
}

static void dispatch_cd_callback(CPU *c, uint32_t slot, uint32_t intr, uint32_t status) {
  // static: MSVC will not use a local constexpr in the lambda without a capture.
  static constexpr uint32_t result_buffer = 0x800e1c58u;
  dispatch_interrupt(c, IRQ_CD, [c, slot, intr, status](const CPU &) {
    const auto callback = am3d_lw(c, slot);
    am3d_sw(c, result_buffer, status);
    am3d_sw(c, result_buffer + 4u, 0);
    am3d_sb(c, 0x800b628cu, uint8_t(intr));
    if (callback != 0u) {
      c->r[4] = intr;
      c->r[5] = result_buffer;
      am3d_dispatch(c, callback);
    }
  });
}

static bool fill_stream_ring(CPU *c);

static void dispatch_cd_sync(CPU *c) {
  cd_sync_due = 0;
  dispatch_cd_callback(c, 0x800b5fb0u, 2u, 2u);
}

static void dispatch_cd_ready(CPU *c) {
  cd_data_due = 0;
  cd_sector_ready = true;
  fill_stream_ring(c);
  dispatch_cd_callback(c, 0x800b5fb4u, 1u, 0x22u);
}

static void drain_cd_dma(CPU *c) {
  for (int guard = 0; guard < 8; ++guard) {
    if ((dma_interrupt & DMA_IRQ_FLAGS) == 0u || !interrupt_enabled(IRQ_DMA)) return;
    dispatch_interrupt(c, IRQ_DMA, [c](const CPU &) {
      if ((dma_interrupt & DMA3_FLAG) != 0u) c->r[5] = cd_dma_bcr;
      am3d_dispatch(c, DMA_DISPATCH);
    });
  }
}

static void reset_host_clock() {
  std::lock_guard<std::mutex> lock(host_clock_mutex);
  host_vsync_credits = 0;
  host_vsync_waiting = false;
  host_pacing_active = config.host_paced_vsync && config.host_pacing_entry == 0;
  host_stop = false;
  guest_stopped = false;
  gpu_idle_at = 0;
  clock_skipped = 0;
  cpu_speed_percent = clamp_speed(config.cpu_speed_percent);
  span_open = false;
  span_index = 0;
  if (span_log_fp) {
    fclose(span_log_fp);
    span_log_fp = nullptr;
  }
  if (config.span_log_path && config.span_log_path[0]) {
    span_log_fp = fopen(config.span_log_path, "w");
  }
  if (gte_trace_fp) {
    fclose(gte_trace_fp);
    gte_trace_fp = nullptr;
  }
  gte_trace_list_index = 0;
  gte_projections.clear();
  gte_list_projections.clear();
  full_view_lists.clear();
  if (config.gte_trace_path && config.gte_trace_path[0]) {
    gte_trace_fp = fopen(config.gte_trace_path, "w");
  }
}

static bool take_host_vsync_credit() {
  std::unique_lock<std::mutex> lock(host_clock_mutex);
  host_vsync_waiting = true;
  host_clock_cv.notify_all();
  host_clock_cv.wait(lock, [] { return host_stop || guest_stopped || host_vsync_credits > 0; });
  host_vsync_waiting = false;
  if (host_stop || guest_stopped) return false;
  host_vsync_credits--;
  return true;
}

static void wait_for_vblank(CPU *c) {
  constexpr uint32_t tick_address = 0x800b7528u;
  const int32_t target = int32_t(c->r[4]);
  const int32_t tick = int32_t(am3d_lw(c, tick_address));
  const int64_t remaining = int64_t(target) - tick;
  if (remaining > 120) {
    note_fail("vsync-wait-range", c->r[4]);
    return;
  }
  for (int64_t frame = 0; frame < remaining; ++frame) {
    if (clock_now() < next_vblank) clock_skipped += next_vblank - clock_now();
    if (!raise_vblank()) return;
    dispatch_vblank(c);
  }
}

extern "C" void am3d_step(CPU *c, uint32_t pc) {
  if (config.host_paced_vsync && host_stop.load(std::memory_order_relaxed) && have_jump) {
    longjmp(stop_jump, 1);
  }
  cop_move_tick(c);
  lzcr_tick();
  active_cpu = c;
  c->pc = pc;
  steps++;
  fetch_fraction += FETCH_32NDS_PER_INSTRUCTION;
  if (fetch_fraction >= 32u) {
    fetch_fraction -= 32u;
    charge_cpu(1);
  }
  if (pad_serial.ack_at != 0) update_pad_irq();
  /* Soldier slot at the lw that previously reloaded the clobbered pointer. */
  if (slot_watch && !reload_seen && pc == 0x80022380u) {
    reload_seen = 1;
    reload_word = slot_word();
  }
  if (pc == 0x80024984u) reached_24984 = 1;
  if (next_vblank == 0) {
    if (pc == VSYNC_FALL) timer1_matched = 1;
  } else if (clock_now() >= next_vblank) {
    raise_vblank();
  }
  if (pc == 0x8006f19cu) walk_enters++;
  if (span_log_fp) {
    if (pc == 0x80023d54u) span_begin();
    else if (pc == 0x80024f08u) span_finish();
    if (span_open) {
      if (pc == 0x8006f19cu) span_walk++;
      if (pc == 0x80088a38u) span_drawsync++;
      if (pc == 0x80088b30u) span_drawsync_wait++;
    }
  }
  if (pc == 0x80025a44u) hit_xxx_sprintf++;
  if (pc == 0x80025e64u) hit_loader_jal++;
  if (pc == 0x8007d40cu) wait_enters++;
  if (pc == 0x8006f798u) {
    walk_fetches++;
    const uint32_t a0 = c->r[4];
    if (a0 < walk_a0_min) walk_a0_min = a0;
    if (a0 > walk_a0_max) walk_a0_max = a0;
  }
  // Keep the startup shortcut on the unpaced probe. During play, only the
  // registered VBlank callback can advance the original counter wait.
  if (pc == 0x8007d45cu && !host_pacing_active) counter3_between(c);
  if (config.retail_startup && !config.frontend && (pc == 0x80025858u || pc == 0x800259fcu) &&
      am3d_lw(c, 0x8009f820u) != 4u) {
    // Direct ALP1: terrain 1, mission 0 formats alp1.pad. See alpine-slice-deps.md.
    // Mode 4 is the original two-player arm. Do not rewrite it. The
    // frontend chose its own mission: NEW GAME is Depot Run, not Alpine.
    am3d_sw(c, c->r[17] + 4u, 1u);
    am3d_sw(c, c->r[17] + 8u, 0u);
  }
  if (config.instruction_limit > 0 && steps > config.instruction_limit) note_fail("step-limit", pc);
}

static bool is_development_unit_query(const CPU &cpu) {
  switch (cpu.r[31]) {
  case 0x8007fa9cu:
    return cpu.r[4] == 0x8007f9d8u && cpu.r[5] == 0x1fc00129u;
  case 0x8007fab8u:
    return cpu.r[4] == 0x8007f9e2u && cpu.r[5] == 0x1fc0012cu;
  case 0x8007fad4u:
    return cpu.r[4] == 0x8007f9ecu && cpu.r[5] == 0x1fc0012cu;
  default:
    return false;
  }
}

static void start_vsync_interrupt(CPU *c) {
  // startIntrVSync selects Timer 1's HBlank clock, clears its tick count
  // and callback slots, then installs the dispatcher for interrupt zero.
  constexpr uint32_t callback_slots = 0x800b7508u;
  constexpr uint32_t tick_count = 0x800b7528u;
  const uint32_t sp = c->r[29];
  const uint32_t ra = c->r[31];
  c->r[29] -= 0x18u;
  am3d_sw(c, c->r[29] + 0x10u, ra);
  timer1_count = 0;
  timer1_pair = 0;
  timer1_reads = 0;
  timer1_matched = 0;
  store_timer(0x1f801114u, 0x100); // HBlank clock, as startIntrVSync writes.
  am3d_sw(c, tick_count, 0);
  for (unsigned index = 0; index < 8u; ++index) {
    am3d_sw(c, callback_slots + index * 4u, 0);
  }
  c->r[4] = 0;
  c->r[5] = 0x80085eb4u;
  c->r[31] = 0x80085e9cu;
  am3d_dispatch(c, 0x800856fcu);
  next_vblank = clock_now() + CYCLES_PER_FRAME;
  c->r[2] = 0x80085f20u;
  c->r[29] = sp;
  c->r[31] = ra;
}

static void start_memory_card(CPU *c, uint32_t address) {
  if (address == 0x8009023cu) {
    if (c->r[4] != 0u) {
      note_fail("card-pad-mode", c->r[4]);
      return;
    }
    card_status = CardStatus::initialized;
    card_info_vblanks = 0;
  } else if (card_status == CardStatus::inactive) {
    note_fail("card-start-order", address);
    return;
  } else if (card_status == CardStatus::initialized) {
    card_status = CardStatus::started;
  }
  // The SDK wrappers disable pad auto-ack and leave their critical section.
  pad_irq_auto_ack = false;
  c->r[4] = 2;
  am3d_syscall(c, 0);
}

static void initialize_cd(CPU *c) {
  CdSector descriptor;
  if (!read_cd_sector(16u, descriptor)) {
    note_fail("cd-data-track", 16u);
    return;
  }

  const uint32_t sp = c->r[29];
  const uint32_t ra = c->r[31];
  c->r[29] -= 0x18u;
  am3d_sw(c, c->r[29] + 0x10u, ra);
  // CD_init clears the cached results and callbacks before reset.
  am3d_sb(c, 0x800b5fccu, 0);
  am3d_sb(c, 0x800b5fcdu, 0);
  am3d_sw(c, 0x800b5fb0u, 0);
  am3d_sw(c, 0x800b5fb4u, 0);
  am3d_sw(c, 0x800b5fbcu, 0);
  am3d_sw(c, 0x800b5fc0u, 0);
  c->r[31] = 0x800831f4u;
  am3d_dispatch(c, 0x800856ccu);
  c->r[4] = 2;
  c->r[5] = 0x800836d4u;
  c->r[31] = 0x80083204u;
  am3d_dispatch(c, 0x800856fcu);

  // The file-backed drive has completed the initialization command.
  cd_motor_on = true;
  cd_next_lba.reset();
  cd_sync_due = 0;
  cd_data_due = 0;
  cd_mode = 0;
  cd_reading = false;
  cd_sector_ready = false;
  cd_read_result = 0;
  am3d_sb(c, 0x800b628cu, 2);
  am3d_sb(c, 0x800b628du, 0);
  am3d_sb(c, 0x800b628eu, 0);
  c->r[2] = 0;
  c->r[29] = sp;
  c->r[31] = ra;
}

static void initialize_cd_volume(CPU *c) {
  const uint16_t left = spu_regs[SPU_MASTER_LEFT / 2u];
  const uint16_t right = spu_regs[SPU_MASTER_RIGHT / 2u];
  if (((left | right) & 0x8000u) != 0u) {
    note_fail("cd-master-volume-sweep", SPU_BASE + SPU_MASTER_LEFT);
    return;
  }

  // In fixed mode, both current master levels are zero only if both
  // settings are zero. CD_initvol raises them together in that case.
  constexpr uint16_t initial_volume = 0x3fffu;
  if ((left | right) == 0u) {
    spu_store(SPU_MASTER_LEFT, initial_volume);
    spu_store(SPU_MASTER_RIGHT, initial_volume);
  }
  spu_store(SPU_CD_LEFT, initial_volume);
  spu_store(SPU_CD_RIGHT, initial_volume);
  spu_store(SPU_CONTROL, 0xc001u);
  // Left to left, left to right, right to left, right to right.
  cd_audio_matrix[0] = 0x80;
  cd_audio_matrix[1] = 0;
  cd_audio_matrix[2] = 0;
  cd_audio_matrix[3] = 0x80;
  c->r[2] = 0;
}

static void stop_cd_read() {
  cd_reading = false;
  cd_sector_ready = false;
  cd_data_due = 0;
}

static bool load_pending_sector() {
  if (!cd_next_lba || !read_cd_raw_sector(*cd_next_lba, cd_pending_raw)) return false;
  const bool size1 = (cd_mode & 0x20u) != 0u;
  cd_pending_base = size1 ? 12u : 24u;
  cd_pending_length = size1 ? 2060u : 2048u;
  cd_pending_offset = 0;
  cd_sector_ready = false;
  return true;
}

static void advance_cd_sector() {
  cd_sector_ready = false;
  if (cd_next_lba) *cd_next_lba += 1u;
  if (!cd_reading) return;
  if (load_pending_sector()) cd_data_due = clock_now() + 256u;
  else stop_cd_read();
}

static uint32_t peek_ram_word(uint32_t addr) {
  const uint32_t phys = addr & 0x1fffffffu;
  if ((phys & 3u) != 0u || phys >= AM3D_RAM) return 0;
  return uint32_t(ram[phys]) | uint32_t(ram[phys + 1]) << 8u | uint32_t(ram[phys + 2]) << 16u |
         uint32_t(ram[phys + 3]) << 24u;
}

static uint32_t peek_ram_half(uint32_t addr) {
  const uint32_t phys = addr & 0x1fffffffu;
  if ((phys & 1u) != 0u || phys >= AM3D_RAM) return 0;
  return uint32_t(ram[phys]) | uint32_t(ram[phys + 1]) << 8u;
}

static void unset_stream_ring(CPU *c) {
  // Skip CD index and interrupt-enable ports. The closer restores the
  // previous SDK callbacks after this return.
  if (peek_ram_word(0x800b5fd0u) == 1u) {
    const uint32_t previous = peek_ram_word(0x800e1c94u);
    am3d_sw(c, 0x800e1c94u, 0);
    c->r[2] = previous;
    return;
  }
  const uint32_t previous = peek_ram_word(0x800b5fb4u);
  am3d_sw(c, 0x800b5fb4u, 0);
  c->r[2] = previous;
}

static bool fill_stream_ring(CPU *c) {
  constexpr uint32_t header_bytes = 32u;
  constexpr uint32_t data_bytes = 2016u;
  constexpr uint32_t user_offset = 24u;
  if (!cd_sector_ready) return false;
  const uint32_t ring = peek_ram_word(0x800e1c50u);
  const uint32_t count = peek_ram_word(0x800e1c54u);
  const uint32_t index = peek_ram_word(0x800e1c34u);
  if (ring == 0u || count == 0u || index >= count) return false;
  const uint32_t slot = ring + index * header_bytes;
  const uint32_t data = ring + count * header_bytes + index * data_bytes;
  const uint32_t slot_phys = slot & 0x1fffffffu;
  const uint32_t data_phys = data & 0x1fffffffu;
  if ((slot & 3u) != 0u || (data & 3u) != 0u || slot_phys >= AM3D_RAM || data_phys >= AM3D_RAM ||
      header_bytes > AM3D_RAM - slot_phys || data_bytes > AM3D_RAM - data_phys) {
    return false;
  }
  if (peek_ram_half(slot) != 0u) {
    cd_data_due = clock_now() + 256u;
    return false;
  }
  const uint8_t *src = cd_pending_raw.data() + user_offset;
  std::memcpy(ram + slot_phys, src, header_bytes);
  std::memcpy(ram + data_phys, src + header_bytes, data_bytes);
  mark_covered(slot_phys, header_bytes);
  mark_covered(data_phys, data_bytes);
  am3d_sh(c, slot, 2u);
  am3d_sw(c, 0x800e1c34u, index + 1u == count ? 0u : index + 1u);
  advance_cd_sector();
  return true;
}

static void flush_cd(CPU *c) {
  cd_sync_due = 0;
  irq_status &= ~IRQ_CD;
  if (cd_sector_ready) advance_cd_sector();
  else if (cd_reading && cd_data_due == 0) cd_data_due = clock_now() + 256u;
  // CD_flush clears the SDK completion bookkeeping and drops the current
  // FIFO. The drive retains its mode, position and active read command.
  am3d_sb(c, 0x800b5fcdu, 0);
  am3d_sb(c, 0x800b5fceu, 0);
  am3d_sb(c, 0x800b5fccu, 2);
  c->r[2] = 0x1325;
}

static bool copy_cd_getsector(uint32_t dest, uint32_t words) {
  const uint32_t physical = dest & 0x1fffffffu;
  if (!cd_sector_ready || words == 0u || (physical & 3u) != 0u || physical >= AM3D_RAM ||
      words > (AM3D_RAM - physical) / 4u || words > (cd_pending_length - cd_pending_offset) / 4u) {
    return false;
  }
  const uint32_t bytes = words * 4u;
  std::memcpy(ram + physical, cd_pending_raw.data() + cd_pending_base + cd_pending_offset, bytes);
  mark_covered(physical, bytes);
  if (cd_getsector_calls == 0u && cd_next_lba) cd_readn_first_lba = *cd_next_lba;
  cd_getsector_calls += 1u;
  cd_getsector_words += words;
  cd_pending_offset += bytes;
  if (cd_pending_offset == cd_pending_length) advance_cd_sector();
  return true;
}

static bool set_cd_location(CPU *c) {
  const uint32_t address = c->r[5];
  if (address == 0u) return false;
  uint32_t fields[3];
  for (unsigned index = 0; index < 3; ++index) {
    fields[index] = am3d_lbu(c, address + index);
    if ((fields[index] >> 4u) > 9u || (fields[index] & 0x0fu) > 9u) return false;
  }
  const auto decimal = [](uint32_t bcd) { return (bcd >> 4u) * 10u + (bcd & 0x0fu); };
  const uint32_t seconds = decimal(fields[1]);
  const uint32_t frames = decimal(fields[2]);
  if (seconds >= 60u || frames >= 75u) return false;
  const uint32_t sector = (decimal(fields[0]) * 60u + seconds) * 75u + frames;
  if (sector < 150u) return false;
  cd_next_lba = sector - 150u;
  for (unsigned index = 0; index < 3; ++index) am3d_sb(c, 0x800b5fc8u + index, fields[index]);
  return true;
}

static bool native_cd_command(uint32_t command) {
  switch (command) {
    case 1u:
    case 2u:
    case 3u:
    case 6u:
    case 9u:
    case 0x0eu:
    case 0x13u:
    case 0x14u:
    case 0x15u:
    case 0x1bu:
      return true;
    default:
      return false;
  }
}

static bool cd_stream_command(uint32_t command) { return command == 6u || command == 0x1bu; }

static bool control_cd(CPU *c, uint32_t command) {
  if (!cd_motor_on || (command == 2u && !set_cd_location(c))) return false;
  if (command == 2u) {
    stop_cd_read();
    cd_playing = false;
    cd_audio_playing = false;
  }
  if (command == 0x0eu) {
    if (c->r[5] == 0u) return false;
    cd_mode = uint8_t(am3d_lbu(c, c->r[5]));
    am3d_sb(c, 0x800b5fccu, cd_mode);
  }
  if (cd_stream_command(command)) {
    cd_audio_playing = false;
    if (!load_pending_sector()) return false;
    cd_reading = true;
    cd_data_due = 0;
    cd_sync_due = clock_now() + 256u;
  }
  if (command == 3u) {
    stop_cd_read();
    cd_playing = true;
    // Play starts at the Setloc position. libcd sends Play without the
    // track parameter.
    if (cd_next_lba) {
      cd_audio_playing = true;
      cd_audio_lba = *cd_next_lba;
      cd_audio_frame = 0;
      cd_audio_have_sector = false;
    }
    cd_sync_due = clock_now() + 256u;
  }
  if (command == 9u) {
    stop_cd_read();
    cd_playing = false;
    cd_audio_playing = false;
    cd_sync_due = clock_now() + 256u;
  }
  if (command == 0x15u) {
    // SeekL applies the saved Setloc position and leaves the drive idle.
    CdRawSector sector;
    if (!cd_next_lba || !read_cd_raw_sector(*cd_next_lba, sector)) return false;
    stop_cd_read();
  }
  const uint8_t status = uint8_t(cd_reading ? 0x22u : (cd_playing ? 0x82u : 2u));
  uint8_t response[8] = {cd_stream_command(command) || command == 9u ? uint8_t(2u) : status};
  if (command == 0x13u) {
    response[1] = 1;
    response[2] = cd_last_track_bcd();
  } else if (command == 0x14u) {
    if (c->r[5] == 0u || !cd_track_time(uint8_t(am3d_lbu(c, c->r[5])), response[1], response[2])) {
      return false;
    }
  }
  am3d_sb(c, 0x800b5fbcu, status);
  const uint32_t result = c->r[6];
  if (result != 0u) {
    for (unsigned index = 0; index < 8; ++index) am3d_sb(c, result + index, response[index]);
  }
  return true;
}

static bool transfer_cd_sectors(uint32_t lba, uint32_t count, uint32_t address) {
  constexpr uint32_t sector_size = CdSector{}.size();
  const uint32_t physical = address & 0x1fffffffu;
  if ((physical & 3u) != 0u || physical >= AM3D_RAM || count == 0u ||
      count > (AM3D_RAM - physical) / sector_size) return false;

  std::vector<uint8_t> payload(size_t(count) * sector_size);
  for (uint32_t index = 0; index < count; ++index) {
    CdSector sector;
    if (!read_cd_sector(lba + index, sector)) return false;
    std::memcpy(payload.data() + index * sector_size, sector.data(), sector_size);
  }
  std::memcpy(ram + physical, payload.data(), payload.size());
  mark_covered(physical, static_cast<uint32_t>(payload.size()));
  return true;
}

static void read_cd_data(CPU *c) {
  const uint32_t count = c->r[4];
  const uint32_t address = c->r[5];
  if ((c->r[6] & ~0x80u) != 0u) {
    note_fail("cd-read-mode", c->r[6]);
    return;
  }
  const uint32_t callback = am3d_lw(c, 0x800b5f18u);
  if (callback != 0u && callback != 0x80081888u) {
    note_fail("cd-read-callback", callback);
    return;
  }
  const bool transferred = cd_next_lba && transfer_cd_sectors(*cd_next_lba, count, address);
  cd_read_result = transferred ? 0u : 0xffffffffu;
  c->r[2] = transferred;
  if (!transferred) return;

  if (cd_sectors_read == 0u) {
    cd_first_read_lba = *cd_next_lba;
    cd_first_read_address = address;
  }
  cd_sectors_read += count;
  *cd_next_lba += count;
  am3d_sb(c, 0x800b5fccu, c->r[6]);
  cd_mode = uint8_t(c->r[6]);
  if (callback != 0u) {
    const uint32_t ra = c->r[31];
    am3d_dispatch(c, callback); // The startup callback delivers the CD event.
    c->r[31] = ra;
    c->r[2] = 1;
  }
}

static void synchronize_cd_read(CPU *c) {
  const uint32_t result = c->r[5];
  if (result != 0u) {
    am3d_sb(c, result, cd_read_result == 0u ? 2u : 3u);
    for (unsigned index = 1; index < 8; ++index) am3d_sb(c, result + index, 0);
  }
  c->r[2] = cd_read_result;
}

extern "C" void am3d_poll_interrupts(CPU *c) {
  if (vsync_dispatching) return;
  if (next_vblank != 0 && (irq_status & IRQ_VBLANK) != 0u && interrupt_enabled(IRQ_VBLANK)) {
    dispatch_vblank(c);
  }
  if (cd_sync_due != 0 && clock_now() >= cd_sync_due) {
    irq_status |= IRQ_CD;
    if (interrupt_enabled(IRQ_CD)) {
      dispatch_cd_sync(c);
      if (cd_reading) cd_data_due = clock_now() + 256u;
    }
  }
  if (cd_data_due != 0 && clock_now() >= cd_data_due) {
    irq_status |= IRQ_CD;
    if (interrupt_enabled(IRQ_CD)) dispatch_cd_ready(c);
  }
  drain_cd_dma(c);
}

static void dispatch_target(CPU *c, uint32_t addr);
static bool full_view_dispatch(CPU *c, uint32_t addr);
static bool prompt_text_dispatch(CPU *c, uint32_t addr);
static bool mod_script_dispatch(CPU *c, uint32_t addr);
static bool big_shoe_dispatch(CPU *c, uint32_t addr);

extern "C" void am3d_dispatch(CPU *c, uint32_t addr) {
  if (config.dispatch_limit > 0 && call_depth >= config.dispatch_limit) {
    note_fail("dispatch-limit", addr);
    return;
  }
  if (config.host_paced_vsync && config.host_pacing_entry == addr) host_pacing_active = true;
  am3d_poll_interrupts(c);
  if (config.full_view && full_view_dispatch(c, addr)) return;
  if (prompt_words_on && prompt_text_dispatch(c, addr)) return;
  if (mod_script_dispatch(c, addr)) return;
  if (toys_dispatch(c, addr)) return;
  if (big_shoe_dispatch(c, addr)) return;
  dispatch_target(c, addr);
}

void guest_call(CPU *c, uint32_t addr) { dispatch_target(c, addr); }

// Mod scripts, see docs/research/re/mod-explode.md. The script executor
// FUN_80038be4 sends EXPLODE to FUN_8004ffc0 with the named object in a1.
// On the disc that body is jr ra and no shipped script reaches it. Here
// it runs the game's own blast, FUN_8003d4f0, at the object: the blast
// reads its weapon slot from the half word at +152 and its damage and
// radius from that slot of the weapon table at 0x800acfd8. Slot 6 is
// explosives (ExplosiveExplosionDamage, ExplosiveExplosionRadius).
static bool mod_script_dispatch(CPU *c, uint32_t addr) {
  constexpr uint32_t explode_body = 0x8004ffc0u;
  constexpr uint32_t blast = 0x8003d4f0u;
  constexpr uint32_t blast_weapon = 152u;
  constexpr uint32_t explosives = 6u;
  constexpr uint32_t explosive_radius = 0x800acfd8u + explosives * 32u + 8u;
  constexpr uint32_t blast_margin = 0x8009f0f0u;
  constexpr int32_t grid_cell = 8192;
  if (addr != explode_body) return false;
  const uint32_t object = c->r[5];
  if (object == 0u) return true;
  // The game parks objects that are not placed in collision cell (0,0),
  // half set up. A blast whose cell box reaches that cell would damage
  // them and stop the game, so it is skipped.
  const int32_t reach = int32_t(am3d_lw(c, explosive_radius)) + int32_t(am3d_lw(c, blast_margin));
  const int32_t x = int32_t(am3d_lw(c, object + 24u));
  const int32_t y = int32_t(am3d_lw(c, object + 28u));
  if (x - reach < grid_cell && y - reach < grid_cell) return true;
  const uint32_t ra = c->r[31];
  const uint32_t weapon = am3d_lhu(c, object + blast_weapon);
  am3d_sh(c, object + blast_weapon, explosives);
  c->r[4] = object;
  dispatch_target(c, blast);
  am3d_sh(c, object + blast_weapon, weapon);
  c->r[31] = ra;
  return true;
}

// Big Shoe, see big_shoe.hpp and docs/research/re/big-shoe-host.md. On
// only when a mod supplies DATA/BIGSHOE.INI. Its pieces are four items
// of the mod's MUL2.OBJ whose pickup does nothing; the mod's script
// places each once, which tells the host where they are. Reads guest
// state only, so both peers of an online match do the same.
namespace {
struct BigShoeGuest {
  int on = -1;  // -1 not read yet
  am3d::recomp::detail::BigShoeSettings settings;
  am3d::recomp::detail::BigShoeState state;
  // Pieces by item case (subtype / 10 + 1), and where each was parked.
  uint32_t shoe = 0, shadow = 0, aim = 0, reach = 0;
  int32_t park_x = 0, park_y = 0;
  int32_t ground = 0;  // the shoe's ground height at the target
};
BigShoeGuest big_shoe;
}  // namespace

static uint32_t item_case(uint32_t object) {
  using namespace am3d::recomp::detail;
  // FUN_80042b04 reads the type word at +0x6c: kind 7 is an item, and the
  // case is its subtype / 10 + 1.
  const uint32_t type = guest_word(object + 0x6cu);
  return ((type >> 17) & 0xfu) == 7u ? (type >> 11) & 0x3fu : 0u;
}

// PLACEOBJECT (FUN_8004ffc8) with coordinates: they are half words in
// units of 32, read from the guest stack. It sets the object on the
// ground and links it to its collision cell.
static void big_shoe_place(CPU *c, uint32_t object, int32_t x, int32_t y) {
  constexpr uint32_t place_object = 0x8004ffc8u;
  if (object == 0u) return;
  const uint32_t saved[4] = {c->r[4], c->r[5], c->r[6], c->r[7]};
  const uint32_t ra = c->r[31];
  const uint32_t sp = c->r[29];
  c->r[29] = sp - 32u;
  am3d_sh(c, c->r[29] + 24u, uint32_t(x >> 5) & 0xffffu);
  am3d_sh(c, c->r[29] + 26u, uint32_t(y >> 5) & 0xffffu);
  c->r[4] = object;
  c->r[5] = c->r[29] + 24u;
  c->r[6] = 0u;
  dispatch_target(c, place_object);
  c->r[29] = sp;
  c->r[31] = ra;
  for (int i = 0; i < 4; ++i) c->r[4 + i] = saved[i];
}

// A new height. FUN_80030680 then moves the object's bounding centre
// (+0x28 to +0x30) with it; the draw culls by that centre.
static void big_shoe_lift(CPU *c, uint32_t object, int32_t height) {
  constexpr uint32_t set_centre = 0x80030680u;
  const uint32_t a0 = c->r[4];
  const uint32_t ra = c->r[31];
  am3d_sw(c, object + 32u, uint32_t(height));
  c->r[4] = object;
  dispatch_target(c, set_centre);
  c->r[4] = a0;
  c->r[31] = ra;
}

static void big_shoe_park(CPU *c, uint32_t object) {
  big_shoe_place(c, object, big_shoe.park_x, big_shoe.park_y);
}

// The explosives blast, as EXPLODE runs it, with the shoe's damage and
// radius in slot 6 for the call.
static void big_shoe_blast(CPU *c, uint32_t object) {
  using namespace am3d::recomp::detail;
  constexpr uint32_t blast = 0x8003d4f0u;
  constexpr uint32_t slot = 0x800acfd8u + 6u * 32u;
  constexpr uint32_t blast_margin = 0x8009f0f0u;
  constexpr int32_t grid_cell = 8192;
  const int32_t reach = big_shoe.settings.shoe_radius + int32_t(guest_word(blast_margin));
  const int32_t x = int32_t(guest_word(object + 24u));
  const int32_t y = int32_t(guest_word(object + 28u));
  if (x - reach < grid_cell && y - reach < grid_cell) return;  // see mod_script_dispatch
  const uint32_t damage = guest_word(slot + 4u);
  const uint32_t radius = guest_word(slot + 8u);
  const uint32_t weapon = guest_word(object + 152u) & 0xffffu;
  const uint32_t saved[4] = {c->r[4], c->r[5], c->r[6], c->r[7]};
  const uint32_t ra = c->r[31];
  am3d_sw(c, slot + 4u, uint32_t(big_shoe.settings.shoe_damage));
  am3d_sw(c, slot + 8u, uint32_t(big_shoe.settings.shoe_radius));
  am3d_sh(c, object + 152u, 6u);
  c->r[4] = object;
  dispatch_target(c, blast);
  am3d_sh(c, object + 152u, weapon);
  am3d_sw(c, slot + 4u, damage);
  am3d_sw(c, slot + 8u, radius);
  for (int i = 0; i < 4; ++i) c->r[4 + i] = saved[i];
  c->r[31] = ra;
}

// The cursor moved, or the fall began.
static void big_shoe_show(CPU *c, bool fall_began) {
  using namespace am3d::recomp::detail;
  const BigShoeState &state = big_shoe.state;
  if (!fall_began) {
    big_shoe_place(c, big_shoe.aim, state.cursor.x, state.cursor.y);
    return;
  }
  std::fprintf(stderr, "big shoe: drop at (%d,%d) at %u ms\n", state.cursor.x, state.cursor.y, state.since);
  big_shoe_park(c, big_shoe.aim);
  big_shoe_park(c, big_shoe.reach);
  big_shoe_place(c, big_shoe.shadow, state.cursor.x, state.cursor.y);
  big_shoe_place(c, big_shoe.shoe, state.cursor.x, state.cursor.y);
  big_shoe.ground = int32_t(guest_word(big_shoe.shoe + 32u));
  big_shoe_lift(c, big_shoe.shoe, big_shoe.ground + big_shoe.settings.drop_height);
}

static bool big_shoe_dispatch(CPU *c, uint32_t addr) {
  using namespace am3d::recomp::detail;
  constexpr uint32_t place_object = 0x8004ffc8u;  // PLACEOBJECT
  constexpr uint32_t pickup = 0x80042b04u;        // (sarge, item)
  constexpr uint32_t sarge_input = 0x80043d18u;   // copies the pad record into a sarge
  constexpr uint32_t camera_tick = 0x80018c28u;   // once a player each update
  constexpr uint32_t level_setup = 0x8002b31cu;   // first call of a level load
  constexpr uint32_t clock = 0x800e196cu;         // milliseconds, FUN_8007d234(2)
  constexpr uint32_t mode_word = 0x8009f820u;     // 4 in a two-player match
  constexpr uint32_t pad_records = 0x800dd748u;   // 0x7c a pad; +4 held, +6 pressed, +8 released
  constexpr uint32_t pad_stride = 0x7cu;
  constexpr uint32_t note_case = 0xeu, key_case = 0xfu;
  constexpr uint32_t aim_case = 1u, shadow_case = 3u, shoe_case = 16u, reach_case = 21u;
  if (addr != place_object && addr != pickup && addr != sarge_input && addr != camera_tick &&
      addr != level_setup)
    return false;
  if (big_shoe.on < 0) {
    std::vector<uint8_t> bytes;
    big_shoe.on = read_cd_mod_file("DATA/BIGSHOE.INI", bytes) &&
                  parse_big_shoe_settings(std::string(bytes.begin(), bytes.end()), big_shoe.settings);
    if (big_shoe.on) std::fprintf(stderr, "mods: Big Shoe is on\n");
  }
  if (!big_shoe.on) return false;
  BigShoeState &state = big_shoe.state;
  const uint32_t ra = c->r[31];

  if (addr == level_setup) {
    const BigShoeSettings settings = big_shoe.settings;
    big_shoe = BigShoeGuest{};
    big_shoe.on = 1;
    big_shoe.settings = settings;
    return false;
  }
  if (addr == place_object) {
    const uint32_t object = c->r[4];
    if (object == 0u || c->r[6] != 0u) return false;
    dispatch_target(c, addr);
    c->r[31] = ra;
    uint32_t *piece = nullptr;
    switch (item_case(object)) {
    case aim_case: piece = &big_shoe.aim; break;
    case shadow_case: piece = &big_shoe.shadow; break;
    case shoe_case: piece = &big_shoe.shoe; break;
    case reach_case: piece = &big_shoe.reach; break;
    default: break;
    }
    if (piece && *piece == 0u) {
      *piece = object;
      big_shoe.park_x = int32_t(guest_word(object + 24u));
      big_shoe.park_y = int32_t(guest_word(object + 28u));
    }
    return true;
  }
  const bool ready = big_shoe.shoe && big_shoe.shadow && big_shoe.aim && big_shoe.reach &&
                     guest_word(mode_word) == 4u;
  if (!ready) return false;
  const uint32_t now = guest_word(clock);

  if (addr == pickup) {
    const uint32_t sarge = c->r[4];
    const uint32_t found = item_case(c->r[5]);
    if (state.phase != BigShoePhase::idle || (found != note_case && found != key_case)) return false;
    dispatch_target(c, addr);
    c->r[31] = ra;
    const uint32_t player = guest_word(sarge + 0x1ccu);
    if (player > 1u) return true;
    // The heading is the first row of the sarge's matrix at +4: (m01, m00).
    const int32_t forward_x = int16_t(guest_word(sarge + 4u) >> 16);
    const int32_t forward_y = int16_t(guest_word(sarge + 4u) & 0xffffu);
    const uint16_t held = uint16_t(guest_word(pad_records + player * pad_stride + 4u));
    big_shoe_start(state, player, {int32_t(guest_word(sarge + 24u)), int32_t(guest_word(sarge + 28u))},
                   forward_x, forward_y, held, now);
    big_shoe_place(c, big_shoe.reach, state.caller.x, state.caller.y);
    big_shoe_place(c, big_shoe.aim, state.cursor.x, state.cursor.y);
    std::fprintf(stderr, "big shoe: player %u (sarge %08x) aims from (%d,%d) at %u ms\n", player, sarge,
                 state.caller.x, state.caller.y, now);
    return true;
  }
  if (addr == sarge_input) {
    const uint32_t sarge = c->r[4];
    if (state.phase != BigShoePhase::aiming || guest_word(sarge + 0x1ccu) != state.player) return false;
    const uint32_t record = pad_records + state.player * pad_stride;
    const uint32_t buttons = guest_word(record + 4u);
    const uint32_t released = guest_word(record + 8u);
    const BigShoePoint before = state.cursor;
    const bool fall_began = big_shoe_aim(state, uint16_t(buttons), now, big_shoe.settings);
    if (fall_began || before.x != state.cursor.x || before.y != state.cursor.y) big_shoe_show(c, fall_began);
    // The aiming sarge sees no buttons and a centred stick.
    am3d_sw(c, record + 4u, 0u);
    am3d_sw(c, record + 8u, 0u);
    c->r[4] = sarge;
    dispatch_target(c, addr);
    am3d_sw(c, record + 4u, buttons);
    am3d_sw(c, record + 8u, released);
    c->r[31] = ra;
    return true;
  }
  // camera_tick: aiming that ran out, and the fall.
  if (state.phase == BigShoePhase::aiming) {
    if (big_shoe_aim(state, state.held, now, big_shoe.settings)) big_shoe_show(c, true);
    return false;
  }
  if (state.phase == BigShoePhase::idle) return false;
  const BigShoeFall fall = big_shoe_fall(state, now, big_shoe.settings);
  if (state.phase == BigShoePhase::falling) {
    big_shoe_lift(c, big_shoe.shoe, big_shoe.ground + fall.height);
  } else if (fall.impact) {
    big_shoe_lift(c, big_shoe.shoe, big_shoe.ground);
    big_shoe_park(c, big_shoe.shadow);
    big_shoe_blast(c, big_shoe.shoe);
    std::fprintf(stderr, "big shoe: impact\n");
  } else if (fall.done) {
    big_shoe_park(c, big_shoe.shoe);
  }
  c->r[31] = ra;
  return false;
}

// Keyboard prompts, see docs/research/re/keyboard-prompts.md. Finds the
// screen boxes of the words that name a button in the game's two text
// routines. Reads guest memory without charging time and changes no guest
// state. Returns true when it ran the call itself.
static bool prompt_text_dispatch(CPU *c, uint32_t addr) {
  using namespace am3d::recomp::detail;
  // Small font text (FUN_8007c4ec): x, y, colour, packet, then on the
  // stack size, background and the string.
  constexpr uint32_t small_font_text = 0x8007c4ecu;
  constexpr uint32_t small_font = 0x800c410cu;       // first, last, advance, line, ...
  constexpr uint32_t small_font_place = 0x800e1930u;  // x and y where the last text ended
  constexpr uint32_t display_size = 0x800b7638u;      // the DISPENV's width and height
  // Large font: one line (FUN_80060c30), one letter's model (FUN_8006f19c).
  constexpr uint32_t large_font_line = 0x80060c30u;
  constexpr uint32_t large_font_letter = 0x8006f19cu;
  constexpr uint32_t large_font_letter_return = 0x80060d40u;
  const auto text_at = [](uint32_t address, bool one_line) {
    std::string text;
    for (unsigned i = 0; i < 512u; ++i) {
      const uint32_t at = address + i;
      const char ch = char((guest_word(at & ~3u) >> ((at & 3u) * 8u)) & 0xffu);
      if (ch == 0 || (one_line && ch == '\n')) break;
      text += ch;
    }
    return text;
  };
  if (addr == small_font_text) {
    const std::string text = text_at(guest_word(c->r[29] + 24u), false);
    if (text.empty()) return false;
    const int x = c->r[4] == 0xffffffffu ? int(guest_word(small_font_place)) : int(c->r[4]);
    const int y = c->r[5] == 0xffffffffu ? int(guest_word(small_font_place + 4u)) : int(c->r[5]);
    const uint32_t size = guest_word(display_size);
    const int advance = int(guest_word(small_font + 8u) * (size & 0xffffu) / 320u);
    const int line = int(guest_word(small_font + 12u) * (size >> 16) / 240u);
    for (const auto &box : platform::small_font_word_boxes(text, x, y, advance, line))
      prompt_words_pending.push_back(box);
    return false;
  }
  // Briefing letters (FUN_80061ec4): count, then records of 72 bytes, each
  // drawn as its own line with the letter at +36 and x and y at +40.
  constexpr uint32_t briefing_letters = 0x80061ec4u;
  constexpr uint32_t briefing_count = 0x800b593cu;
  constexpr uint32_t briefing_records = 0x800d8ab8u;
  constexpr uint32_t briefing_letter_return = 0x80061f4cu;
  constexpr uint32_t large_font_glyphs = 0x80066e34u;  // model per character from ' '
  if (addr == briefing_letters && !prompt_briefing) {
    const uint32_t count = std::min(guest_word(briefing_count), 1024u);
    std::vector<platform::BriefingLetter> letters;
    for (uint32_t i = 0; i < count; ++i) {
      const uint32_t record = briefing_records + 72u * i;
      const uint32_t at = record + 36u;
      const char ch = char((guest_word(at & ~3u) >> ((at & 3u) * 8u)) & 0xffu);
      const uint8_t index = uint8_t(ch) - 32u;
      const uint32_t model = uint8_t(ch) > 32u && uint8_t(ch) < 128u ? guest_word(large_font_glyphs + 4u * index) : 0u;
      letters.push_back({record, ch, int(guest_word(record + 40u)), int(guest_word(record + 44u)),
                         model ? int(guest_word(model + 16u)) : 0});
    }
    PromptBriefing briefing;
    for (const auto &word : platform::briefing_words(letters)) {
      for (const uint32_t record : word.records) briefing.letters.emplace_back(record, briefing.boxes.size());
      briefing.boxes.push_back({word.button, INT32_MAX, INT32_MAX, INT32_MIN, INT32_MIN});
    }
    if (briefing.boxes.empty()) return false;
    prompt_briefing = &briefing;
    dispatch_target(c, addr);
    prompt_briefing = nullptr;
    for (const auto &box : briefing.boxes)
      if (box.x0 <= box.x1) prompt_words_pending.push_back(box);
    return true;
  }
  if (addr == large_font_line && prompt_briefing && c->r[31] == briefing_letter_return) {
    for (const auto &[record, box] : prompt_briefing->letters)
      if (record == c->r[4]) prompt_glyph_box = &prompt_briefing->boxes[box];
    if (!prompt_glyph_box) return false;
    dispatch_target(c, addr);
    prompt_glyph_box = nullptr;
    return true;
  }
  if (addr == large_font_line && !prompt_line) {
    PromptLine line;
    line.start = guest_word(c->r[29] + 16u);
    line.words = platform::find_prompt_words(text_at(line.start, true));
    if (line.words.empty()) return false;
    for (const auto &word : line.words)
      line.boxes.push_back({word.button, INT32_MAX, INT32_MAX, INT32_MIN, INT32_MIN});
    prompt_line = &line;
    dispatch_target(c, addr);
    prompt_line = nullptr;
    for (const auto &box : line.boxes)
      if (box.x0 <= box.x1) prompt_words_pending.push_back(box);
    return true;
  }
  if (addr == large_font_letter && c->r[31] == large_font_letter_return && prompt_line) {
    // The line routine keeps the letter's address in s1.
    const uint32_t at = c->r[17] - prompt_line->start;
    for (std::size_t i = 0; i < prompt_line->words.size(); ++i) {
      if (at >= prompt_line->words[i].begin && at < prompt_line->words[i].end)
        prompt_glyph_box = &prompt_line->boxes[i];
    }
    if (!prompt_glyph_box) return false;
    dispatch_target(c, addr);
    prompt_glyph_box = nullptr;
    return true;
  }
  return false;
}

// Full view, see full_view.hpp. Changes the arguments of the calls that
// size the split views. Runs the soldier submit as the campaign so the
// HUD takes its full-frame places, and tags each view's ordering table.
// Returns true when it ran the call itself.
static bool full_view_dispatch(CPU *c, uint32_t addr) {
  using namespace am3d::recomp::detail;
  static bool soldier_as_single = false;
  // True while the object draw runs its screen test as mode 3.
  static bool object_test_as_single = false;
  // guest_word charges no load time, so the check itself does not move timing.
  if (!soldier_as_single && !object_test_as_single && guest_word(mode_word) != split_mode) {
    full_view_projecting_view = -1;
    return false;
  }
  const uint32_t ra = c->r[31];
  switch (full_view_call(addr, ra)) {
  case FullViewCall::view_offset: c->r[5] = view_offset_y; break;
  case FullViewCall::top_rect: c->r[7] = 240u; break;
  case FullViewCall::bottom_rect: c->r[6] = 0u; break;
  case FullViewCall::top_env: am3d_sw(c, c->r[29] + 0x10u, 240u); break;
  case FullViewCall::bottom_env:
    c->r[6] -= 120u;
    am3d_sw(c, c->r[29] + 0x10u, 240u);
    break;
  case FullViewCall::help_offset: c->r[5] = help_offset_y; break;
  case FullViewCall::select_prompt: c->r[5] += prompt_shift; break;
  case FullViewCall::none: break;
  }
  full_view_projecting_view = full_view_projecting(addr, ra, full_view_projecting_view);
  if (addr == soldier_submit && !soldier_as_single) {
    soldier_as_single = true;
    am3d_sw(c, mode_word, single_mode);
    dispatch_target(c, addr);
    am3d_sw(c, mode_word, split_mode);
    soldier_as_single = false;
    return true;
  }
  if (object_test_as_single && addr == object_drawn && ra == object_drawn_ra) {
    // Past the screen test. The object's own drawing sees mode 4.
    object_test_as_single = false;
    am3d_sw(c, mode_word, split_mode);
  }
  if (addr == object_draw && !object_test_as_single && guest_word(mode_word) == split_mode) {
    // The object draw keeps the split screen's 120-line test, which in a
    // 240-line full view drops every object below the middle of the
    // screen. Characters, trees and rocks flickered as they crossed it.
    object_test_as_single = true;
    am3d_sw(c, mode_word, single_mode);
    dispatch_target(c, addr);
    // A culled object returns before the call that puts mode 4 back.
    if (object_test_as_single) am3d_sw(c, mode_word, split_mode);
    object_test_as_single = false;
    return true;
  }
  if (addr == draw_list) {
    const int outer = full_view_list;
    full_view_list = full_view_draw(addr, ra);
    dispatch_target(c, addr);
    full_view_list = outer;
    return true;
  }
  return false;
}

static void dispatch_target(CPU *c, uint32_t addr) {
  for (size_t i = 0; i < config.override_count; ++i) {
    if (config.overrides[i].address == addr) {
      note_enter(addr);
      config.overrides[i].function(c);
      note_return(addr);
      override_hits++;
      return;
    }
  }
  if (config.retail_startup && addr == 0x8008457cu) {
    note_enter(addr);
    unset_stream_ring(c);
    note_return(addr);
    override_hits++;
    return;
  }
  if (config.retail_startup && config.two_player && !config.frontend && addr == 0x8001b870u &&
      config.lookup != nullptr && config.lookup(addr) != nullptr) {
    // FUN_8001b870 stores event 6 when the PAD camera pointer is 0.
    // Direct two-player skips the frontend that fills that pointer.
    // Original split-screen setup still runs. Event 0 is play.
    note_enter(addr);
    config.lookup(addr)(c);
    if (am3d_lw(c, 0x8009f860u) == 6u) {
      // FUN_8001be8c copies INI FogZ/FogShift through FUN_80071fe4 only
      // while event is 6 (bne at 0x80023e54). Patching play to event 0
      // skips that copy, so the packet builder keeps the 0x7fff default
      // stored at 0x8001b998. FUN_80022f1c already wrote the INI words
      // at +0x24/+0x28. FUN_80071fe4 is those two stores.
      am3d_sw(c, 0x80073100u, am3d_lw(c, 0x8009f844u));
      am3d_sw(c, 0x80073104u, am3d_lw(c, 0x8009f848u));
      am3d_sw(c, 0x8009f860u, 0u);
    }
    note_return(addr);
    override_hits++;
    return;
  }
  if (config.retail_startup && config.two_player && !config.frontend && addr == 0x80065fb8u &&
      config.lookup != nullptr && config.lookup(addr) != nullptr) {
    // Local two-pad Continue has no memory-card file. Original
    // FUN_80065fb8 still runs. A zero return would skip FUN_8001ccbc.
    note_enter(addr);
    config.lookup(addr)(c);
    if (c->r[2] == 0u) c->r[2] = 1;
    note_return(addr);
    override_hits++;
    return;
  }
  if (config.retail_startup && !config.frontend && addr == 0x8005d374u) {
    // Direct ALP1 skips the INI-miss frontend at 0x800257e0.
    // Two-player still skips that scene, then runs original
    // FUN_8005e640 (Continue without loading) and FUN_8005ecb0.
    // Dummy NewCard stays through FUN_800660c0. FUN_800656f4
    // alone lets FUN_80065b94 wait on VBlank inside this skip.
    note_enter(addr);
    if (config.two_player) {
      const uint32_t ra = c->r[31];
      card_dummy_present = true;
      am3d_dispatch(c, 0x8005e640u);
      // FUN_8005ecb0 saves and restores the map index word.
      am3d_sw(c, 0x8009f828u, config.two_player_map);
      am3d_dispatch(c, 0x8005ecb0u);
      if (config.lookup != nullptr && config.lookup(0x800660c0u) != nullptr) {
        c->r[4] = 0;
        am3d_dispatch(c, 0x800660c0u);
        c->r[4] = 2;
        am3d_dispatch(c, 0x800660c0u);
      }
      card_dummy_present = false;
      c->r[31] = ra;
    }
    c->r[2] = 0;
    note_return(addr);
    override_hits++;
    return;
  }
  if (config.retail_startup && !config.frontend && addr == 0x80080c6cu &&
      (c->r[5] == 0x800bfdccu || c->r[5] == 0x800bfeccu) &&
      am3d_lw(c, 0x8009f820u) != 4u) {
    const uint32_t prefix = am3d_lw(c, c->r[17] + 200u);
    if (prefix != 0u) {
      c->r[6] = prefix;
      c->r[7] = 1u;
    }
  }
  if (config.retail_startup && (addr == 0x80092d7cu || addr == 0x80092da4u)) {
    note_enter(addr);
    dicr_word |= DMA4_ENABLE;
    note_return(addr);
    override_hits++;
    return;
  }
  if (config.retail_startup && addr == 0x8007fb1cu && is_development_unit_query(*c)) {
    // The three checks fail on retail hardware. See entry-compare-result.md.
    note_enter(addr);
    c->r[2] = 0;
    c->r[4]++;
    c->r[5]++;
    note_return(addr);
    override_hits++;
    return;
  }
  if (config.retail_startup && config.native_interrupts && addr == 0x80085e5cu) {
    note_enter(addr);
    start_vsync_interrupt(c);
    note_return(addr);
    override_hits++;
    return;
  }
  if (next_vblank != 0 && addr == 0x80085614u && interrupt_enabled(IRQ_VBLANK)) {
    note_enter(addr);
    wait_for_vblank(c);
    note_return(addr);
    override_hits++;
    return;
  }
  if (config.retail_startup && config.native_interrupts && addr == 0x8008d9dcu) {
    note_enter(addr);
    // _patch_gte fixes the early BIOS handler's missing Cause read.
    // Native interrupt state already reports Cause without that handler.
    am3d_sw(c, 0x800e3638u, c->r[31]);
    c->r[4] = 2;
    am3d_syscall(c, 0); // The original patch always exits its critical section.
    note_return(addr);
    override_hits++;
    return;
  }
  if (config.retail_startup && config.native_interrupts &&
      (addr == 0x8009023cu || addr == 0x800902a8u)) {
    note_enter(addr);
    start_memory_card(c, addr);
    note_return(addr);
    override_hits++;
    return;
  }
  if (config.retail_startup && config.native_interrupts && addr == 0x80083194u) {
    note_enter(addr);
    initialize_cd(c);
    note_return(addr);
    override_hits++;
    return;
  }
  if (config.retail_startup && addr == 0x80083058u) {
    note_enter(addr);
    initialize_cd_volume(c);
    note_return(addr);
    override_hits++;
    return;
  }
  if (config.retail_startup && addr == 0x80082efcu) {
    note_enter(addr);
    for (unsigned index = 0; index < 4; ++index) {
      cd_audio_matrix[index] = uint8_t(am3d_lbu(c, c->r[4] + index));
    }
    c->r[2] = 0;
    note_return(addr);
    override_hits++;
    return;
  }
  if (config.retail_startup && addr == 0x80082f84u) {
    note_enter(addr);
    flush_cd(c);
    note_return(addr);
    override_hits++;
    return;
  }
  if (config.retail_startup && addr == 0x800849acu) {
    note_enter(addr);
    fill_stream_ring(c);
    note_return(addr);
    override_hits++;
    return;
  }
  const uint32_t cd_command = c->r[4] & 0xffu;
  if (config.retail_startup && (addr == 0x80081cd8u || addr == 0x80082af0u) &&
      native_cd_command(cd_command)) {
    note_enter(addr);
    const bool accepted = control_cd(c, cd_command);
    if (addr == 0x80082af0u && accepted && (cd_command == 2u || cd_command == 0x15u) &&
        am3d_lw(c, 0x800b5fb0u) != 0u) {
      // Allow the initiating SDK call to return before delivering completion.
      cd_sync_due = clock_now() + 256u;
    }
    c->r[2] = addr == 0x80081cd8u ? uint32_t(accepted) : (accepted ? 0u : 0xffffffffu);
    note_return(addr);
    override_hits++;
    return;
  }
  if (config.retail_startup && addr == 0x80082af0u) {
    note_fail("cd-command", cd_command);
    return;
  }
  if (config.retail_startup && addr == 0x800834dcu) {
    note_enter(addr);
    const uint32_t words = c->r[5];
    const bool copied = copy_cd_getsector(c->r[4], words);
    c->r[2] = copied ? 0u : 1u;
    if (copied) {
      cd_dma_bcr = words | 0x10000u;
      finish_dma_irq(3);
    }
    note_return(addr);
    override_hits++;
    drain_cd_dma(c);
    return;
  }
  if (config.retail_startup && (addr == 0x80083f0cu || addr == 0x800840a8u)) {
    note_enter(addr);
    if (addr == 0x80083f0cu) read_cd_data(c);
    else synchronize_cd_read(c);
    note_return(addr);
    override_hits++;
    return;
  }
  // The USA ClearOTagR wrapper delegates the reverse-chain write here.
  if (config.native_libgpu && addr == 0x80087a80u) {
    const uint32_t count = c->r[5];
    const uint32_t last = c->r[4] + count * 4u - 4u;
    if (clear_reverse_ordering_table(last, dma6_word_count(count))) {
      note_enter(addr);
      finish_dma_irq(6);
      c->r[2] = count;
      note_return(addr);
      override_hits++;
      return;
    }
  }
  if (CompiledFunction function = config.lookup ? config.lookup(addr) : nullptr) {
    note_enter(addr);
    function(c);
    note_return(addr);
    return;
  }
  snap_cpu(c);
  uint32_t site = c->pc >= 4u ? c->pc - 4u : c->pc;
  uint32_t insn = 0;
  if (resume_hook && resume_hook(c, addr)) return;
  const char *kind = "jal";
  if (quiet_word(site, &insn)) {
    uint32_t op = insn >> 26;
    uint32_t funct = insn & 0x3fu;
    if (op == 0x02u) kind = "j";
    else if (op == 0u && (funct == 8u || funct == 9u)) kind = "jalr";
  }
  fprintf(stderr, "diagnostic unresolved 0x%08x\n", addr);
  record_unresolved(site, addr, kind, "no-host-and-no-body");
  failures++;
  if (have_jump) longjmp(stop_jump, 1);
  if (config.stop_on_unresolved) std::exit(EXIT_FAILURE);
}
static void write_console(CPU *c) {
  const uint32_t address = c->r[5];
  const uint32_t count = c->r[6];
  const uint32_t phys = address & 0x1fffffffu;
  if (count == 0u) {
    c->r[2] = 0;
    return;
  }
  if (phys > AM3D_RAM || count > AM3D_RAM - phys) {
    c->r[2] = 0xffffffffu;
    return;
  }
  if (cover_on && std::memchr(covered + phys, 0, count)) {
    uncovered_load(c, first_uncovered(address, count), "write");
    return;
  }
  const auto written = std::fwrite(ram + phys, 1, count, stdout);
  c->r[2] = written == 0 && std::ferror(stdout) ? 0xffffffffu : (uint32_t)written;
}

static uint32_t open_event(const CPU *c) {
  if (c->r[6] != EVENT_CALLBACK && c->r[6] != EVENT_LATCH) return 0xffffffffu;
  for (size_t slot = 0; slot < bios_events.size(); ++slot) {
    if (bios_events[slot].status == EventStatus::free) {
      bios_events[slot] = {EventStatus::disabled, c->r[4], c->r[5], c->r[6], c->r[7]};
      return EVENT_HANDLE_BASE + static_cast<uint32_t>(slot);
    }
  }
  return 0xffffffffu;
}

static BiosEvent *find_event(uint32_t handle) {
  const uint32_t slot = handle - EVENT_HANDLE_BASE;
  if (slot >= bios_events.size() || bios_events[slot].status == EventStatus::free) return nullptr;
  return &bios_events[slot];
}

static void deliver_event(CPU *c, uint32_t type, uint32_t spec) {
  const uint32_t ra = c->r[31];
  for (auto &event : bios_events) {
    if (event.status != EventStatus::active || event.type != type || event.spec != spec) continue;
    if (event.mode == EVENT_LATCH) {
      event.status = EventStatus::ready;
    } else if (event.callback != 0u) {
      am3d_dispatch(c, event.callback);
      c->r[31] = ra;
    }
  }
}

static bool dispatch_bios_event(CPU *c, uint32_t selector) {
  switch (selector) {
    case 0x07u:
      deliver_event(c, c->r[4], c->r[5]);
      return true;
    case 0x08u:
      c->r[2] = open_event(c);
      return true;
    case 0x09u:
      if (auto *event = find_event(c->r[4])) event->status = EventStatus::free;
      c->r[2] = 1;
      return true;
    case 0x0bu: {
      auto *event = find_event(c->r[4]);
      const bool ready = event && event->status == EventStatus::ready;
      if (ready) event->status = EventStatus::active;
      c->r[2] = ready;
      return true;
    }
    case 0x0cu:
      if (auto *event = find_event(c->r[4])) event->status = EventStatus::active;
      c->r[2] = 1;
      return true;
    case 0x0du:
      if (auto *event = find_event(c->r[4])) event->status = EventStatus::disabled;
      c->r[2] = 1;
      return true;
    case 0x20u:
      for (auto &event : bios_events) {
        if (event.status == EventStatus::ready && event.type == c->r[4] && event.spec == c->r[5]) {
          event.status = EventStatus::active;
        }
      }
      return true;
    default:
      return false;
  }
}

extern "C" void am3d_bios(CPU *c, uint32_t table) {
  const uint32_t selector = c->r[9] & 0xffu;
  if (config.native_interrupts && table == 0xb0u && dispatch_bios_event(c, selector)) return;
  if (config.retail_startup && config.native_interrupts && table == 0xa0u &&
      (selector == 0x55u || selector == 0x70u)) {
    // _bu_init makes the backup device available after InitCARD and StartCARD.
    if (card_status == CardStatus::started || card_status == CardStatus::backup_ready) {
      card_status = CardStatus::backup_ready;
    } else {
      note_fail("card-backup-order", selector);
    }
    return;
  }
  if (config.retail_startup && config.native_interrupts && table == 0xa0u && selector == 0xabu) {
    const bool valid_port = c->r[4] == 0u || c->r[4] == 0x10u;
    const bool started = card_status == CardStatus::started || card_status == CardStatus::backup_ready;
    const bool accepted = valid_port && started && card_info_vblanks == 0;
    // The native startup profile has no inserted cards. The request
    // finishes through the BIOS events after two VBlank services.
    if (accepted) card_info_vblanks = 2;
    c->r[2] = accepted;
    return;
  }
  if (config.retail_startup && config.native_interrupts &&
      ((table == 0xb0u && selector == 0x50u) || (table == 0xa0u && selector == 0xadu))) {
    // _new_card acknowledges McErrNewCard. Local two-player Continue
    // reaches it through original MemCardAccept. No card image.
    const bool started = card_status == CardStatus::started || card_status == CardStatus::backup_ready;
    c->r[2] = started;
    return;
  }
  if (config.retail_startup && config.native_interrupts &&
      ((table == 0xa0u && (selector == 0xacu || selector == 0xaeu || selector == 0xafu)) ||
       (table == 0xb0u && (selector == 0x4eu || selector == 0x4fu)))) {
    // Dummy formatted-card load, write, and read. Empty-slot TIMEOUT
    // still completes the request. Continue uses NewCard then IO.
    const bool valid_port = c->r[4] == 0u || c->r[4] == 0x10u;
    const bool started = card_status == CardStatus::started || card_status == CardStatus::backup_ready;
    const bool accepted = valid_port && started && card_info_vblanks == 0;
    if (accepted) card_info_vblanks = 2;
    c->r[2] = accepted;
    return;
  }
  if (config.native_libgpu && table == 0xa0u && selector == 0x49u) {
    // GPU_cw synchronizes DMA before writing into the ordered GP0 stream.
    // Supported DMA submissions drain synchronously. A busy channel here
    // is an unfinished transfer the host cannot complete.
    if ((dma2_chcr & DMA2_CHCR_BUSY) != 0u) {
      note_fail("gpu-cw-dma", dma2_chcr);
      return;
    }
    store_bytes(0x1f801810u, 4, c->r[4], "gpu-cw");
    c->r[2] = 0;
    return;
  }
  if (config.native_interrupts && table == 0xb0u && selector == 0x19u) {
    // A HookEntryInt buffer uses the guest setjmp layout (12 words).
    const uint32_t address = c->r[4];
    const uint32_t physical = address & 0x1fffffffu;
    if ((physical & 3u) != 0 || physical > AM3D_RAM - 12u * 4u) {
      note_fail("exception-hook", address);
      return;
    }
    exception_hook = address;
    return;
  }
  if (config.native_interrupts && table == 0xb0u && selector == 0x5bu) {
    pad_irq_auto_ack = c->r[4] != 0;
    return;
  }
  if (config.native_interrupts && table == 0xc0u && selector == 0x02u) {
    enqueue_int_rp(c);
    return;
  }
  if (config.native_interrupts && table == 0xc0u && selector == 0x03u) {
    dequeue_int_rp(c);
    return;
  }
  if (config.native_interrupts && table == 0xc0u && selector == 0x0au && c->r[4] < 4u) {
    uint32_t &flag = counter_irq_auto_ack[c->r[4]];
    c->r[2] = flag;
    flag = c->r[5];
    return;
  }
  if (config.native_interrupts && table == 0xa0u && (selector == 0x56u || selector == 0x72u)) {
    // _96_remove dequeues BIOS CD handlers. The native kernel installs none.
    return;
  }
  if ((table == 0xa0u && selector == 0x03u) ||
      (table == 0xb0u && selector == 0x35u)) {
    if (c->r[4] == 1u) {
      write_console(c);
      return;
    }
  }
  note_fail("bios", (table << 8u) | selector);
}
extern "C" void am3d_mult(CPU *c, uint32_t rs, uint32_t rt) {
  charge_cpu(CYCLES_MULT_EXTRA);
  int64_t prod = (int64_t)(int32_t)rs * (int64_t)(int32_t)rt;
  c->lo = (uint32_t)prod;
  c->hi = (uint32_t)((uint64_t)prod >> 32);
  hi_defined = 1;
  lo_defined = 1;
}
extern "C" void am3d_multu(CPU *c, uint32_t rs, uint32_t rt) {
  charge_cpu(CYCLES_MULT_EXTRA);
  uint64_t prod = (uint64_t)rs * (uint64_t)rt;
  c->lo = (uint32_t)prod;
  c->hi = (uint32_t)(prod >> 32);
  hi_defined = 1;
  lo_defined = 1;
}
extern "C" void am3d_add(CPU *c, int rd, uint32_t rs, uint32_t rt) {
  /* R3000 ADD/ADDI trap when the signed sum is not a 32-bit value.
     ExcCode is Ovf (0x0c). rd is left unchanged. This runtime does not
     enter the BIOS handler. */
  uint32_t sum = rs + rt;
  if ((~(rs ^ rt) & (rs ^ sum) & 0x80000000u) != 0u) {
    note_fail("add", c->pc);
    return;
  }
  if (rd != 0) c->r[rd] = sum;
}
extern "C" void am3d_sub(CPU *c, int rd, uint32_t rs, uint32_t rt) {
  uint32_t diff = rs - rt;
  if (((rs ^ rt) & (rs ^ diff) & 0x80000000u) != 0u) {
    note_fail("sub", c->pc);
    return;
  }
  if (rd != 0) c->r[rd] = diff;
}
extern "C" void am3d_div(CPU *c, uint32_t rs, uint32_t rt) {
  charge_cpu(CYCLES_DIV_EXTRA);
  int32_t divisor = (int32_t)rt;
  int32_t dividend = (int32_t)rs;
  if (divisor == 0) {
    c->lo = dividend < 0 ? 1u : 0xffffffffu;
    c->hi = rs;
    hi_defined = 1;
    lo_defined = 1;
    return;
  }
  if (dividend == (int32_t)0x80000000u && divisor == -1) {
    c->lo = 0x80000000u;
    c->hi = 0u;
    hi_defined = 1;
    lo_defined = 1;
    return;
  }
  c->lo = (uint32_t)(dividend / divisor);
  c->hi = (uint32_t)(dividend % divisor);
  hi_defined = 1;
  lo_defined = 1;
}
extern "C" void am3d_divu(CPU *c, uint32_t rs, uint32_t rt) {
  charge_cpu(CYCLES_DIV_EXTRA);
  if (rt == 0u) {
    c->lo = 0xffffffffu;
    c->hi = rs;
    hi_defined = 1;
    lo_defined = 1;
    return;
  }
  c->lo = rs / rt;
  c->hi = rs % rt;
  hi_defined = 1;
  lo_defined = 1;
}
extern "C" uint32_t am3d_get_hi(CPU *c) {
  if (strict_missing && !hi_defined) {
    missing_stop(c, 0, "hi", "uncaptured");
    return 0;
  }
  return c->hi;
}
extern "C" void am3d_set_hi(CPU *c, uint32_t value) {
  c->hi = value;
  hi_defined = 1;
}
extern "C" uint32_t am3d_get_lo(CPU *c) {
  if (strict_missing && !lo_defined) {
    missing_stop(c, 0, "lo", "uncaptured");
    return 0;
  }
  return c->lo;
}
extern "C" void am3d_set_lo(CPU *c, uint32_t value) {
  c->lo = value;
  lo_defined = 1;
}
extern "C" uint32_t am3d_get_fp(CPU *c) {
  if (strict_missing && !fp_defined) {
    missing_stop(c, 0, "fp", "uncaptured");
    return 0;
  }
  return c->r[30];
}
extern "C" void am3d_set_fp(CPU *c, uint32_t value) {
  c->r[30] = value;
  fp_defined = 1;
}
extern "C" void am3d_syscall(CPU *c, uint32_t code) {
  const uint32_t selector = c->r[4];
  if (config.native_interrupts && (selector == 1u || selector == 2u)) {
    constexpr uint32_t irq_enable = (1u << 10) | 1u;
    // The exception entry and return copy the previous mode to the old mode.
    cop0_status = (cop0_status & ~0x30u) | ((cop0_status & 0x0cu) << 2u);
    if (selector == 1u) {
      c->r[2] = (cop0_status & irq_enable) == irq_enable;
      cop0_status &= ~irq_enable;
    } else {
      cop0_status |= irq_enable;
    }
    return;
  }
  note_fail("syscall", config.native_interrupts ? selector : code);
}
extern "C" void am3d_break(CPU *c, uint32_t code) { (void)c; note_fail("break", code); }
extern "C" void am3d_cop(CPU *c, uint32_t word) {
  uint32_t op = (word >> 26) & 0x3fu;
  gte_trace_pc = c->pc;
  uint32_t rs = (word >> 21) & 31u;
  uint32_t rt = (word >> 16) & 31u;
  uint32_t rd = (word >> 11) & 31u;
  if (op == 0x12u && ((word >> 25) & 1u)) {
    uint32_t cmd = word & 0x3fu;
    if (span_open) span_gte++;
    charge_cpu(gte_extra_cycles(cmd));
    if (cmd == 0x06u) { nclip_run(); return; }
    if (cmd == 0x01u) { rtps_run(c, word); return; }
    if (cmd == 0x30u) { rtpt_run(word); return; }
    if (cmd == 0x12u) { mvmva_run(word); return; }
    if (cmd == 0x1eu) { ncs_run(word); return; }
    if (cmd == 0x3du) { gpf_run(word); return; }
    if (cmd == 0x3eu) { gpl_run(word); return; }
    if (cmd == 0x0cu) { op_run(word); return; }
    if (cmd == 0x28u) { sqr_run(word); return; }
  }
  if (op == 0x12u && ((word >> 25) & 1u) == 0u && rs == 0u) {
    cop_move_issue((int)rt, cop2_read_data(rd));
    return;
  }
  if (op == 0x12u && ((word >> 25) & 1u) == 0u && rs == 2u) {
    cop_move_issue((int)rt, cop2c[rd]);
    return;
  }
  if (op == 0x12u && ((word >> 25) & 1u) == 0u && rs == 4u) {
    cop2_write_data(rd, gpr(c, rt));
    return;
  }
  if (op == 0x12u && ((word >> 25) & 1u) == 0u && rs == 6u) {
    cop2_ctc2(rd, gpr(c, rt));
    return;
  }
  if (op == 0x32u || op == 0x3au) {
    int32_t imm = (int16_t)(word & 0xffffu);
    uint32_t addr = gpr(c, rs) + (uint32_t)imm;
    if (op == 0x32u) cop2_write_data(rt, load_bytes(c, addr, 4, 0, "lwc2"));
    else {
      store_bytes(addr, 4, cop2_read_data(rt), "swc2");
      if (rt >= 12u && rt <= 14u && gte_trace_on())
        fprintf(gte_trace_fp, "W %08x %u %08x\n", addr, gte_sxy_id[rt - 12u], c->pc);
    }
    return;
  }
  cop_stop(c, word);
}
extern "C" uint32_t am3d_lb(CPU *c, uint32_t addr) { return load_bytes(c, addr, 1, 1, "lb"); }
extern "C" uint32_t am3d_lbu(CPU *c, uint32_t addr) { return load_bytes(c, addr, 1, 0, "lbu"); }
extern "C" uint32_t am3d_lh(CPU *c, uint32_t addr) { return load_bytes(c, addr, 2, 1, "lh"); }
extern "C" uint32_t am3d_lhu(CPU *c, uint32_t addr) { return load_bytes(c, addr, 2, 0, "lhu"); }
extern "C" uint32_t am3d_lw(CPU *c, uint32_t addr) { return load_bytes(c, addr, 4, 0, "lw"); }

/* Little-endian LWL/LWR/SWL/SWR. The address names one byte.
   LWL merges that byte, and the bytes down to the aligned word, into the
   high end of the register. LWR merges that byte, and the bytes up through
   the aligned word, into the low end. Bytes outside that span stay.
   SWL and SWR write the same span and mark those bytes.
   A needed byte that is uncovered, or unknown scratch, stops the load.
   The register is left as it was. */
extern "C" void am3d_lwl(CPU *c, int rt, uint32_t addr) {
  uint32_t n = (addr & 3u) + 1u;
  uint32_t aligned = addr & ~3u;
  int before = failures;
  uint32_t part = load_bytes(c, aligned, n, 0, "lwl");
  if (failures != before || rt == 0) return;
  if (n == 4u) {
    c->r[rt] = part;
  } else {
    uint32_t shift = (4u - n) * 8u;
    c->r[rt] = (c->r[rt] & (0xffffffffu >> (n * 8u))) | (part << shift);
  }
  if (!unaligned_lwl_seen) {
    unaligned_lwl_seen = 1;
    unaligned_lwl_addr = addr;
    unaligned_lwl_value = c->r[rt];
  }
}
extern "C" void am3d_lwr(CPU *c, int rt, uint32_t addr) {
  uint32_t n = 4u - (addr & 3u);
  int before = failures;
  uint32_t part = load_bytes(c, addr, n, 0, "lwr");
  if (failures != before || rt == 0) return;
  if (n == 4u) {
    c->r[rt] = part;
  } else {
    uint32_t keep = 0xffffffffu << (n * 8u);
    c->r[rt] = (c->r[rt] & keep) | (part & ~keep);
  }
  if (!unaligned_lwr_seen) {
    unaligned_lwr_seen = 1;
    unaligned_lwr_addr = addr;
    unaligned_lwr_value = c->r[rt];
  }
}
extern "C" void am3d_sb(CPU *c, uint32_t addr, uint32_t value) { (void)c; store_bytes(addr, 1, value, "sb"); }
extern "C" void am3d_sh(CPU *c, uint32_t addr, uint32_t value) { (void)c; store_bytes(addr, 2, value, "sh"); }
extern "C" void am3d_sw(CPU *c, uint32_t addr, uint32_t value) { (void)c; store_bytes(addr, 4, value, "sw"); }
extern "C" void am3d_swl(CPU *c, int rt, uint32_t addr) {
  uint32_t n = (addr & 3u) + 1u;
  uint32_t aligned = addr & ~3u;
  uint32_t value = gpr(c, (uint32_t)rt);
  if (n != 4u) value >>= (4u - n) * 8u;
  int before = failures;
  store_bytes(aligned, n, value, "swl");
  if (failures != before) return;
  if (unaligned_swl_count == 0) unaligned_swl_addr = addr;
  unaligned_swl_count++;
}
extern "C" void am3d_swr(CPU *c, int rt, uint32_t addr) {
  uint32_t n = 4u - (addr & 3u);
  int before = failures;
  store_bytes(addr, n, gpr(c, (uint32_t)rt), "swr");
  if (failures != before) return;
  if (unaligned_swr_count == 0) unaligned_swr_addr = addr;
  unaligned_swr_count++;
}
extern "C" uint32_t am3d_mfc0(CPU *c, int rd) {
  (void)c;
  if (config.native_interrupts && rd == 12) return cop0_status;
  if (config.native_interrupts && rd == 13) return (irq_status & imask_half) != 0 ? 1u << 10 : 0;
  /* Register 14 is EPC. No exception was taken, so the read is 0. */
  if (rd == 14) return 0;
  note_fail("mfc0", (uint32_t)rd);
  return 0;
}
extern "C" void am3d_mtc0(CPU *c, int rd, uint32_t value) {
  (void)c;
  if (config.native_interrupts && rd == 12) {
    cop0_status = value;
    return;
  }
  note_fail("mtc0", value);
}
extern "C" void am3d_rfe(CPU *c) { (void)c; note_fail("rfe", 0); }

uint32_t read32(uint32_t addr) {
  int pad = scratch_off(addr, 4);
  const uint8_t *src = ram;
  int off;
  if (pad >= 0) {
    for (uint32_t i = 0; i < 4u; i++) if (scratch_kind[pad + i] == 0) return 0;
    src = scratch;
    off = pad;
  } else {
    if (pad == -2) return 0;
    off = phys_of(addr, 4, "read");
    if (off < 0) return 0;
  }
  return (uint32_t)src[off] | ((uint32_t)src[off + 1] << 8) |
         ((uint32_t)src[off + 2] << 16) | ((uint32_t)src[off + 3] << 24);
}

int map_exe(const char *path, uint32_t load, uint32_t size) {
  FILE *file = fopen(path, "rb");
  if (!file) return 1;
  if (fseek(file, 0x800, SEEK_SET) != 0) { fclose(file); return 1; }
  int off = phys_of(load, size, "image");
  if (off < 0) { fclose(file); return 1; }
  size_t got = fread(ram + off, 1, size, file);
  fclose(file);
  if (got == size && cover_on) mark_covered(load, size);
  return got == size ? 0 : 1;
}

int map_image(const char *path) {
  FILE *file = fopen(path, "rb");
  if (!file) return 1;
  size_t got = fread(ram, 1, (size_t)AM3D_RAM, file);
  int extra = fgetc(file);
  fclose(file);
  if (got != (size_t)AM3D_RAM || extra != EOF) return 1;
  memset(covered, 1, sizeof covered);
  return 0;
}

uint32_t cop_mfc2(int rt, int rd) {
  return (0x12u << 26) | ((uint32_t)rt << 16) | ((uint32_t)rd << 11);
}
uint32_t cop_mtc2(int rt, int rd) {
  return (0x12u << 26) | (4u << 21) | ((uint32_t)rt << 16) | ((uint32_t)rd << 11);
}
uint32_t cop_lwc2(int rs, int rt, int off) {
  return (0x32u << 26) | ((uint32_t)rs << 21) | ((uint32_t)rt << 16) | ((uint32_t)off & 0xffffu);
}
uint32_t cop_swc2(int rs, int rt, int off) {
  return (0x3au << 26) | ((uint32_t)rs << 21) | ((uint32_t)rt << 16) | ((uint32_t)off & 0xffffu);
}
uint32_t cop_cfc2(int rt, int rd) {
  return (0x12u << 26) | (2u << 21) | ((uint32_t)rt << 16) | ((uint32_t)rd << 11);
}
uint32_t cop_ctc2(int rt, int rd) {
  return (0x12u << 26) | (6u << 21) | ((uint32_t)rt << 16) | ((uint32_t)rd << 11);
}

void cop_gpr_settle(CPU *c) {
  cop_move_tick(c);
  cop_move_tick(c);
}

void print_measure(const char *phase) {
  printf("measure phase=%s entered=%d unresolved=%d kind=%s caller=0x%08x target=0x%08x why=%s pc=0x%08x ra=0x%08x a0=0x%08x a1=0x%08x a2=0x%08x a3=0x%08x v0=0x%08x v1=0x%08x s0=0x%08x s1=0x%08x sp=0x%08x overrides=%d entered_addrs=",
         phase, entered_count, unresolved_count, stop_kind, stop_caller, stop_target, stop_why,
         snap_pc, snap_ra, snap_a0, snap_a1, snap_a2, snap_a3, snap_v0, snap_v1, snap_s0, snap_s1, snap_sp,
         override_hits);
  for (int i = 0; i < entered_count; i++) printf("%s0x%08x", i ? "," : "", entered_addrs[i]);
  printf("\n");
}

} // namespace am3d::recomp::detail

bool am3d::recomp::full_view_live() {
  using namespace am3d::recomp::detail;
  return config.full_view && guest_word(mode_word) == split_mode;
}

void am3d::recomp::configure_runtime(const RuntimeConfig& options) {
  detail::config = options;
  detail::reset_host_clock();
  detail::digital_pad2_connected = options.two_player;
  detail::digital_pad2_buttons = 0xffff;
}

void am3d::recomp::apply_host_pad(bool connected, uint16_t buttons) {
  detail::digital_pad_connected = connected;
  detail::digital_pad_buttons = connected ? buttons : uint16_t(0xffff);
}

void am3d::recomp::apply_host_pad2(bool connected, uint16_t buttons) {
  detail::digital_pad2_connected = connected;
  detail::digital_pad2_buttons = connected ? buttons : uint16_t(0xffff);
}

void am3d::recomp::set_host_audio_sink(HostAudioSink sink, void *user) {
  detail::audio_sink = sink;
  detail::audio_user = user;
}

void am3d::recomp::credit_host_vsync(unsigned frames) {
  if (frames == 0) return;
  std::lock_guard<std::mutex> lock(detail::host_clock_mutex);
  detail::host_vsync_credits += frames;
  detail::host_clock_cv.notify_all();
}

bool am3d::recomp::host_vsync_wait_pending() {
  std::lock_guard<std::mutex> lock(detail::host_clock_mutex);
  return detail::host_vsync_waiting && detail::host_vsync_credits == 0;
}

bool am3d::recomp::host_guest_stopped() {
  std::lock_guard<std::mutex> lock(detail::host_clock_mutex);
  return detail::guest_stopped;
}

void am3d::recomp::mark_host_guest_stopped() {
  std::lock_guard<std::mutex> lock(detail::host_clock_mutex);
  detail::guest_stopped = true;
  detail::host_clock_cv.notify_all();
}

void am3d::recomp::request_host_stop() {
  std::lock_guard<std::mutex> lock(detail::host_clock_mutex);
  detail::host_stop = true;
  detail::host_clock_cv.notify_all();
}

bool am3d::recomp::wait_host_frame_boundary(unsigned timeout_ms) {
  std::unique_lock<std::mutex> lock(detail::host_clock_mutex);
  const auto ready = [] {
    return (detail::host_vsync_waiting && detail::host_vsync_credits == 0) ||
           detail::guest_stopped || detail::host_stop;
  };
  if (timeout_ms == 0) {
    detail::host_clock_cv.wait(lock, ready);
    return true;
  }
  return detail::host_clock_cv.wait_for(lock, std::chrono::milliseconds(timeout_ms), ready);
}
