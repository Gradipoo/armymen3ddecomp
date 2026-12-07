// Snapshot of build/f3/host.cpp. That file is gitignored.
// end_load writes the load result before the next instruction.
// swl/swr use the little-endian byte model.
// Getstat, GetTN, and GetTD return 0x22 while ReadN or ReadS is active,
// and those queries do not cancel the sector clock.
// GetTN and GetTD report the cue's track table. Play (0x03) starts CD-DA.
// A report INT1 carries absolute minute and second in bytes 3 and 4.
// AutoPause raises INT4 at the next track. Otherwise INT4 is the lead-out.
// INT1 during ReadN or ReadS still feeds the next sector on the sector clock.
// Card ops complete after two NTSC frames. Empty ports time out.
// Delivery of SwCARD and HwCARD is from the card pump, not the CD interrupt.

#include "host.hpp"

#ifdef AM3D_HYBRID_SDL
bool hybrid_sdl_present(const uint16_t* vram, int x, int y, int width, int height);
bool hybrid_sdl_events(bool wait);
#endif

extern "C" {
#include "../src/game/fn_80045aa8.h"
#include "../src/cd/file_layer.h"
#include "../src/platform/resolver.h"
}

#include <algorithm>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <string>
#include <algorithm>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace {

constexpr uint32_t k_ram = 0x200000;
uint8_t g_ram[k_ram];
uint8_t g_scratch[0x400];
uint8_t g_bios[0x80000];
bool g_bios_ok = false;

uint32_t g_i_stat = 0;
uint32_t g_i_mask = 0;
uint32_t g_dpcr = 0x07654321;
uint32_t g_dicr = 0;
uint32_t g_dma_seq = 0;

struct Dma {
    uint32_t madr = 0;
    uint32_t bcr = 0;
    uint32_t chcr = 0;
};
Dma g_dma[7];

uint32_t g_int_rp[4]{};
uint32_t g_hook_buf = 0;
bool g_in_trap = false;
bool g_in_irq = false;
uint32_t g_ra_slot = 0;
uint32_t g_ra_good = 0;
bool g_ra_hot = false;
int g_ra_hits = 0;
uint32_t g_fn_slot = 0;
uint32_t g_fn_good = 0;
bool g_fn_hot = false;
bool g_fn_saved = false;
uint32_t g_fn_target = 0;
bool g_fn_saw_back = false;
uint32_t g_jr_target = 0;
bool g_saw_epi = false;
int g_fn_hits = 0;
int g_mcpy_n = 0;
bool g_in_cd_dma = false;

struct File {
    std::string name;
    std::vector<uint8_t> data;
    uint32_t pos = 0;
};
std::vector<File> g_files(1);

struct Event {
    uint32_t cls = 0;
    uint32_t spec = 0;
    uint32_t mode = 0;
    uint32_t func = 0;
    bool enabled = false;
};
std::vector<Event> g_events(1);

std::string g_log;
uint32_t g_cd_lba = 0;
bool g_saw_pal = false;
uint32_t g_cmd_sp = 0;
bool g_slots_logged = false;
bool g_log_sr = false;
uint32_t g_legal_vblank = 0;
std::unordered_set<uint32_t> g_cover;
bool g_flip_saved = false;
bool g_legal_saved = false;
bool g_title_saved = false;
uint32_t g_legal_mark = 0;
uint16_t g_vram[1024 * 512];
int g_img_on = 0;
int g_img_x = 0;
int g_img_y = 0;
int g_img_w = 0;
int g_img_h = 0;
int g_img_i = 0;
int g_disp_x = 0;
int g_disp_y = 0;
int g_disp_w = 0;
int g_disp_h = 0;
int g_disp_set = 0;

#ifdef AM3D_HYBRID_SDL
bool g_display_enabled = false;
bool g_sdl_presented = false;
bool g_sdl_closed = false;
uint32_t g_display_mode = 0;
int g_display_dots = 0;
#endif

static void vram_put(uint32_t word) {
    if (!g_img_on || g_img_w <= 0 || g_img_h <= 0) return;
    for (int half = 0; half < 2; half++) {
        int p = g_img_i++;
        int x = g_img_x + (p % g_img_w);
        int y = g_img_y + (p / g_img_w);
        if ((unsigned)x < 1024u && (unsigned)y < 512u)
            g_vram[y * 1024 + x] = static_cast<uint16_t>(word >> (16 * half));
        if (g_img_i >= g_img_w * g_img_h) {
            g_img_on = 0;
            break;
        }
    }
}

static void vram_gp0(uint32_t val) {
    static int left = 0;
    static uint32_t cmd = 0;
    static uint32_t buf[3];
    static int n = 0;
    if (g_img_on) {
        vram_put(val);
        return;
    }
    if (left == 0) {
        cmd = val;
        buf[0] = val;
        n = 1;
        uint8_t op = static_cast<uint8_t>(val >> 24);
        left = op == 0xa0 ? 2 : 0;
        return;
    }
    if (n < 3) buf[n] = val;
    n++;
    left--;
    if (left == 0 && static_cast<uint8_t>(cmd >> 24) == 0xa0) {
        g_img_x = static_cast<int>(buf[1] & 0x3ffu);
        g_img_y = static_cast<int>((buf[1] >> 16) & 0x1ffu);
        g_img_w = static_cast<int>(buf[2] & 0xffffu);
        g_img_h = static_cast<int>((buf[2] >> 16) & 0xffffu);
        if (g_img_w == 0) g_img_w = 1024;
        if (g_img_h == 0) g_img_h = 512;
        g_img_i = 0;
        g_img_on = 1;
    }
}

std::vector<uint32_t> g_stage1;
std::unordered_set<uint32_t> g_stage1_set;
std::unordered_set<uint32_t> g_stage1_entered;
std::unordered_set<uint32_t> g_stage1_left;
std::unordered_map<uint32_t, int> g_stage1_calls;
std::ofstream g_stage1_out;
std::unordered_map<uint32_t, int> g_stage1_mem;
std::unordered_set<uint64_t> g_stage1_branch;

struct LibOut {
    uint32_t addr = 0;
    std::vector<uint8_t> bytes;
    int total = 0;
};

struct LibFrame {
    uint32_t fn = 0;
    uint32_t target = 0;
    uint32_t arg[4]{};
    uint32_t active = 0;
    std::vector<LibOut> outs;
};

std::vector<LibFrame> g_lib_stack;

struct CdWatch {
    uint32_t target;
    uint32_t link;
    uint32_t site;
    uint32_t a0;
    uint32_t a1;
};
std::vector<CdWatch> g_cd_watch;

static bool cd_watch_target(uint32_t target) {
    return target == 0x80081fccu || target == 0x80081e44u;
}
int g_probe = 0;
int g_annul_delay = 0;
bool g_stage1_ready = false;

struct Stage1Probe {
    Stage1Probe() { g_probe++; }
    ~Stage1Probe() { g_probe--; }
};

static void ensure_stage1() {
    if (g_stage1_ready) return;
    g_stage1_ready = true;
    std::ifstream csv("docs/functions.csv");
    std::string line;
    std::getline(csv, line);
    while (std::getline(csv, line)) {
        uint32_t addr = std::strtoul(line.c_str(), nullptr, 16);
        if (addr >= 0x80010000u) g_stage1.push_back(addr);
    }
    std::sort(g_stage1.begin(), g_stage1.end());
    std::ifstream tsv("docs/stage1_functions.tsv");
    std::getline(tsv, line);
    while (std::getline(tsv, line)) {
        uint32_t addr = std::strtoul(line.c_str(), nullptr, 16);
        if (addr >= 0x80010000u) g_stage1_set.insert(addr);
    }
    g_stage1_out.open("build/stage1-trace.log");
    g_stage1_out << "trace_format 2\n";
}

static uint32_t stage1_of(uint32_t pc) {
    auto it = std::upper_bound(g_stage1.begin(), g_stage1.end(), pc);
    if (it == g_stage1.begin()) return 0;
    --it;
    uint32_t start = *it;
    auto next = std::upper_bound(g_stage1.begin(), g_stage1.end(), start);
    uint32_t end = next == g_stage1.end() ? start + 0x400u : *next;
    if (pc < start || pc >= end) return 0;
    return start;
}

static void lib_note(uint32_t pc, uint32_t addr, const void* src, int n) {
    if (g_probe || g_lib_stack.empty() || n <= 0 || src == nullptr) return;
    uint32_t fn = stage1_of(pc);
    if (fn && g_stage1_set.count(fn)) return;
    LibFrame& frame = g_lib_stack.back();
    if (!frame.active) return;
    if (frame.target == 0x8008549cu) return; // VSync has no output pointer.
    const bool card_sync = frame.target == 0x8008ef2cu;
    if (card_sync && addr - frame.arg[1] >= 4u && addr - frame.arg[2] >= 4u)
        return;
    auto* bytes = static_cast<const uint8_t*>(src);
    const bool output_start = card_sync && (addr == frame.arg[1] || addr == frame.arg[2]);
    if (!output_start && !frame.outs.empty() &&
        frame.outs.back().addr + frame.outs.back().total == addr) {
        LibOut& last = frame.outs.back();
        last.total += n;
        int room = 64 - static_cast<int>(last.bytes.size());
        if (room > 0)
            last.bytes.insert(last.bytes.end(), bytes, bytes + std::min(n, room));
        return;
    }
    LibOut out;
    out.addr = addr;
    out.total = n;
    int take = std::min(n, 64);
    out.bytes.assign(bytes, bytes + take);
    frame.outs.push_back(std::move(out));
}

static void stage1_enter(uint32_t target, const uint32_t* regs, uint32_t vblank) {
    ensure_stage1();
    uint32_t fn = stage1_of(target);
    if (!fn || !g_stage1_set.count(fn) || g_stage1_entered.count(fn)) return;
    g_stage1_entered.insert(fn);
    g_stage1_out << std::hex << "enter " << fn << " at " << target << " a0 " << regs[4] << " a1 "
                 << regs[5] << " a2 " << regs[6] << " a3 " << regs[7] << std::dec << " vblank "
                 << vblank << "\n";
    g_stage1_out.flush();
}

static void stage1_call(uint32_t site, uint32_t target, uint32_t vblank) {
    ensure_stage1();
    uint32_t fn = stage1_of(site);
    if (!fn || !g_stage1_entered.count(fn) || g_stage1_left.count(fn)) return;
    int& n = g_stage1_calls[fn];
    if (n >= 256) {
        if (n == 256) {
            g_stage1_out << std::hex << "truncated " << fn << "\n";
            n++;
        }
        return;
    }
    n++;
    g_stage1_out << std::hex << "call " << fn << " to " << target << std::dec << " vblank "
                 << vblank << "\n";
}

static void stage1_leave(uint32_t site, uint32_t v0, uint32_t vblank) {
    ensure_stage1();
    uint32_t fn = stage1_of(site);
    if (!fn || !g_stage1_entered.count(fn) || g_stage1_left.count(fn)) return;
    g_stage1_left.insert(fn);
    g_stage1_out << std::hex << "leave " << fn << " v0 " << v0 << std::dec << " vblank " << vblank
                 << "\n";
    g_stage1_out.flush();
}

static bool delay_annulled() {
    if (!g_annul_delay || g_probe) return false;
    g_annul_delay = 0;
    return true;
}

static void stage1_branch(uint32_t pc, bool take) {
    ensure_stage1();
    uint32_t fn = stage1_of(pc);
    if (!fn || !g_stage1_set.count(fn) || !g_stage1_entered.count(fn) ||
        g_stage1_left.count(fn))
        return;
    uint64_t key = (static_cast<uint64_t>(fn) << 33) | (pc & 0x1fffffffu) |
                   (take ? (1ull << 32) : 0);
    if (!g_stage1_branch.insert(key).second) return;
    g_stage1_out << std::hex << "branch " << fn << " " << pc << " " << (take ? "taken" : "fall")
                 << "\n";
}

static void stage1_mem(uint32_t pc, char kind, int width, uint32_t addr, uint32_t val) {
    if (g_probe || g_annul_delay) return;
    ensure_stage1();
    uint32_t fn = stage1_of(pc);
    if (!fn || !g_stage1_set.count(fn) || !g_stage1_entered.count(fn) ||
        g_stage1_left.count(fn))
        return;
    int& n = g_stage1_mem[fn];
    if (n >= 256) {
        if (n == 256) {
            g_stage1_out << std::hex << "truncated " << fn << "\n";
            n++;
        }
        return;
    }
    n++;
    g_stage1_out << kind << std::dec << width << " " << std::hex << fn << " " << addr << " " << val
                 << "\n";
}

static void dump_vram(const char* path) {
    std::FILE* out = std::fopen(path, "wb");
    if (!out) return;
    std::fwrite(g_vram, 2, 1024 * 512, out);
    std::fclose(out);
    std::ofstream meta("build/coverage-disp.txt");
    meta << "disp_set " << g_disp_set << "\n";
    meta << "disp_x " << g_disp_x << "\n";
    meta << "disp_y " << g_disp_y << "\n";
    meta << "disp_w " << g_disp_w << "\n";
    meta << "disp_h " << g_disp_h << "\n";
}

static void cover(uint32_t pc) {
    if (pc >= 0x80010000u && pc < 0x800c5800u) g_cover.insert(pc);
}

static void dump_cover(const char* path, uint32_t vblank, const char* why) {
    std::ofstream out(path);
    out << std::dec << "vblank " << vblank << "\n";
    out << "why " << why << "\n";
    out << "count " << g_cover.size() << "\n";
    for (uint32_t pc : g_cover) out << std::hex << pc << "\n";
}
uint32_t g_poll_vblank = 0;
int g_pad_polls = 0;
std::vector<uint8_t> g_cd_data;
uint8_t g_cd_hdr[12]{};
bool g_cd_hdr_taken = false;
int g_cd_pos = 0;
int g_cd_int = 0;
uint32_t g_cd_ev[8];
int g_cd_ev_n = 0;
// BIOS card service runs on every second vertical blank, after the pad read.
// Two NTSC frames at 33868800 Hz. The on-wire ACK fail is much shorter and
// happens inside that slot. AM3D_CARD names a future image. No image is
// loaded, so both ports stay empty.
constexpr uint32_t k_card_slot = 33868800u / 60u * 2u;
struct CardPost {
    uint32_t cls;
    uint32_t spec;
};
CardPost g_card_q[4];
int g_card_qn = 0;
bool g_card_due_on = false;
uint32_t g_card_due = 0;
int g_card_status = 0x01;
uint32_t g_cmd_pc = 0;
uint32_t g_cmd_ra = 0;
bool g_file_tail = false;
bool g_tail_done = false;
bool g_read_stalled = false;
bool g_cd_cont = false;
uint8_t g_cd_mode = 0;
// One translated instruction is one emulated cycle. The R3000 clock is
// 33868800 Hz. A sector is 150/s at double speed and 75/s at single speed.
// Two host shortcuts advance the frame counter without spending a frame
// of cycles. A negative VSync reads the counter, and the host also steps
// that counter once per call. The VSync wait loop is cut after 64 spins.
// During CD-DA play each of those steps credits one NTSC frame
// (33868800/60 cycles). Retail is 75 CD frames per 60 vblanks. Crediting
// before play moves the scripted pad edge, so the credit stays off until
// Play has started.
constexpr uint32_t k_ntsc_frame_cycles = 33868800u / 60u;
uint32_t g_emu_cycle = 0;
uint32_t g_vsync_credit = 0;
uint32_t g_cd_due = 0;
bool g_cd_due_on = false;
bool g_sector_live = false;
uint32_t g_int1_cycle = 0;
int g_int1_n = 0;
int g_int1_exact = 0;
uint32_t g_int1_dt_min = 0xffffffffu;
uint32_t g_int1_dt_max = 0;
int g_overwrite_n = 0;
int g_cd_depth = 0;
int g_cd_tracked = 0;
int g_cd_depth_max = 0;
int g_cd_reenter = 0;
uint32_t g_cd_sp_lo = 0xffffffffu;
uint32_t g_cd_sp_hi = 0;
int g_gte_n = 0;
uint32_t g_gte_next = 0;
bool g_gte_arm = false;

uint32_t cd_sector_cycles() {
    return (g_cd_mode & 0x80u) ? 225792u : 451584u;
}

void note_cd_enter(Host& h) {
    if (g_cd_int != 1) return;
    g_cd_tracked++;
    if (g_cd_depth > 0) g_cd_reenter++;
    g_cd_depth++;
    if (g_cd_depth > g_cd_depth_max) g_cd_depth_max = g_cd_depth;
    uint32_t sp = h.r[29];
    if (sp < g_cd_sp_lo) g_cd_sp_lo = sp;
    if (sp > g_cd_sp_hi) g_cd_sp_hi = sp;
}

void note_cd_leave() {
    if (g_cd_tracked == 0) return;
    g_cd_tracked--;
    if (g_cd_depth > 0) g_cd_depth--;
}

bool tail_log() {
    return g_file_tail && !g_tail_done;
}
uint32_t g_timer2 = 0;
int g_pad_rx = -1;
int g_pad_step = 0;
// Active-low button halfword. AM3D_PAD overrides it (Up is bit 4, 0xffef).
uint16_t g_pad_buttons = 0xffff;
// JOY_CTRL. Pad init writes 0x1003 or 0x3003, which enables the ACK interrupt.
int g_joy_ctrl = 0;
// Once a controller has ACKed a byte, a write that clears I_STAT bit 7
// latches it again. The byte exchange reads the bit after that clear.
// JOY_STAT itself stays without the ACK bit: reporting it changed which
// function the interrupt called next.
int g_ack = 0;
bool g_wait_95_returned = false;
bool g_named_file = false;
std::vector<uint8_t> g_cd_resp;
std::vector<uint8_t> g_cd_params;
int g_cd_index = 0;
int g_cd_last = 0;
bool g_cd_wait_done = false;
uint32_t g_read_wait = 0;
bool g_cd_data_ready = false;
// Bit 2 at 0x800e152c stays set across a new ReadN. The first data IRQ of
// that command still has to be delivered. Observed at LBA 559: ready 1, flags 7.
bool g_cd_fresh = false;
// ReadN stays active until Pause or a new seek. Getstat during that
// stretch reports the reading bit. CdDiskReady mode 1 treats stat 0x02
// as not ready.
bool g_cd_reading = false;
std::vector<uint8_t> g_track;
int g_user = 24;
int g_sector = 2352;
uint32_t g_start_lba = 150;
bool g_track_ok = false;
// INDEX 01 absolute LBA for tracks 1..N. [0] is the lead-out.
std::vector<uint32_t> g_toc;
bool g_cdda = false;
// Play is 1x. The double-speed bit does not change the CD-DA sector rate.
uint32_t g_cdda_from = 0;
uint32_t g_cdda_base = 0;
uint32_t g_cdda_next_report = 0;
bool g_serving_cd = false;

int g_gp0_left = 0;
int g_gp0_words = 0;
uint32_t g_gp0_cmd = 0;
uint32_t g_gp0_buf[4];
bool g_seen_memcard = false;
bool g_seen_front = false;
uint32_t g_seen_at = 0;

void note(const std::string& s) {
    g_log.append(s);
    g_log.push_back('\n');
}

uint32_t phys_of(uint32_t addr) { return addr & 0x1fffffffu; }

uint32_t ram32(uint32_t addr) {
    uint32_t p = phys_of(addr);
    uint32_t w = 0;
    if (p + 4 <= k_ram) std::memcpy(&w, g_ram + p, 4);
    return w;
}

bool pal_window() {
    return std::getenv("AM3D_PALTRACE") != nullptr && (g_cd_lba >= 21120u || g_saw_pal);
}

void note_xfer(const char* tag) {
    if (!pal_window()) return;
    uint32_t b = 0x800e1508u;
    char s[280];
    std::snprintf(s, sizeof s,
                  "xfer %s flags %08x dest %08x size %08x off %08x chunk %08x prog %08x pos %08x buf %08x w30 %08x w34 %08x w38 %08x w3c %08x w2c %08x w68 %08x",
                  tag, ram32(b + 0x24u), ram32(b + 0x4cu), ram32(b + 0x50u), ram32(b + 0x54u),
                  ram32(b + 0x58u), ram32(b + 0x60u), ram32(b + 0x6cu), ram32(b + 0x70u),
                  ram32(b + 0x30u), ram32(b + 0x34u), ram32(b + 0x38u), ram32(b + 0x3cu),
                  ram32(b + 0x2cu), ram32(b + 0x68u));
    note(s);
}

bool in_text_ram(uint32_t phys) { return phys < k_ram; }

int gp0_len(uint8_t c) {
    if (c == 0x02) return 3;
    if (c >= 0x20 && c <= 0x27) return 4;
    if (c >= 0x28 && c <= 0x2f) return 5;
    if (c >= 0x30 && c <= 0x37) return 6;
    if (c >= 0x38 && c <= 0x3f) return 8;
    if (c >= 0x40 && c <= 0x47) return 3;
    if (c >= 0x48 && c <= 0x4f) return 4;
    if (c >= 0x50 && c <= 0x57) return 4;
    if (c >= 0x58 && c <= 0x5f) return 5;
    if (c >= 0x60 && c <= 0x67) return 3;
    if (c >= 0x68 && c <= 0x6f) return 4;
    if (c >= 0x70 && c <= 0x7f) return 3;
    if (c == 0x80 || c == 0xa0 || c == 0xc0) return 3;
    return 1;
}

bool ram_contains(const char* s) {
    size_t n = std::strlen(s);
    if (n == 0 || n > k_ram) return false;
    return memmem(g_ram, k_ram, s, n) != nullptr;
}

int bcd(uint8_t v) { return (v >> 4) * 10 + (v & 0xf); }

uint8_t to_bcd(int v) {
    if (v < 0) v = 0;
    if (v > 99) v = 99;
    return static_cast<uint8_t>(((v / 10) << 4) | (v % 10));
}

uint8_t cd_stat() {
    if (g_cd_reading) return 0x22;
    if (g_cdda) return 0x82;
    return 0x02;
}

void push_msf(uint32_t lba) {
    g_cd_resp.push_back(to_bcd(static_cast<int>(lba / 4500u)));
    g_cd_resp.push_back(to_bcd(static_cast<int>((lba / 75u) % 60u)));
    g_cd_resp.push_back(to_bcd(static_cast<int>(lba % 75u)));
}

void load_track() {
    const char* cue = "Army Men 3D (USA)/Army Men 3D (USA).cue";
    std::ifstream in(cue);
    struct CueFile {
        std::string file;
        int index1 = 0;
    };
    std::vector<CueFile> files;
    CueFile cur;
    bool open = false;
    std::string line;
    while (std::getline(in, line)) {
        if (line.find("FILE") != std::string::npos) {
            if (open && !cur.file.empty()) files.push_back(cur);
            cur = CueFile();
            open = false;
            auto q1 = line.find('"');
            auto q2 = line.find('"', q1 == std::string::npos ? 0 : q1 + 1);
            if (q1 != std::string::npos && q2 != std::string::npos) {
                cur.file = line.substr(q1 + 1, q2 - q1 - 1);
                open = true;
            }
        } else if (open && line.find("INDEX 01") != std::string::npos) {
            auto at = line.find("INDEX 01");
            int mm = 0, ss = 0, ff = 0;
            if (std::sscanf(line.c_str() + at, "INDEX 01 %d:%d:%d", &mm, &ss, &ff) == 3) {
                cur.index1 = (mm * 60 + ss) * 75 + ff;
            }
        }
    }
    if (open && !cur.file.empty()) files.push_back(cur);
    if (files.empty()) {
        note("cue read failed: Army Men 3D (USA)/Army Men 3D (USA).cue");
        return;
    }
    std::string file = files[0].file;
    std::string path = std::string("Army Men 3D (USA)/") + file;
    std::ifstream bin(path, std::ios::binary);
    if (!bin) {
        note("track open failed: " + path);
        return;
    }
    bin.seekg(0, std::ios::end);
    auto n = bin.tellg();
    bin.seekg(0);
    g_track.resize(static_cast<size_t>(n));
    bin.read(reinterpret_cast<char*>(g_track.data()), n);
    auto at = memmem(g_track.data(), g_track.size(), "CD001", 5);
    if (!at) {
        note("CD001 not in track");
        return;
    }
    size_t off = static_cast<const uint8_t*>(at) - g_track.data();
    g_user = 24;
    if (off >= 25) {
        const uint8_t* sec = g_track.data() + (off - 25);
        bool sync = sec[0] == 0 && sec[1] == 0xff && sec[11] == 0;
        if (sync) g_user = 24;
    }
    if (g_track.size() >= 16) {
        int mm = bcd(g_track[12]);
        int ss = bcd(g_track[13]);
        int ff = bcd(g_track[14]);
        g_start_lba = static_cast<uint32_t>((mm * 60 + ss) * 75 + ff);
    }
    g_track_ok = true;
    g_toc.clear();
    g_toc.push_back(0);
    uint32_t cursor = g_start_lba;
    for (const CueFile& f : files) {
        std::ifstream part(std::string("Army Men 3D (USA)/") + f.file, std::ios::binary);
        part.seekg(0, std::ios::end);
        auto bytes = part.tellg();
        uint32_t sectors = bytes > 0 ? static_cast<uint32_t>(bytes / g_sector) : 0;
        g_toc.push_back(cursor + static_cast<uint32_t>(f.index1));
        cursor += sectors;
    }
    if (!g_toc.empty()) g_toc[0] = cursor;
    char buf[120];
    std::snprintf(buf, sizeof buf, "track bytes %zu user_off %d cd001 %zu start %u toc %zu lead %u",
                  g_track.size(), g_user, off, g_start_lba, g_toc.size() > 0 ? g_toc.size() - 1 : 0,
                  cursor);
    note(buf);
}

void note_sector_names();

// Resolve named file payloads while the copied host still supplies ISO
// metadata, headers and the observed callback schedule.
struct FileExtent {
    uint32_t sector;
    uint32_t size;
    std::string path;
};

static std::vector<FileExtent> read_file_extents() {
    std::ifstream input("config/disc_files.tsv");
    std::string line;
    std::getline(input, line);
    std::vector<FileExtent> extents;
    while (std::getline(input, line)) {
        const auto first = line.find('\t');
        const auto second = line.find('\t', first + 1);
        if (first == std::string::npos || second == std::string::npos) continue;
        uint32_t sector = 0;
        uint32_t size = 0;
        if (std::sscanf(line.c_str() + first + 1, "%u\t%u", &sector, &size) == 2 && size != 0)
            extents.push_back({sector, size, line.substr(0, first)});
    }
    return extents;
}

static bool resolve_file_payload(uint32_t sector, std::vector<uint8_t>& data) {
    static const auto extents = read_file_extents();
    static std::unordered_map<std::string, std::vector<uint8_t>> cache;
    if (extents.empty()) {
        note("resolver file extent table is missing or empty");
        return false;
    }
    for (const auto& extent : extents) {
        if (sector < extent.sector) continue;
        const uint64_t offset = uint64_t{sector - extent.sector} * 2048;
        if (offset >= extent.size) continue;
        auto found = cache.find(extent.path);
        if (found == cache.end()) {
            uint8_t* bytes = nullptr;
            size_t size = 0;
            if (resolver_read(nullptr, "build/disc", extent.path.c_str(), &bytes, &size) != 0 ||
                size != extent.size) {
                std::free(bytes);
                note("resolver file missing or wrong size: " + extent.path);
                return false;
            }
            found = cache.emplace(extent.path, std::vector<uint8_t>(bytes, bytes + size)).first;
            std::free(bytes);
            note("resolver file " + extent.path);
        }
        const size_t count = std::min<uint64_t>(data.size(), extent.size - offset);
        std::copy_n(found->second.data() + offset, count, data.begin());
        return true;
    }
    return true; // The untranslated directory reader still consumes ISO metadata.
}

void read_sector(uint32_t lba) {
    g_cd_data.clear();
    g_cd_pos = 0;
    g_cd_hdr_taken = false;
    std::memset(g_cd_hdr, 0, sizeof g_cd_hdr);
    if (!g_track_ok) return;
    if (lba < g_start_lba) {
        static uint32_t last_miss = 0xffffffffu;
        if (lba != last_miss) {
            last_miss = lba;
            char b[64];
            std::snprintf(b, sizeof b, "sector miss lba %u", lba);
            note(b);
        }
        return;
    }
    int64_t raw = static_cast<int64_t>(lba - g_start_lba) * g_sector;
    if (raw >= 0 && static_cast<size_t>(raw) + 24 <= g_track.size()) {
        std::memcpy(g_cd_hdr, g_track.data() + raw + 12, 12);
    }
    int64_t off = raw + g_user;
    if (off < 0 || static_cast<size_t>(off) + 2048 > g_track.size()) {
        static uint32_t last_miss = 0xffffffffu;
        if (lba != last_miss) {
            last_miss = lba;
            char b[64];
            std::snprintf(b, sizeof b, "sector miss lba %u", lba);
            note(b);
        }
        return;
    }
    g_cd_data.assign(g_track.begin() + off, g_track.begin() + off + 2048);
    if (std::getenv("AM3D_RESOLVE_FILES") && !resolve_file_payload(lba - g_start_lba, g_cd_data)) {
        g_cd_data.clear();
        return;
    }
    if (lba == 539u && g_log.find("mission.ini") == std::string::npos) {
        char b[96];
        std::snprintf(b, sizeof b,
                      "mission.ini lba %u bytes %zu %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x",
                      lba, g_cd_data.size(), g_cd_data[0], g_cd_data[1], g_cd_data[2], g_cd_data[3],
                      g_cd_data[4], g_cd_data[5], g_cd_data[6], g_cd_data[7], g_cd_data[8], g_cd_data[9],
                      g_cd_data[10], g_cd_data[11], g_cd_data[12], g_cd_data[13], g_cd_data[14],
                      g_cd_data[15]);
        note(b);
    }
    note_sector_names();
}

void note_sector_names() {
    static bool saw_alp1 = false;
    if (!saw_alp1) {
        const char mark[] = "ALP1";
        auto it = std::search(g_cd_data.begin(), g_cd_data.end(), mark, mark + 4);
        if (it != g_cd_data.end()) {
            saw_alp1 = true;
            char b[48];
            std::snprintf(b, sizeof b, "saw ALP1 lba %u", g_cd_lba);
            note(b);
        }
    }
    if (g_named_file) return;
    const char* names[] = {"MEMCARD.TIM", "FRONT.TIM"};
    for (const char* name : names) {
        size_t n = std::strlen(name);
        auto it = std::search(g_cd_data.begin(), g_cd_data.end(), name, name + n);
        if (it == g_cd_data.end()) continue;
        size_t i = static_cast<size_t>(it - g_cd_data.begin());
        if (i < 33) continue;
        uint8_t nlen = g_cd_data[i - 1];
        if (nlen < n || nlen > n + 3) continue;
        uint32_t bytes = 0;
        std::memcpy(&bytes, g_cd_data.data() + (i - 23), 4);
        char b[80];
        std::snprintf(b, sizeof b, "name %s bytes %u lba %u", name, bytes, g_cd_lba);
        note(b);
        g_named_file = true;
        if (std::strcmp(name, "MEMCARD.TIM") == 0) g_seen_memcard = true;
        else g_seen_front = true;
        return;
    }
}

void cd_irq(int code) {
    g_cd_int = code;
    g_i_stat |= 1u << 2;
    // SwCARD (class 0xF4000001) is a memory-card event. _card_start opens it.
    // Nothing in the CD handler delivers it. AM3D_DIAG_SWCARD keeps the old
    // trial, off unless that variable is set. It is not a fix.
    if (const char* diag = std::getenv("AM3D_DIAG_SWCARD")) {
        static const uint32_t spec[] = {0, 0x4u, 0x8000u, 0x100u, 0x2000u};
        if (diag[0] != 0 && code >= 1 && code <= 4 && g_cd_ev_n < 8)
            g_cd_ev[g_cd_ev_n++] = spec[code];
    }
    if (g_read_stalled) g_cd_cont = true;
    if (g_cd_lba >= 20760u) g_file_tail = true;
    if (g_slots_logged) {
        uint8_t resp = g_cd_resp.empty() ? 0 : g_cd_resp[0];
        char b[64];
        std::snprintf(b, sizeof b, "cd irq %d cmd %02x resp %02x lba %u", code, g_cd_last, resp,
                      g_cd_lba);
        note(b);
    }
}

void cd_command(uint8_t cmd) {
    // Pause, Setloc, and SeekL leave the read. A status query does not:
    // the sector clock keeps running, and the following sector is what
    // advances the double-buffer window onto a short tail.
    bool query = cmd == 0x01 || cmd == 0x13 || cmd == 0x14;
    if (cmd == 0x09 || cmd == 0x02 || cmd == 0x08 || cmd == 0x15) {
        g_cd_reading = false;
        g_cdda = false;
    }
    bool keep = g_cd_reading && query;
    uint8_t stat = cd_stat();
    g_read_stalled = false;
    g_cd_cont = false;
    if (!keep) {
        g_cd_due_on = false;
        g_sector_live = false;
        g_cd_data_ready = false;
        g_cd_fresh = false;
        g_cd_last = cmd;
    }
    if (cmd == 0x0eu && !g_cd_params.empty()) {
        g_cd_mode = g_cd_params[0];
        char key[24];
        std::snprintf(key, sizeof key, "cd mode %02x", g_cd_mode);
        if (g_log.find(key) == std::string::npos) note(key);
    }
    g_cd_resp.clear();
    if (!keep) g_cd_data_ready = false;
    if (cmd == 0x01 || cmd == 0x0a || cmd == 0x09 || cmd == 0x0e || cmd == 0x15 || cmd == 0x1e) {
        g_cd_resp.push_back(stat);
        cd_irq(3);
    } else if (cmd == 0x13) {
        int last = g_toc.size() > 1 ? static_cast<int>(g_toc.size() - 1) : 1;
        g_cd_resp = {stat, 0x01, to_bcd(last)};
        if (g_log.find("gettn ") == std::string::npos) {
            char b[40];
            std::snprintf(b, sizeof b, "gettn %02x %02x", g_cd_resp[1], g_cd_resp[2]);
            note(b);
        }
        cd_irq(3);
    } else if (cmd == 0x14) {
        int track = g_cd_params.empty() ? 0 : bcd(g_cd_params[0]);
        uint32_t lba = 0;
        if (track >= 0 && track < static_cast<int>(g_toc.size())) lba = g_toc[static_cast<size_t>(track)];
        g_cd_resp = {stat};
        push_msf(lba);
        if (track >= 0 && track <= 3 && g_log.find("gettd " + std::to_string(track) + " ") == std::string::npos) {
            char b[64];
            std::snprintf(b, sizeof b, "gettd %d lba %u msf %02x %02x %02x", track, lba, g_cd_resp[1],
                          g_cd_resp[2], g_cd_resp[3]);
            note(b);
        }
        cd_irq(3);
    } else if (cmd == 0x03) {
        if (g_cd_params.size() >= 3) {
            int mm = bcd(g_cd_params[0]);
            int ss = bcd(g_cd_params[1]);
            int ff = bcd(g_cd_params[2]);
            g_cd_lba = static_cast<uint32_t>((mm * 60 + ss) * 75 + ff);
        }
        g_cd_reading = false;
        g_cdda = true;
        g_cdda_from = g_emu_cycle;
        g_cdda_base = g_cd_lba;
        // About one report per 10 sectors. psx-spx: roughly 1/8 s.
        g_cdda_next_report = 10;
        char b[72];
        std::snprintf(b, sizeof b, "cdda play lba %u mode %02x n %zu", g_cd_lba, g_cd_mode,
                      g_cd_params.size());
        note(b);
        g_cd_resp.push_back(cd_stat());
        cd_irq(3);
    } else if (cmd == 0x02 && g_cd_params.size() >= 3) {
        int mm = bcd(g_cd_params[0]);
        int ss = bcd(g_cd_params[1]);
        int ff = bcd(g_cd_params[2]);
        g_cd_lba = static_cast<uint32_t>((mm * 60 + ss) * 75 + ff);
        char b[80];
        std::snprintf(b, sizeof b, "setloc %02x %02x %02x lba %u n %zu pc %08x ra %08x",
                      g_cd_params[0], g_cd_params[1], g_cd_params[2], g_cd_lba, g_cd_params.size(),
                      g_cmd_pc, g_cmd_ra);
        note(b);
        if (g_cd_lba >= 30000u && g_log.find("toc slot") == std::string::npos) {
            uint32_t base = ram32(0x800e1594u);
            uint32_t id = ram32(0x800e1598u);
            char s[160];
            std::snprintf(s, sizeof s, "toc slot base %08x id %08x start %08x end %08x", base, id,
                          ram32(0x800e159cu), ram32(0x800e15a0u));
            note(s);
            char bytes[80];
            size_t n = 0;
            n += static_cast<size_t>(std::snprintf(bytes + n, sizeof bytes - n, "toc bytes"));
            for (int i = 0; i < 16; i++) {
                uint32_t p = phys_of(base + static_cast<uint32_t>(i));
                uint8_t byte = p < k_ram ? g_ram[p] : 0;
                n += static_cast<size_t>(std::snprintf(bytes + n, sizeof bytes - n, " %02x", byte));
            }
            note(bytes);
        }
        if (g_cd_lba == 20647u && !g_slots_logged) {
            auto word = [](uint32_t addr) {
                uint32_t p = phys_of(addr);
                uint32_t w = 0;
                if (p + 4 <= k_ram) std::memcpy(&w, g_ram + p, 4);
                return w;
            };
            char s[160];
            std::snprintf(s, sizeof s, "slots sync %08x data %08x ready %08x", word(0x800d89b0u),
                          word(0x800d89b4u), word(0x800d89b8u));
            note(s);
            std::snprintf(s, sizeof s, "irq stat %08x mask %08x", g_i_stat, g_i_mask);
            note(s);
            g_log_sr = true;
            for (int pri = 0; pri < 4; pri++) {
                uint32_t node = g_int_rp[pri];
                uint32_t func = node ? word(node + 4) : 0;
                std::snprintf(s, sizeof s, "irq chain %d node %08x func %08x", pri, node, func);
                note(s);
            }
            g_slots_logged = true;
        }
        if (g_cd_params[0] >= 0x20 && g_log.find("bad setloc") == std::string::npos) {
            note("bad setloc");
        }
        g_cd_resp.push_back(stat);
        cd_irq(3);
    } else if (cmd == 0x06 || cmd == 0x1b) {
        read_sector(g_cd_lba);
        g_cd_resp.push_back(stat);
        g_cd_data_ready = !g_cd_data.empty();
        if (g_cd_data.empty()) {
            note("read failed");
            cd_irq(5);
        } else {
            cd_irq(3);
            g_cd_reading = true;
            g_cd_fresh = true;
            g_sector_live = false;
            g_cd_due = g_emu_cycle + cd_sector_cycles();
            g_cd_due_on = true;
        }
    } else if (cmd == 0x19 && !g_cd_params.empty() && g_cd_params[0] == 0x20) {
        const char* ver = "PSX CD  (AM3D)";
        for (int i = 0; ver[i] && i < 8; i++) g_cd_resp.push_back(static_cast<uint8_t>(ver[i]));
        cd_irq(3);
    } else if (cmd == 0x1a) {
        g_cd_resp = {0x02, 0x00, 0x20, 0x00, 'S', 'C', 'E', 'A'};
        cd_irq(2);
    } else {
        g_cd_resp.push_back(stat);
        cd_irq(3);
        char b[48];
        std::snprintf(b, sizeof b, "cd cmd 0x%02x params %zu", cmd, g_cd_params.size());
        note(b);
    }
    if (pal_window()) {
        char b[220];
        char params[40] = "";
        char resp[40] = "";
        size_t np = 0;
        for (uint8_t p : g_cd_params) {
            if (np + 3 >= sizeof params) break;
            np += static_cast<size_t>(std::snprintf(params + np, sizeof params - np, "%02x", p));
        }
        size_t nr = 0;
        for (uint8_t p : g_cd_resp) {
            if (nr + 3 >= sizeof resp) break;
            nr += static_cast<size_t>(std::snprintf(resp + nr, sizeof resp - nr, "%02x", p));
        }
        std::snprintf(b, sizeof b,
                      "cd cmd %02x pc %08x ra %08x sp %08x params %s resp %s int %d ready %d lba %u",
                      cmd, g_cmd_pc, g_cmd_ra, g_cmd_sp, params, resp, g_cd_int,
                      g_cd_data_ready ? 1 : 0, g_cd_lba);
        note(b);
        for (int i = 0; i < 6; i++) {
            uint32_t w = ram32(g_cmd_sp + static_cast<uint32_t>(i * 4));
            if (w >= 0x80010000u && w < 0x800c5800u) {
                char s[64];
                std::snprintf(s, sizeof s, "cd stack %d %08x", i, w);
                note(s);
            }
        }
        note_xfer("cmd");
    }
    g_cd_params.clear();
}

std::string guest_string(uint32_t addr) {
    std::string s;
    for (int i = 0; i < 128; i++) {
        uint32_t p = phys_of(addr + static_cast<uint32_t>(i));
        if (p >= k_ram) break;
        char c = static_cast<char>(g_ram[p]);
        if (c == 0) break;
        s.push_back(c);
    }
    return s;
}

std::vector<uint8_t> load_disc_file(const std::string& raw) {
    std::string s = raw;
    auto semi = s.find(';');
    if (semi != std::string::npos) s = s.substr(0, semi);
    for (char& c : s) if (c == '\\') c = '/';
    auto pos = s.rfind(':');
    if (pos != std::string::npos) s = s.substr(pos + 1);
    while (!s.empty() && s[0] == '/') s.erase(s.begin());
    std::ifstream in(std::string("build/disc/") + s, std::ios::binary);
    if (!in) return {};
    return std::vector<uint8_t>(std::istreambuf_iterator<char>(in), {});
}

void note_name(const std::string& s) {
    if (s.find("MEMCARD") != std::string::npos) {
        g_seen_memcard = true;
        note("name MEMCARD.TIM");
    }
    if (s.find("FRONT") != std::string::npos) {
        g_seen_front = true;
        note("name FRONT.TIM");
    }
}

void check_names(Host& h) {
    if (!g_seen_memcard && ram_contains("MEMCARD.TIM")) {
        g_seen_memcard = true;
        g_seen_at = h.vblanks;
        note("ram MEMCARD.TIM");
    }
    if (!g_seen_front && ram_contains("FRONT.TIM")) {
        g_seen_front = true;
        if (!g_seen_at) g_seen_at = h.vblanks;
        note("ram FRONT.TIM");
    }
}

void maybe_stop_screen(Host& h) {
    if (h.stopped || h.gpu_words == 0) return;
    // A continue run is how the image is followed past the memcard stop.
    if (std::getenv("AM3D_CONTINUE") != nullptr) return;
    if (!g_seen_memcard && !g_seen_front) return;
    const char* name = g_seen_memcard ? "MEMCARD" : "FRONT";
    std::snprintf(h.screen, sizeof h.screen, "%s", name);
    if (!g_slots_logged) {
        if (h.vblanks < 12000u) return;
        std::snprintf(h.stop_reason, sizeof h.stop_reason, "frame %u screen %s no legal seek", h.vblanks,
                      name);
    } else if (g_legal_vblank == 0 || h.vblanks < g_legal_vblank + 300u) {
        return;
    } else if (g_log.find("pad poll") == std::string::npos) {
        return;
    } else if (g_poll_vblank == 0 || h.vblanks < g_poll_vblank + 300u) {
        return;
    } else {
        std::snprintf(h.stop_reason, sizeof h.stop_reason, "frame %u screen %s legal logged", h.vblanks,
                      name);
    }
    h.clean = true;
    h.stopped = true;
}

void dma_complete(int ch) {
    if (ch < 0 || ch > 6) return;
    uint32_t enable = (1u << ch) | (1u << (16 + ch));
    bool armed = (g_dicr & enable) != 0;
    if (ch == 3) {
        char b[96];
        std::snprintf(b, sizeof b, "dma3 madr %08x bcr %08x dicr %08x armed %u lba %u",
                      g_dma[3].madr, g_dma[3].bcr, g_dicr, armed ? 1u : 0u, g_cd_lba);
        note(b);
    }
    if (!armed) return;
    g_dma_seq++;
    g_dicr |= 1u << (24 + ch);
    bool master = (g_dicr & (1u << 15)) != 0;
    if (!master) {
        for (int i = 0; i < 7; i++) {
            if ((g_dicr & (1u << (16 + i))) && (g_dicr & (1u << (24 + i)))) master = true;
        }
    }
    if (master) {
        g_dicr |= 1u << 31;
        g_i_stat |= 1u << 3;
    } else {
        g_dicr &= ~(1u << 31);
    }
}

void run_gpu_dma(Host& h) {
    Dma& d = g_dma[2];
    uint32_t ch = d.chcr;
    uint32_t sync = (ch >> 9) & 3u;
    if (sync == 2) {
        uint32_t addr = d.madr & 0x1ffffcu;
        for (int guard = 0; guard < 100000 && addr; guard++) {
            if (addr + 4 > k_ram) break;
            uint32_t hdr = 0;
            std::memcpy(&hdr, g_ram + addr, 4);
            uint32_t n = hdr >> 24;
            uint32_t next = hdr & 0x00ffffffu;
            for (uint32_t i = 0; i < n; i++) {
                uint32_t w = 0;
                uint32_t a = addr + 4 + i * 4;
                if (a + 4 <= k_ram) std::memcpy(&w, g_ram + a, 4);
                vram_gp0(w);
                h.gpu_words++;
            }
            if (next == 0x00ffffffu || next == 0) break;
            addr = next & 0x1ffffcu;
        }
    } else {
        uint32_t words = (d.bcr & 0xffffu) * ((d.bcr >> 16) & 0xffffu);
        if (words == 0) words = d.bcr & 0xffffu;
        uint32_t addr = d.madr & 0x1ffffcu;
        for (uint32_t i = 0; i < words && i < 0x40000u; i++) {
            uint32_t a = addr + i * 4u;
            uint32_t w = 0;
            if (a + 4 <= k_ram) std::memcpy(&w, g_ram + a, 4);
            vram_gp0(w);
        }
        h.gpu_words += words;
    }
    d.chcr &= ~0x01000000u;
    dma_complete(2);
    g_i_stat |= 1u << 1;
}

void run_cd_dma() {
    Dma& d = g_dma[3];
    if (pal_window()) {
        char b[120];
        std::snprintf(b, sizeof b, "dma3 start madr %08x bcr %08x chcr %08x lba %u", d.madr, d.bcr,
                      d.chcr, g_cd_lba);
        note(b);
        note_xfer("dma-before");
    }
    uint32_t words = d.bcr & 0xffffu;
    if (words == 0) words = 512;
    uint32_t addr = d.madr & 0x1ffffcu;
    bool header = words == 3 && !g_cd_hdr_taken && !g_cd_data.empty();
    for (uint32_t i = 0; i < words; i++) {
        uint32_t w = 0;
        for (int b = 0; b < 4; b++) {
            uint8_t byte = 0;
            if (header) {
                int p = static_cast<int>(i * 4 + b);
                if (p < 12) byte = g_cd_hdr[p];
            } else if (g_cd_pos < static_cast<int>(g_cd_data.size())) {
                byte = g_cd_data[g_cd_pos++];
            }
            w |= static_cast<uint32_t>(byte) << (8 * b);
        }
        if (addr + 4 <= k_ram) std::memcpy(g_ram + addr, &w, 4);
        if (g_ra_hot && addr < g_ra_slot + 4 && g_ra_slot < addr + 4) {
            uint32_t cur = 0;
            uint32_t p = phys_of(g_ra_slot);
            if (p + 4 <= k_ram) std::memcpy(&cur, g_ram + p, 4);
            if (cur != g_ra_good && g_ra_hits < 4) {
                g_ra_hits++;
                char b[180];
                std::snprintf(b, sizeof b,
                              "ra hit %d pc dma who host-dma3 addr %08x word %08x madr %08x bcr %08x",
                              g_ra_hits, addr, cur, d.madr, d.bcr);
                note(b);
            }
        }
        addr += 4;
    }
    if (header) g_cd_hdr_taken = true;
    if (!header && g_cd_pos >= static_cast<int>(g_cd_data.size()) && !g_cd_data.empty()) {
        g_cd_lba++;
        if (g_cd_lba >= 21133u) g_saw_pal = true;
        if (g_cd_lba >= 20760u) g_file_tail = true;
        read_sector(g_cd_lba);
        g_cd_data_ready = !g_cd_data.empty();
        g_sector_live = false;
    }
    d.chcr &= ~0x01000000u;
    uint32_t flags = 0;
    uint32_t fp = phys_of(0x800e152cu);
    if (fp + 4 <= k_ram) std::memcpy(&flags, g_ram + fp, 4);
    // The next data interrupt is the sector clock, not the DMA completion.
    if (!header && (g_cd_last == 0x06 || g_cd_last == 0x1bu) && (flags & 4u) != 0) {
        g_read_stalled = true;
        if (g_log.find("read stalled") == std::string::npos) {
            char b[80];
            std::snprintf(b, sizeof b, "read stalled dma flags %08x lba %u cmd %02x", flags,
                          g_cd_lba, g_cd_last);
            note(b);
        }
    }
    if (pal_window()) {
        char b[120];
        std::snprintf(b, sizeof b, "dma3 done madr %08x bcr %08x chcr %08x lba %u", d.madr, d.bcr,
                      d.chcr, g_cd_lba);
        note(b);
        note_xfer("dma-after");
    }
    dma_complete(3);
}

void hw_write(Host& h, uint32_t phys, uint32_t val) {
    if (phys == 0x1f801070) {
        g_i_stat &= val;
        if (g_ack && (g_joy_ctrl & 0x1000)) g_i_stat |= 1u << 7;
        return;
    }
    if (phys == 0x1f801074) {
        g_i_mask = val;
        return;
    }
    if (phys == 0x1f8010f0) {
        g_dpcr = val;
        return;
    }
    if (phys == 0x1f8010f4) {
        // Bits 24-30 are write-1-to-clear. Bit 31 is the master flag.
        uint32_t flags = g_dicr & 0x7f000000u;
        flags &= ~(val & 0x7f000000u);
        g_dicr = (val & 0x00ffffffu) | flags;
        bool master = (g_dicr & (1u << 15)) != 0;
        if (!master) {
            for (int i = 0; i < 7; i++) {
                if ((g_dicr & (1u << (16 + i))) && (g_dicr & (1u << (24 + i)))) master = true;
            }
        }
        if (master) {
            g_dicr |= 1u << 31;
            g_i_stat |= 1u << 3;
        } else {
            g_dicr &= ~(1u << 31);
            g_i_stat &= ~(1u << 3);
        }
        return;
    }
    if (phys >= 0x1f801080 && phys < 0x1f801100) {
        int ch = static_cast<int>((phys - 0x1f801080) / 0x10);
        int reg = static_cast<int>((phys & 0xf) / 4);
        if (ch >= 0 && ch < 7) {
            if (reg == 0) g_dma[ch].madr = val;
            if (reg == 1) g_dma[ch].bcr = val;
            if (reg == 2) {
                g_dma[ch].chcr = val;
                if (val & 0x01000000u) {
                    if (ch == 2) run_gpu_dma(h);
                    else if (ch == 3) run_cd_dma();
                    else g_dma[ch].chcr &= ~0x01000000u;
                }
            }
        }
        return;
    }
    if (phys == 0x1f801814) {
        uint32_t gcmd = (val >> 24) & 0xffu;
#ifdef AM3D_HYBRID_SDL
        if (gcmd == 0x00u) g_display_enabled = false;
        if (gcmd == 0x03u) g_display_enabled = (val & 1u) == 0;
        if (gcmd == 0x08u) g_display_mode = val & 0xffu;
#endif
        if (gcmd == 0x05u) {
            g_disp_x = static_cast<int>(val & 0x3ffu);
            g_disp_y = static_cast<int>((val >> 10) & 0x1ffu);
            g_disp_set = 1;
        } else if (gcmd == 0x06u) {
            int x1 = static_cast<int>(val & 0xfffu);
            int x2 = static_cast<int>((val >> 12) & 0xfffu);
            g_disp_w = x2 > x1 ? (x2 - x1) / 8 : 0;
#ifdef AM3D_HYBRID_SDL
            g_display_dots = std::max(0, x2 - x1);
#endif
        } else if (gcmd == 0x07u) {
            int y1 = static_cast<int>(val & 0x3ffu);
            int y2 = static_cast<int>((val >> 10) & 0x3ffu);
            g_disp_h = y2 > y1 ? y2 - y1 : 0;
        }
        return;
    }
    if (phys == 0x1f801810) {
        vram_gp0(val);
        h.gpu_words++;
        if (g_gp0_left == 0) {
            g_gp0_cmd = val;
            g_gp0_words = 1;
            g_gp0_buf[0] = val;
            g_gp0_left = gp0_len(static_cast<uint8_t>(val >> 24)) - 1;
            if (g_gp0_left < 0) g_gp0_left = 0;
        } else {
            if (g_gp0_words < 4) g_gp0_buf[g_gp0_words] = val;
            g_gp0_words++;
            g_gp0_left--;
            if (g_gp0_left == 0 && static_cast<uint8_t>(g_gp0_cmd >> 24) == 0xa0 && g_gp0_words >= 3) {
                uint32_t wh = g_gp0_buf[2];
                uint32_t w = wh & 0xffffu;
                uint32_t ht = (wh >> 16) & 0xffffu;
                uint32_t pix = (w * ht + 1u) / 2u;
                g_gp0_left = static_cast<int>(pix > 0x20000u ? 0 : pix);
            }
        }
        return;
    }
    if (phys == 0x1f801800) {
        g_cd_index = static_cast<int>(val & 3u);
        return;
    }
    if (phys == 0x1f801801 && g_cd_index == 0) {
        g_cmd_pc = h.pc;
        g_cmd_ra = h.r[31];
        g_cmd_sp = h.r[29];
        cd_command(static_cast<uint8_t>(val));
        if (g_log_sr) {
            g_log_sr = false;
            char s[64];
            std::snprintf(s, sizeof s, "irq sr %08x", h.cop0[12]);
            note(s);
        }
        return;
    }
    if (phys == 0x1f801802 && g_cd_index == 0) {
        g_cd_params.push_back(static_cast<uint8_t>(val));
        return;
    }
    if (phys == 0x1f801803 && g_cd_index == 1) {
        if (val & 0x7u) {
            int prev = g_cd_int;
            g_cd_int = 0;
            bool reading = g_cd_last == 0x06 || g_cd_last == 0x1b;
            uint32_t flags = 0;
            uint32_t fp = phys_of(0x800e152cu);
            if (fp + 4 <= k_ram) std::memcpy(&flags, g_ram + fp, 4);
            bool done = (flags & 4u) != 0;
            if (prev == 3 && reading && !(g_cd_data_ready && !done) &&
                g_log.find("read skip 4") == std::string::npos) {
                static int skips = 0;
                skips++;
                char b[96];
                std::snprintf(b, sizeof b, "read skip %d ready %u done %u flags %08x lba %u", skips,
                              g_cd_data_ready ? 1u : 0u, done ? 1u : 0u, flags, g_cd_lba);
                note(b);
            }
            bool hold = done && !g_cd_fresh;
            bool raised = false;
            if (prev == 3 && g_cd_data_ready && reading && !hold) {
                // First sector interrupt waits for the sector clock.
                g_cd_fresh = false;
            } else if (prev == 1 && reading && !hold) {
                g_cd_fresh = false;
                cd_irq(2);
                raised = true;
            }
            else if (prev == 3 && !reading && (g_cd_last == 0x09 || g_cd_last == 0x15)) {
                g_cd_resp.push_back(0x02);
                cd_irq(2);
                raised = true;
            }
            if (!raised && prev == 1 && reading && (flags & 4u) != 0) {
                g_read_stalled = true;
                if (g_log.find("read stalled") == std::string::npos) {
                    char b[80];
                    std::snprintf(b, sizeof b, "read stalled ack lba %u flags %08x", g_cd_lba, flags);
                    note(b);
                }
            }
            if (!raised && reading && tail_log()) {
                char b[96];
                std::snprintf(b, sizeof b, "host silent ack prev %d flags %08x lba %u fresh %d",
                              prev, flags, g_cd_lba, g_cd_fresh ? 1 : 0);
                note(b);
            }
        }
        return;
    }
    if (phys == 0x1f80104a) {
        g_joy_ctrl = static_cast<int>(val & 0xffffu);
        return;
    }
    if (phys == 0x1f801040) {
        static bool pad_inited = false;
        static int cross_window = 0;
        if (!pad_inited) {
            pad_inited = true;
            const char* e = std::getenv("AM3D_PAD");
            if (e && e[0]) g_pad_buttons = static_cast<uint16_t>(std::strtoul(e, nullptr, 16));
            // Intro skip is a short Cross. AM3D_PAD still owns the whole run.
            if (std::getenv("AM3D_CONTINUE") != nullptr && !(e && e[0])) cross_window = 1;
        }
        uint16_t buttons = g_pad_buttons;
        // +6 is the rising edge of the inverted packet. The check reads the
        // packet exchanged on the previous vblanks, not the vblank of the
        // check. With 21 GetTD replies that exchange is 2823. A press in the
        // old 2705 window is consumed by an earlier poll and the edge is gone.
        if (cross_window && h.vblanks >= 2818u && h.vblanks < 2829u) buttons = 0xbfff;
        uint8_t reply[5] = {0xff, 0x41, 0x5a, static_cast<uint8_t>(buttons),
                            static_cast<uint8_t>(buttons >> 8)};
        // 0x80095d14 is the address byte (0x01). A later 0x01 in the same
        // packet is a data byte and must not restart the reply.
        if (h.pc == 0x80095d14u) {
            g_pad_step = 0;
            static int pkts = 0;
            bool watch = h.vblanks >= 2640u && h.vblanks <= 2740u;
            if (pkts < 80 && watch) {
                char b[64];
                std::snprintf(b, sizeof b, "joy pkt vblank %u buttons %04x", h.vblanks, buttons);
                note(b);
                pkts++;
            }
        }
        g_pad_rx = reply[g_pad_step % 5];
        g_pad_step++;
        // The exchange reads I_STAT (the word at 0x800be710 is 0x1f801070)
        // and waits for bit 7. A controller asserts ACK after each byte, and
        // the init value of JOY_CTRL has the ACK interrupt enabled.
        if (g_joy_ctrl & 0x1000) {
            g_ack = 1;
            g_i_stat |= 1u << 7;
        }
        return;
    }
}

uint32_t hw_read(uint32_t phys) {
    if (phys == 0x1f801070) return g_i_stat;
    if (phys == 0x1f801074) return g_i_mask;
    if (phys == 0x1f8010f0) return g_dpcr;
    if (phys == 0x1f8010f4) return g_dicr;
    if (phys >= 0x1f801080 && phys < 0x1f801100) {
        int ch = static_cast<int>((phys - 0x1f801080) / 0x10);
        int reg = static_cast<int>((phys & 0xf) / 4);
        if (ch < 0 || ch > 6) return 0;
        if (reg == 0) return g_dma[ch].madr;
        if (reg == 1) return g_dma[ch].bcr;
        if (reg == 2) return g_dma[ch].chcr;
    }
    if (phys == 0x1f801814) return 0x1c000000u;
    if (phys == 0x1f801810) return 2;
    if (phys == 0x1f801800) {
        uint32_t st = static_cast<uint32_t>(g_cd_index);
        st |= 1u << 3;
        st |= 1u << 4;
        if (!g_cd_resp.empty()) st |= 1u << 5;
        if (g_cd_data_ready) st |= 1u << 6;
        return st;
    }
    if (phys == 0x1f801801) {
        if (g_cd_resp.empty()) return 0;
        uint8_t b = g_cd_resp[0];
        g_cd_resp.erase(g_cd_resp.begin());
        return b;
    }
    if (phys == 0x1f801802) {
        if (g_cd_pos < static_cast<int>(g_cd_data.size())) return g_cd_data[g_cd_pos++];
        return 0;
    }
    if (phys == 0x1f801803) return static_cast<uint32_t>(g_cd_int);
    if (phys == 0x1f801040) {
        uint32_t b = g_pad_rx < 0 ? 0xffu : static_cast<uint32_t>(g_pad_rx);
        g_pad_rx = -1;
        return b;
    }
    if (phys == 0x1f801044) return 0x7u;
    // The exchange reads CTRL, sets bit 4, and writes it back. Returning 0
    // dropped the ACK-enable bit. The interrupt's first check is before
    // init stores 0x1003, so a later read of that value does not skip it.
    if (phys == 0x1f80104a) return static_cast<uint32_t>(g_joy_ctrl) & 0xffffu;
    if (phys == 0x1f801104 || phys == 0x1f801114) return 0;
    if (phys == 0x1f801120) {
        g_timer2 = (g_timer2 + 0x400u) & 0xffffu;
        return g_timer2;
    }
    if (phys == 0x1f801124) return 0x200;
    return 0;
}

uint8_t* byte_ptr(uint32_t addr) {
    uint32_t p = phys_of(addr);
    if (p < k_ram) return g_ram + p;
    if (p >= 0x1f800000u && p < 0x1f800400u) return g_scratch + (p - 0x1f800000u);
    if (g_bios_ok && p >= 0x1fc00000u && p < 0x1fc80000u) return g_bios + (p - 0x1fc00000u);
    return nullptr;
}

void commit_pend(Host& h, int rd) {
    if (h.pend >= 0) {
        if (h.pend != rd && h.pend != 0) h.r[h.pend] = h.pval;
        h.pend = -1;
    }
    h.r[0] = 0;
}

struct HeldLoad {
    int pend;
    uint32_t pval;
};

HeldLoad hold_load(Host& h) {
    HeldLoad d{h.pend, h.pval};
    h.pend = -1;
    return d;
}

void restore_load(Host& h, HeldLoad d) {
    h.pend = d.pend;
    h.pval = d.pval;
}

void watch_one(Host& h, uint32_t addr, uint32_t size, const char* who, uint32_t slot,
               uint32_t good, bool hot, int& hits, const char* tag) {
    if (!hot || hits >= 3 || size == 0) return;
    if (addr + size <= slot || addr >= slot + 4) return;
    uint32_t cur = h.read32(slot);
    if (cur == good) return;
    hits++;
    char b[200];
    std::snprintf(b, sizeof b,
                  "%s %d pc %08x who %s addr %08x sz %u word %08x a0 %08x a1 %08x a2 %08x sp %08x",
                  tag, hits, h.pc, who, addr, size, cur, h.r[4], h.r[5], h.r[6], h.r[29]);
    note(b);
}

int g_padbyte_n = 0;

void note_padbyte(Host& h, uint32_t addr, uint32_t size, uint32_t val) {
    if (g_padbyte_n >= 6 || size == 0) return;
    if (addr + size <= 0x800e18d8u || addr > 0x800e18d8u) return;
    g_padbyte_n++;
    char b[80];
    std::snprintf(b, sizeof b, "padbyte %d pc %08x addr %08x val %08x", g_padbyte_n, h.pc, addr, val);
    note(b);
}

void watch_ra(Host& h, uint32_t addr, uint32_t size, const char* who) {
    watch_one(h, addr, size, who, g_ra_slot, g_ra_good, g_ra_hot, g_ra_hits, "ra hit");
    watch_one(h, addr, size, who, g_fn_slot, g_fn_good, g_fn_hot, g_fn_hits, "fn hit");
}

}  // namespace

struct FnFrame {
    uint32_t pc;
    uint32_t ra;
};
FnFrame g_fn_stack[256];
int g_fn_depth = 0;
// Set when consume returns from this chunk. A chunk that ends on a plain
// instruction must continue at the next address. The translator splits a
// fall-through at every branch target, and the one-instruction block at
// 0x80063af4 is the epilogue of the switch at 0x800638b8.
bool g_fn_returned = false;

const char* boundary_name(uint32_t pc) {
    switch (pc) {
    case 0x80081a68u: return "CdControl";
    case 0x80081ba4u: return "CdControlF";
    case 0x80081cd8u: return "CdControlB";
    case 0x800825a8u: return "CD_sync";
    case 0x80082828u: return "CD_ready";
    case 0x80083f0cu: return "CdRead";
    case 0x800840a8u: return "CdReadSync";
    case 0x800841acu: return "CdReadCallback";
    case 0x800841dcu: return "CdRead2";
    case 0x8008428cu: return "CdDiskReady";
    case 0x80081a40u: return "CdSyncCallback";
    case 0x80081a54u: return "CdReadyCallback";
    case 0x80081e84u: return "CdDataCallback";
    case 0x8005bda4u: return "cb_sync";
    case 0x8005bdd0u: return "cb_data";
    case 0x8005bdfcu: return "cb_ready";
    case 0x800758f0u: return "cb_report";
    default: return nullptr;
    }
}

uint32_t g_trace_lba = 0;
bool g_trace_tail = false;
bool g_trace_stop = false;

uint32_t trace_bcd_lba(Host& h, uint32_t ptr) {
    auto dec = [](uint32_t v) { return ((v >> 4) & 15u) * 10u + (v & 15u); };
    if (ptr < 0x80010000u || ptr >= 0x80200000u) return 0;
    return (dec(h.read8(ptr)) * 60u + dec(h.read8(ptr + 1))) * 75u + dec(h.read8(ptr + 2));
}

void boundary_line(const char* text) {
    std::FILE* out = std::fopen("build/coverage-bnd.log", "a");
    if (!out) return;
    std::fprintf(out, "%s\n", text);
    std::fclose(out);
}

void boundary_enter(Host& h, const char* name) {
    char b[220];
    char params[40] = "";
    uint32_t cmd = h.r[4] & 0xffu;
    if ((h.pc == 0x80081a68u || h.pc == 0x80081ba4u || h.pc == 0x80081cd8u) && cmd == 0x02u)
        g_trace_lba = trace_bcd_lba(h, h.r[5]);
    if (g_trace_lba >= 21130u) g_trace_tail = true;
    if ((h.pc == 0x80081a68u || h.pc == 0x80081ba4u || h.pc == 0x80081cd8u) &&
        h.r[5] >= 0x80010000u && h.r[5] < 0x80200000u) {
        std::snprintf(params, sizeof params, " params %02x %02x %02x %02x",
                      h.read8(h.r[5]), h.read8(h.r[5] + 1), h.read8(h.r[5] + 2), h.read8(h.r[5] + 3));
    }
    std::snprintf(b, sizeof b,
                  "bnd %s enter pc %08x a0 %08x a1 %08x a2 %08x a3 %08x ra %08x lba %u%s",
                  name, h.pc, h.r[4], h.r[5], h.r[6], h.r[7], h.r[31], g_trace_lba, params);
    boundary_line(b);
    if (g_trace_tail && (h.pc == 0x80081a68u || h.pc == 0x80081cd8u || h.pc == 0x80081ba4u) && cmd == 0x09u)
        g_trace_stop = true;
}

void boundary_leave(Host& h, const char* name) {
    char b[120];
    std::snprintf(b, sizeof b, "bnd %s leave v0 %08x lba %u", name, h.r[2], g_trace_lba);
    boundary_line(b);
    if (g_trace_stop) {
        std::snprintf(h.stop_reason, sizeof h.stop_reason, "boundary trace pause after lba %u", g_trace_lba);
        h.stopped = true;
    }
}

static void run_card_word_reset(Host& h) {
    if (h.tick(0x80045aa8u)) return;
    Fn80045aa8Mem words{};
    const uint32_t result = fn_80045aa8(h.r[4], &words);
    h.write32(0x800d6a94u, words.word_800d6a94);
    h.write32(0x800d6a90u, words.word_800d6a90);
    h.write32(0x800ae67cu, words.word_800ae67c);
    h.end_normal(3, 0xffffffffu);
    h.end_normal(2, result);
    stage1_leave(0x80045aa8u, result, h.vblanks);
    g_fn_returned = true;
}

static void run_set_ready_hook(Host& h) {
    if (h.tick(0x8005be50u)) return;
    constexpr uint32_t block_address = 0x800d89b8u;
    constexpr uint32_t hook_address = block_address + offsetof(CdInitBlock, ready_hook);
    CdInitBlock block{};
    block.ready_hook = h.read32(hook_address);
    const uint32_t previous = cd_set_ready_hook(&block, h.r[4]);
    h.write32(hook_address, block.ready_hook);
    h.end_normal(3, block_address);
    h.end_normal(2, previous);
    stage1_leave(0x8005be50u, previous, h.vblanks);
    g_fn_returned = true;
}

struct Replacement {
    uint32_t entry;
    Fn function;
};

static constexpr Replacement replacements[] = {
    {0x80045aa8u, run_card_word_reset},
    {0x8005be50u, run_set_ready_hook},
};

static Fn replacement_for(uint32_t pc) {
    if (std::getenv("AM3D_ZERO_SWAPS")) return nullptr;
    for (const auto& replacement : replacements) {
        if (replacement.entry == pc) return replacement.function;
    }
    return nullptr;
}

void host_dispatch(Host& h) {
    if (h.stopped || h.unwind) return;
    uint32_t pc = h.pc;
    uint32_t p = phys_of(pc);
    if (p == 0xa0 || p == 0xb0 || p == 0xc0) {
        h.bios(p == 0xa0 ? 'A' : p == 0xb0 ? 'B' : 'C');
        return;
    }
    int lo = 0;
    int hi = g_range_count;
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        if (pc < g_ranges[mid].lo) hi = mid;
        else if (pc >= g_ranges[mid].hi) lo = mid + 1;
        else {
            if (h.depth > 256) {
                h.stop_op(pc, 0);
                std::snprintf(h.stop_reason, sizeof h.stop_reason, "call depth at 0x%08x", pc);
                return;
            }
            h.depth++;
            if (g_fn_depth < 256) {
                g_fn_stack[g_fn_depth].pc = pc;
                g_fn_stack[g_fn_depth].ra = h.r[31];
            }
            g_fn_depth++;
            bool saved_ret = g_fn_returned;
            g_fn_returned = false;
            uint32_t end = g_ranges[mid].hi;
            const char* bname = boundary_name(pc);
            if (bname) boundary_enter(h, bname);
            const auto replacement = replacement_for(pc);
            (replacement ? replacement : g_ranges[mid].fn)(h);
            if (bname) boundary_leave(h, bname);
            bool fell = !g_fn_returned && !h.stopped && !h.unwind && h.pc + 4u == end;
            g_fn_returned = saved_ret;
            g_fn_depth--;
            h.depth--;
            if (fell) {
                h.pc = end;
                host_dispatch(h);
            }
            return;
        }
    }
    h.stop_op(pc, 0);
    if (pc == 0) {
        std::snprintf(h.stop_reason, sizeof h.stop_reason, "jr ra to 0, ra 0x%08x sp 0x%08x", h.r[31],
                      h.r[29]);
    } else {
        uint32_t caller = g_fn_depth > 0 ? g_fn_stack[g_fn_depth - 1].pc : 0;
        std::snprintf(h.stop_reason, sizeof h.stop_reason,
                      "unnamed target 0x%08x ra %08x sp %08x from %08x", pc, h.r[31], h.r[29],
                      caller);
    }
}

bool Host::load() {
    std::memset(g_ram, 0, sizeof g_ram);
    std::memset(g_scratch, 0, sizeof g_scratch);
    std::ifstream exe("build/disc/SLUS_004.91", std::ios::binary);
    if (!exe) {
        note("exe missing: build/disc/SLUS_004.91");
        return false;
    }
    exe.seekg(0x800);
    exe.read(reinterpret_cast<char*>(g_ram + 0x10000), 0xb5800);
    std::ifstream bios("build/bios/scph5501.bin", std::ios::binary);
    if (bios) {
        bios.read(reinterpret_cast<char*>(g_bios), sizeof g_bios);
        g_bios_ok = true;
        note("bios scph5501.bin");
    } else {
        note("bios missing: build/bios/scph5501.bin");
    }
    load_track();
    cop0[12] = 0x0000ff01u;
    std::snprintf(screen, sizeof screen, "%s", "");
    return true;
}

void call_guest(Host& h, uint32_t func, bool irq_frame) {
    if (func < 0x80010000u || func >= 0x800c5800u) return;
    HeldLoad held = hold_load(h);
    uint32_t saved_r[32];
    std::memcpy(saved_r, h.r, sizeof saved_r);
    uint32_t saved_hi = h.hi;
    uint32_t saved_lo = h.lo;
    uint32_t saved_pc = h.pc;
    uint32_t saved_sr = h.cop0[12];
    uint32_t saved_cause = h.cop0[13];
    uint32_t saved_epc = h.cop0[14];
    int saved_slot = h.slot;
    int saved_pend = h.pend;
    bool outer = g_in_irq;
    g_in_irq = true;
    if (irq_frame) {
        h.cop0[14] = saved_pc;
        h.cop0[13] = 0x400;
        h.cop0[12] = (saved_sr & ~0x3fu) | ((saved_sr << 2) & 0x3fu);
    }
    h.r[31] = Host::k_sentinel;
    cover(func);
    h.pc = func;
    h.slot = 0;
    host_dispatch(h);
    g_in_irq = outer;
    if (h.stopped) {
        restore_load(h, held);
        return;
    }
    std::memcpy(h.r, saved_r, sizeof saved_r);
    h.hi = saved_hi;
    h.lo = saved_lo;
    h.pc = saved_pc;
    h.cop0[12] = saved_sr;
    h.cop0[13] = saved_cause;
    h.cop0[14] = saved_epc;
    h.slot = saved_slot;
    h.slot_gen++;
    h.pend = saved_pend;
    h.unwind = false;
    h.r[0] = 0;
    restore_load(h, held);
}

void card_begin(int busy, uint32_t port) {
    static int n = 0;
    if (n < 8) {
        n++;
        char b[96];
        std::snprintf(b, sizeof b, "card begin %d port %08x busy %02x", n, port, busy);
        note(b);
    }
    if (const char* e = std::getenv("AM3D_CARD")) {
        if (e[0] != 0) {
            static bool once = false;
            if (!once) {
                once = true;
                note("AM3D_CARD set, no image, both ports stay empty");
            }
        }
    }
    if (g_card_due_on) return;
    g_card_status = busy;
    g_card_due = g_emu_cycle + k_card_slot;
    g_card_due_on = true;
}

void card_pump() {
    if (!g_card_due_on) return;
    if (static_cast<int32_t>(g_emu_cycle - g_card_due) < 0) return;
    g_card_due_on = false;
    g_card_status = 0x11;
    if (g_card_qn <= 2) {
        g_card_q[g_card_qn++] = CardPost{0xF0000011u, 0x100u};
        g_card_q[g_card_qn++] = CardPost{0xF4000001u, 0x100u};
    }
    static int n = 0;
    if (n < 4) {
        n++;
        note("card timeout");
    }
}

void deliver_events(Host& h, uint32_t cls, uint32_t spec) {
    for (size_t i = 0; i < g_events.size(); i++) {
        Event& e = g_events[i];
        if (!e.enabled || e.cls != cls || e.spec != spec) continue;
        if ((e.mode & 0x1000u) == 0 || e.func == 0) continue;
        call_guest(h, e.func, false);
        if (h.stopped) return;
    }
}

void service_irqs(Host& h) {
    if (g_in_irq || g_in_trap || h.stopped || h.unwind) return;
    if (g_card_qn != 0 && (h.cop0[12] & 1u) != 0) {
        int n = g_card_qn;
        g_card_qn = 0;
        for (int i = 0; i < n; i++) {
            deliver_events(h, g_card_q[i].cls, g_card_q[i].spec);
            if (h.stopped) return;
        }
    }
    if (g_cd_ev_n != 0 && (h.cop0[12] & 1u) != 0) {
        int n = g_cd_ev_n;
        g_cd_ev_n = 0;
        for (int i = 0; i < n; i++) {
            deliver_events(h, 0xF4000001u, g_cd_ev[i]);
            if (h.stopped) return;
        }
    }
    if ((h.cop0[12] & 1u) == 0) return;
    uint32_t im = (h.cop0[12] >> 8) & 0xffu;
    uint32_t pend = g_i_stat & g_i_mask & im;
    if (g_cd_cont && g_cd_int != 0) {
        if ((pend & 4u) == 0) {
            if (g_log.find("cont masked") == std::string::npos) {
                char b[80];
                std::snprintf(b, sizeof b, "cont masked stat %08x mask %08x im %02x", g_i_stat,
                              g_i_mask, im);
                note(b);
            }
        } else {
            uint32_t func = h.read32(0x800B646Cu);
            if (func >= 0x80010000u && func < 0x800c5800u) {
                int code = g_cd_int;
                if (g_log.find("cont enter") == std::string::npos) {
                    char b[80];
                    std::snprintf(b, sizeof b, "cont enter func %08x code %d lba %u", func, code,
                                  g_cd_lba);
                    note(b);
                }
                g_cd_cont = false;
                note_cd_enter(h);
                call_guest(h, func, true);
                note_cd_leave();
                if (h.stopped) return;
                if (g_cd_int == code) g_cd_cont = false;
                if (g_cd_int == 0) g_i_stat &= ~4u;
            }
        }
    }
    for (int bit = 3; bit <= 6; bit++) {
        if ((pend & (1u << bit)) == 0) continue;
        uint32_t func = h.read32(0x800B6464u + static_cast<uint32_t>(bit) * 4u);
        if (func < 0x80010000u || func >= 0x800c5800u) continue;
        if (g_log.find("irq enter ") == std::string::npos) {
            char b[48];
            std::snprintf(b, sizeof b, "irq enter bit %d func %08x", bit, func);
            note(b);
        }
        uint32_t seq = g_dma_seq;
        call_guest(h, func, true);
        if (bit != 3 || g_dma_seq == seq) g_i_stat &= ~(1u << bit);
        if (h.stopped) return;
        pend = g_i_stat & g_i_mask & im;
    }
}

void deliver_cd_trap(Host& h) {
    if (g_in_trap || g_hook_buf == 0) return;
    uint32_t gp = h.read32(g_hook_buf + 0x2c);
    if (h.r[29] < 0x80010000u || h.r[29] >= 0x80200000u) return;
    uint32_t saved_r[32];
    std::memcpy(saved_r, h.r, sizeof saved_r);
    uint32_t saved_hi = h.hi;
    uint32_t saved_lo = h.lo;
    uint32_t saved_pc = h.pc;
    uint32_t saved_sr = h.cop0[12];
    int saved_slot = h.slot;
    HeldLoad held = hold_load(h);
    g_in_trap = true;
    h.r[28] = gp;
    h.cop0[14] = saved_pc;
    h.cop0[13] = 0x400;
    h.cop0[12] = (saved_sr & ~0x3fu) | ((saved_sr << 2) & 0x3fu);
    // Startup sp is 0x80010c64. The top of RAM is a guest buffer
    // (MISSION.INI at 0x801fbce0, 17183 bytes). A trap stack at 0x801fff00
    // sits inside that buffer, and the last sector copy writes the saved ra.
    // Use the RAM below the EXE, and do not reset sp if a trap is already there.
    if (h.r[29] < 0x80000000u || h.r[29] >= 0x8000e000u) h.r[29] = 0x8000e000u;
    h.r[31] = Host::k_sentinel;
    h.slot = 0;
    h.pc = 0x80085938u;
    if (g_log.find("trap enter") == std::string::npos) note("trap enter");
    note_cd_enter(h);
    host_dispatch(h);
    note_cd_leave();
    h.unwind = false;
    g_in_trap = false;
    if (h.stopped) {
        restore_load(h, held);
        return;
    }
    std::memcpy(h.r, saved_r, sizeof saved_r);
    h.hi = saved_hi;
    h.lo = saved_lo;
    h.pc = saved_pc;
    h.cop0[12] = saved_sr;
    h.slot = saved_slot;
    h.slot_gen++;
    restore_load(h, held);
}

void feed_sector(Host& h);
void cdda_service();

bool Host::tick(uint32_t at) {
    Stage1Probe probe;
    pc = at;
    r[0] = 0;
    if (stopped || unwind) return true;
    if (suppress_irq) return false;
    g_emu_cycle = insns + g_vsync_credit;
    static const bool continue_past_legal = std::getenv("AM3D_PROBE_PAST_LEGAL") != nullptr;
    uint32_t budget = continue_past_legal ? 170000000u : k_budget;
    if (const char* diag = std::getenv("AM3D_DIAG")) {
        if (diag[0] != 0) budget *= 4u;
    }
    if (++insns >= budget) {
        std::snprintf(stop_reason, sizeof stop_reason,
                      "%sbudget at 0x%08x vblank %u guest %u ra %08x a0 %08x actor %08x %08x %08x",
                      std::getenv("AM3D_DIAG") != nullptr ? "DIAG " : "",
                      at, vblanks, read32(0x800b7528u), r[31], r[4], read32(0x80139f54u + 0x18u),
                      read32(0x80139f54u + 0x1cu), read32(0x80139f54u + 0x20u));
        last_wait = at;
        stopped = true;
        return true;
    }
    if (!g_in_irq && !g_in_trap) {
        card_pump();
        service_irqs(*this);
    }
    if (pal_window() && (at == 0x80074360u || at == 0x80081964u || at == 0x80082f84u ||
                         at == 0x8007466cu || at == 0x80074904u || at == 0x80074cd0u ||
                         at == 0x80074884u || at == 0x800741b8u)) {
        char b[160];
        std::snprintf(b, sizeof b, "pal cb %08x a0 %08x ra %08x sp %08x vb %u", at, r[4], r[31],
                      r[29], vblanks);
        note(b);
        note_xfer(at == 0x80074904u ? "cb-after" : "cb-before");
        if (at == 0x80074360u) {
            for (int i = 0; i < 8; i++) {
                uint32_t w = read32(r[29] + static_cast<uint32_t>(i * 4));
                if (w >= 0x80010000u && w < 0x800c5800u) {
                    char s[64];
                    std::snprintf(s, sizeof s, "pal stack %d %08x", i, w);
                    note(s);
                }
            }
        }
    }
    if (at == 0x8005d6c0u && vblanks > 11000u) {
        static int n = 0;
        if (n < 8) {
            n++;
            char b[96];
            std::snprintf(b, sizeof b, "disc ready %d v0 %08x flags %08x vb %u ra %08x", n, r[2],
                          read32(0x800e152c), vblanks, r[31]);
            note(b);
        }
    }
    if (at == 0x8007d40cu && vblanks > 12000u) {
        static int n = 0;
        if (n < 4) {
            n++;
            char b[96];
            std::snprintf(b, sizeof b, "wait3 %d a0 %08x flags %08x vb %u ra %08x", n, r[4],
                          read32(0x800e152c), vblanks, r[31]);
            note(b);
        }
    }
    if (!g_in_irq && !g_in_trap) {
        feed_sector(*this);
        cdda_service();
    }
    if (stopped) return true;
    if (at == 0x8008dbdcu) {
        static int n = 0;
        if (n < 12) {
            n++;
            auto bytes = [&](uint32_t p) {
                std::string s;
                if (p < 0x80010000u || p >= 0x80200000u) return s;
                for (int i = 0; i < 24; i++) {
                    char h[4];
                    std::snprintf(h, sizeof h, "%02x", read8(p + static_cast<uint32_t>(i)));
                    s += h;
                }
                return s;
            };
            char b[240];
            std::snprintf(b, sizeof b, "file open %d ra %08x a0 %08x a1 %08x flag %08x b0 %s b1 %s",
                          n, r[31], r[4], r[5], read32(0x800e3678u), bytes(r[4]).c_str(),
                          bytes(r[5]).c_str());
            note(b);
        }
    }
    if (at == 0x80059de4u || at == 0x80065728u) {
        static int n = 0;
        if (n < 16) {
            n++;
            auto str = [&](uint32_t p) {
                std::string s;
                if (p < 0x80010000u || p >= 0x80200000u) return s;
                for (int i = 0; i < 32; i++) {
                    uint8_t c = read8(p + static_cast<uint32_t>(i));
                    if (c == 0) break;
                    if (c < 32 || c > 126) return std::string();
                    s.push_back(static_cast<char>(c));
                }
                return s;
            };
            char b[180];
            std::snprintf(b, sizeof b, "card fn %08x n %d ra %08x a0 %08x a1 %08x s %s", at, n,
                          r[31], r[4], r[5], str(r[4]).c_str());
            note(b);
        }
    }
    if (at == 0x80081a68u && (r[4] == 2u || r[4] == 0x09u || r[4] == 0x15u)) {
        static int n = 0;
        if (n < 40) {
            n++;
            char b[120];
            std::snprintf(b, sizeof b, "cdctl %d cmd %02x ra %08x sp %08x lba %u", n, r[4], r[31],
                          r[29], g_cd_lba);
            note(b);
        }
    }
    if (at == 0x8008f6ccu || at == 0x8008f6fcu || at == 0x8008e3dcu) {
        static int n = 0;
        if (n < 16) {
            n++;
            std::string s;
            if (at == 0x8008f6ccu && r[4] >= 0x80010000u && r[4] < 0x80200000u) {
                for (int i = 0; i < 40; i++) {
                    uint8_t c = read8(r[4] + static_cast<uint32_t>(i));
                    if (c == 0) break;
                    if (c < 32 || c > 126) break;
                    s.push_back(static_cast<char>(c));
                }
            }
            char b[160];
            std::snprintf(b, sizeof b, "fs %d pc %08x ra %08x a0 %08x path %s", n, at, r[31], r[4],
                          s.c_str());
            note(b);
        }
    }
    if (at == 0x8007d464u && g_gte_n < 20 && insns >= g_gte_next) {
        char b[140];
        std::snprintf(b, sizeof b,
                      "rcnt3 %d pc %08x ra %08x s0 %08x v0 %08x gate %08x cnt %08x", g_gte_n, at,
                      r[31], r[16], r[2], read32(0x800e197cu), read32(0x800e1980u));
        note(b);
        g_gte_n++;
        g_gte_next = insns + 1000000u;
    }
    if (at >= 0x8006ebbcu && at < 0x8006ed3cu && g_gte_n < 20 && insns >= g_gte_next) {
        char b[160];
        std::snprintf(b, sizeof b,
                      "gte %d pc %08x ra %08x sp %08x r4 %08x r5 %08x r6 %08x r7 %08x",
                      g_gte_n, at, r[31], r[29], r[4], r[5], r[6], r[7]);
        note(b);
        g_gte_n++;
        g_gte_next = insns + 1000000u;
    }
    if (!g_flip_saved &&
        (pc == 0x800865c8u || pc == 0x80086bbcu || pc == 0x80086cecu || pc == 0x80086df8u ||
         pc == 0x80086530u)) {
        g_flip_saved = true;
        dump_cover("build/coverage-flip.txt", vblanks, "flip-call");
        note("coverage flip");
    }
    bool reached_legal_checkpoint = false;
    if (!g_legal_saved && g_slots_logged && g_legal_vblank != 0 &&
        vblanks >= g_legal_vblank + 300u && g_log.find("pad poll") != std::string::npos) {
        g_legal_saved = true;
        reached_legal_checkpoint = true;
        dump_cover("build/coverage-legal.txt", vblanks, "legal-logged");
        dump_vram("build/coverage-vram-legal.bin");
        g_legal_mark = vblanks;
        note("coverage legal");
    }
    if (!g_title_saved && g_legal_saved && (!continue_past_legal || reached_legal_checkpoint) &&
        ram_contains("TITLE")) {
        g_title_saved = true;
        dump_cover("build/coverage-title.txt", vblanks, "title-string");
        note("coverage title");
    }
    if (g_legal_saved && !g_title_saved && !continue_past_legal) {
        note("coverage title unreachable");
        std::snprintf(stop_reason, sizeof stop_reason,
                      "frame %u screen coverage legal logged", vblanks);
        stopped = true;
#ifdef AM3D_HYBRID_SDL
        // The final upload gate is after the legal frame was disabled.
        // Keep the previously presented texture while the user closes it.
        if (g_sdl_presented && !g_sdl_closed) hybrid_sdl_events(true);
#endif
        return true;
    }
    if ((insns & 0x3fffffu) == 0) {
        std::fprintf(stderr, "pc 0x%08x insns %u vblank %u gpu %u\n", at, insns, vblanks, gpu_words);
    }
    if ((at == 0x80082d04u || at == 0x80082e74u || at == 0x80082628u || at == 0x800828a8u) &&
        g_cd_last != 0) {
        auto wake = [&](uint32_t addr) {
            uint32_t p = phys_of(addr);
            if (p < k_ram && g_ram[p] == 0) g_ram[p] = 2;
        };
        bool reading = g_cd_last == 0x06 || g_cd_last == 0x1b;
        if (read32(0x800b646cu) != 0 && g_hook_buf != 0) {
            if (g_cd_int != 0) deliver_cd_trap(*this);
        } else {
            wake(0x800b628cu);
            wake(r[18]);
            if (reading) {
                if (g_log.find("sync bytes") == std::string::npos) {
                    char b[64];
                    std::snprintf(b, sizeof b, "sync bytes %02x %02x %02x cmd %02x", g_ram[0xb628c],
                                  g_ram[0xb628d], g_ram[0xb628e], g_cd_last);
                    note(b);
                }
                g_ram[0xb628d] = 1;
                g_ram[0xb628e] = 0;
            }
        }
    }
    if (g_slots_logged && g_legal_vblank == 0) g_legal_vblank = vblanks == 0 ? 1u : vblanks;
    if (at == 0x8007d234u && vblanks > 8000u && g_log.find("hot ra 4") == std::string::npos) {
        int n = 0;
        for (int i = 1; i <= 4; i++) {
            char key[16];
            std::snprintf(key, sizeof key, "hot ra %d", i);
            if (g_log.find(key) != std::string::npos) n = i;
        }
        char key[24];
        std::snprintf(key, sizeof key, "%08x", r[31]);
        if (n == 0 || g_log.find(key) == std::string::npos) {
            char b[48];
            std::snprintf(b, sizeof b, "hot ra %d %08x a0 %08x", n + 1, r[31], r[4]);
            note(b);
        }
    }
    if (at == 0x8007538cu && g_log.find("cmd12") == std::string::npos) {
        char b[80];
        std::snprintf(b, sizeof b, "cmd12 flags %08x masked %08x a0 %08x", read32(0x800e152cu),
                      r[2], r[4]);
        note(b);
    }
    if (at == 0x800751d0u && vblanks > 8000u && g_log.find("fs late") == std::string::npos) {
        char b[64];
        std::snprintf(b, sizeof b, "fs late %08x bit %08x a0 %08x", read32(0x800e152cu), r[2], r[4]);
        note(b);
    }
    if (at == 0x800635f0u && g_log.find("dev jalr") == std::string::npos) {
        char b[64];
        std::snprintf(b, sizeof b, "dev jalr %08x a0 %08x a1 %08x", r[2], r[4], r[5]);
        note(b);
    }
    if (at == 0x80062a88u && g_log.find("dev ret") == std::string::npos) {
        char b[48];
        std::snprintf(b, sizeof b, "dev ret %08x", r[2]);
        note(b);
    }
    if (at == 0x80062abcu && g_log.find("rcnt wait") == std::string::npos) {
        char b[120];
        std::snprintf(b, sizeof b, "rcnt wait now %08x start %08x mode %08x count %08x half %04x", r[2],
                      r[18], read32(0x800e1968u), read32(0x800e196cu), read16(0x800e19b2u));
        note(b);
    }
    if (at == 0x800781d0u) {
        g_fn_slot = r[29] - 32u + 24u;
        g_fn_good = r[31];
        g_fn_hot = true;
        g_fn_saved = false;
        g_fn_saw_back = false;
        g_jr_target = 0;
        g_saw_epi = false;
        g_fn_hits = 0;
        if (r[31] < 0x80010000u && g_log.find("fn entry") == std::string::npos) {
            uint32_t caller = g_fn_depth > 0 ? g_fn_stack[g_fn_depth - 1].pc : 0;
            char b[80];
            std::snprintf(b, sizeof b, "fn entry ra %08x sp %08x from %08x", r[31], r[29], caller);
            note(b);
        }
    }
    if (at == 0x800781f0u) g_fn_saved = true;
    if (at == 0x80078200u && g_fn_hot && g_log.find("fn store") == std::string::npos) {
        uint32_t dest = r[7] + 24u;
        if (dest < g_fn_slot + 4 && g_fn_slot < dest + 4) {
            char b[120];
            std::snprintf(b, sizeof b, "fn store dest %08x a2 %08x a3 %08x sp %08x slot %08x", dest,
                          r[6], r[7], r[29], g_fn_slot);
            note(b);
        }
    }
    if (at == 0x8007b54cu) {
        static bool once = false;
        if (!once) {
            once = true;
            char b[80];
            std::snprintf(b, sizeof b, "bit wait s5 %08x w %08x v1 %08x", r[21], read32(r[21] + 4u),
                          r[3]);
            note(b);
        }
    }
    if (at == 0x80078220u) g_fn_target = r[2];
    if (at == 0x80063900u && g_fn_hot) g_jr_target = r[2];
    if (at == 0x80063b04u && g_fn_hot) g_saw_epi = true;
    if (at == 0x80078228u) g_fn_saw_back = true;
    if (at == 0x8007822cu && g_fn_hot && read32(r[29] + 24u) != g_fn_good &&
        g_log.find("fn load") == std::string::npos) {
        char b[140];
        std::snprintf(b, sizeof b,
                      "fn load sp %08x word %08x good %08x back %u tgt %08x jr %08x epi %u",
                      r[29], read32(r[29] + 24u), g_fn_good, g_fn_saw_back ? 1u : 0u, g_fn_target,
                      g_jr_target, g_saw_epi ? 1u : 0u);
        note(b);
    }
    if (at == 0x80078234u && r[31] < 0x80010000u && g_log.find("fn jr") == std::string::npos) {
        char b[96];
        std::snprintf(b, sizeof b, "fn jr ra %08x sp %08x slot %08x saved %u good %08x", r[31],
                      r[29], read32(r[29] + 24u), g_fn_saved ? 1u : 0u, g_fn_good);
        note(b);
        g_fn_hot = false;
    }
    if (at == 0x800781e8u && r[2] < 0x80010000u && g_log.find("bad ptr") == std::string::npos) {
        char b[120];
        std::snprintf(b, sizeof b, "bad ptr %08x ra %08x a0 %08x sp %08x base %08x", r[2], r[31],
                      r[4], r[29], r[8]);
        note(b);
    }
    if (at == 0x80074904u && g_cd_lba == 548u && g_log.find("ra ok") == std::string::npos) {
        char b[80];
        std::snprintf(b, sizeof b, "ra ok %08x lba %u", r[31], g_cd_lba);
        note(b);
    }
    if (at == 0x80074678u && g_cd_lba >= 539u && g_cd_lba < 560u) {
        g_ra_slot = r[29] + 28u;
        g_ra_good = read32(g_ra_slot);
        g_ra_hot = true;
        g_ra_hits = 0;
        if (g_mcpy_n < 12) {
            char b[96];
            std::snprintf(b, sizeof b, "ra slot %08x good %08x sp %08x ra %08x lba %u", g_ra_slot,
                          g_ra_good, r[29], r[31], g_cd_lba);
            note(b);
        }
    }
    if (at == 0x8007f598u && g_ra_hot) {
        char b[120];
        std::snprintf(b, sizeof b, "mcpy hot a0 %08x a1 %08x a2 %08x ra %08x", r[4], r[5], r[6],
                      r[31]);
        note(b);
    }
    if (at == 0x8007f598u && g_cd_lba >= 539u && g_mcpy_n < 8) {
        g_mcpy_n++;
        char b[96];
        std::snprintf(b, sizeof b, "mcpy %d a0 %08x a1 %08x a2 %08x sp %08x", g_mcpy_n, r[4], r[5],
                      r[6], r[29]);
        note(b);
    }
    if (at == 0x80074904u && g_ra_hot) {
        uint32_t word = g_ra_slot ? read32(g_ra_slot) : 0;
        if (r[31] != 0x8005bdecu || word != 0x8005bdecu) {
            char b[96];
            std::snprintf(b, sizeof b, "ra exit %08x slot %08x word %08x lba %u", r[31], g_ra_slot,
                          word, g_cd_lba);
            note(b);
        }
        g_ra_hot = false;
    }
    if (at == 0x8007466cu && g_cd_lba >= 547u && g_log.find("cb sp") == std::string::npos) {
        auto w = [&](uint32_t a) { return read32(a); };
        char b[160];
        std::snprintf(b, sizeof b, "cb sp %08x ra %08x p76 %08x p80 %08x p88 %08x p96 %08x p108 %08x",
                      r[29], r[31], w(0x800e1508u + 76u), w(0x800e1508u + 80u), w(0x800e1508u + 88u),
                      w(0x800e1508u + 96u), w(0x800e1508u + 108u));
        note(b);
    }
    if (at == 0x8007d40cu && g_log.find("rcnt spin") == std::string::npos) {
        char b[80];
        std::snprintf(b, sizeof b, "rcnt spin a0 %08x ra %08x slot0 %08x c3 %08x", r[4], r[31],
                      read32(0x800B6464u), read32(0x800e1980u));
        note(b);
    }
    if (at == 0x8007cc18u) {
        static int n = 0;
        if (n < 6) {
            n++;
            char b[64];
            std::snprintf(b, sizeof b, "ticker %d vblank %u ra %08x", n, vblanks, r[31]);
            note(b);
        }
    }
    if (tail_log() && (at == 0x8007466cu || at == 0x8007490cu || at == 0x800749a0u ||
                       at == 0x80074a90u || at == 0x8005bda4u || at == 0x8005bdfcu ||
                       at == 0x8005bdd0u || at == 0x80074bd4u || at == 0x80075024u ||
                       at == 0x80074da8u || at == 0x800836d4u || at == 0x80074ce8u ||
                       at == 0x80075144u)) {
        char b[80];
        std::snprintf(b, sizeof b, "cb %08x a0 %08x ra %08x vb %u", at, r[4], r[31], vblanks);
        note(b);
    }
    if (at == 0x80074cd4u && g_log.find("after clear") == std::string::npos) {
        char b[96];
        std::snprintf(b, sizeof b, "after clear s1 %08x s5 %08x flags %08x vblank %u", r[17], r[21],
                      read32(0x800e152cu), vblanks);
        note(b);
    }
    if (at == 0x80062a6cu && g_log.find("wait pend") == std::string::npos) {
        char b[96];
        std::snprintf(b, sizeof b, "wait pend cd %d stat %08x mask %08x flags %08x", g_cd_int,
                      g_i_stat, g_i_mask, read32(0x800e152cu));
        note(b);
    }
    if (at == 0x80062abcu && g_log.find("cb slots") == std::string::npos) {
        char b[160];
        std::snprintf(b, sizeof b, "cb slots %08x %08x %08x %08x %08x %08x %08x %08x",
                      read32(0x800b7508u), read32(0x800b750cu), read32(0x800b7510u),
                      read32(0x800b7514u), read32(0x800b7518u), read32(0x800b751cu),
                      read32(0x800b7520u), read32(0x800b7524u));
        note(b);
    }
    if (at == 0x8007ced0u && g_log.find("rcnt upd") == std::string::npos) {
        char b[48];
        std::snprintf(b, sizeof b, "rcnt upd a0 %08x", r[4]);
        note(b);
    }
    if (at == 0x8007fd30u && g_log.find("start rcnt 4") == std::string::npos) {
        int n = 0;
        for (int i = 1; i <= 4; i++) {
            char key[16];
            std::snprintf(key, sizeof key, "start rcnt %d", i);
            if (g_log.find(key) != std::string::npos) n = i;
        }
        char b[48];
        std::snprintf(b, sizeof b, "start rcnt %d a0 %08x", n + 1, r[4]);
        note(b);
    }
    if (at == 0x800751d0u) {
        static int n = 0;
        if (n < 4) {
            char b[64];
            std::snprintf(b, sizeof b, "cd flags %08x bit %u vblank %u", read32(0x800e152cu), r[2],
                          vblanks);
            note(b);
            n++;
        }
    }
    if (at == 0x800635f0u && g_log.find("skip fn") == std::string::npos) {
        char b[48];
        std::snprintf(b, sizeof b, "skip fn %08x a0 %08x", r[2], r[4]);
        note(b);
    }
    if (at == 0x80062a88u) {
        static int n = 0;
        if (n < 4 || (r[2] != 0 && g_log.find("skip ret nz") == std::string::npos)) {
            char b[80];
            std::snprintf(b, sizeof b, "skip ret %08x vblank %u flags %08x", r[2], vblanks,
                          read32(0x800e152cu));
            note(b);
            if (r[2] != 0) note("skip ret nz");
            n++;
        }
    }
    if (at == 0x80062ac0u) {
        static uint32_t mark = 0;
        if (vblanks >= mark) {
            char b[72];
            std::snprintf(b, sizeof b, "timer delta %08x now %08x base %08x vblank %u", r[2],
                          read32(0x800e196cu), r[18], vblanks);
            note(b);
            mark = vblanks + 400u;
        }
    }
    if (at == 0x80062accu && g_log.find("timer out") == std::string::npos) {
        char b[48];
        std::snprintf(b, sizeof b, "timer out vblank %u", vblanks);
        note(b);
    }
    if (at == 0x8005d6f4u && g_log.find("date cmp") == std::string::npos) {
        char b[96];
        std::snprintf(b, sizeof b, "date cmp v0 %08x %08x %08x %08x %08x", r[2], read32(0x800d89dcu),
                      read32(0x800d89e0u), read32(0x800d89e4u), read32(0x800d89e8u));
        note(b);
    }
    if (at == 0x80064328u) {
        char b[96];
        std::snprintf(b, sizeof b, "mask %s vblank %u and %08x w6 %04x mask %08x s5 %08x",
                      r[2] ? "hit" : "miss", vblanks, r[2], read16(r[21] + 6u), r[8], r[21]);
        note(b);
    }
    if (at == 0x80064d6cu && g_pad_polls < 24) {
        char b[64];
        std::snprintf(b, sizeof b, "poll fn %d vblank %u ra %08x", g_pad_polls, vblanks, r[31]);
        note(b);
    }
    if (at == 0x80064f8cu) {
        if (g_pad_polls < 24) {
            char b[96];
            std::snprintf(b, sizeof b, "pad poll %d vblank %u s0 %08x a0 %08x", g_pad_polls, vblanks,
                          r[16], r[4]);
            note(b);
        }
        if (g_poll_vblank == 0) g_poll_vblank = vblanks;
        g_pad_polls++;
    }
    // +4, +8, and +6 have been stored by the time either successor runs.
    if (at == 0x80064fb0u || at == 0x8006508cu) {
        uint16_t w4 = read16(0x800dd748u + 4u);
        uint16_t w6 = read16(0x800dd748u + 6u);
        uint16_t w8 = read16(0x800dd748u + 8u);
        if (g_log.find("pad words") == std::string::npos) {
            char b[80];
            std::snprintf(b, sizeof b, "pad words +4 %04x +6 %04x +8 %04x", w4, w6, w8);
            note(b);
        }
        static uint16_t prev4 = 0;
        static int edges = 0;
        if (w4 != prev4 && edges < 6) {
            char b[80];
            std::snprintf(b, sizeof b, "pad edge vblank %u +4 %04x +6 %04x +8 %04x", vblanks, w4, w6,
                          w8);
            note(b);
            edges++;
            prev4 = w4;
        }
    }
    if (at == 0x800741b8u && g_log.find("bit2 fn") == std::string::npos) {
        char b[48];
        std::snprintf(b, sizeof b, "bit2 fn a0 %08x ra %08x", r[4], r[31]);
        note(b);
    }
    if (at == 0x8005bde4u && g_slots_logged) {
        char b[64];
        std::snprintf(b, sizeof b, "data cb %08x a0 %08x", r[2], r[4]);
        note(b);
    }
    if (at == 0x8001d5dcu && g_log.find("read ret") == std::string::npos) {
        char b[80];
        std::snprintf(b, sizeof b, "read ret v0 %08x a2 %08x b0 %02x", r[2], r[6], read8(0x800e655cu));
        note(b);
    }
    if ((at == 0x80075430u || at == 0x80082448u) && g_log.find("old stop") == std::string::npos) {
        char b[80];
        std::snprintf(b, sizeof b, "old stop %08x sp %08x ra %08x a0 %08x", at, r[29], r[31], r[4]);
        note(b);
    }
    if (at == 0x800836d4u && g_log.find("cd handler") == std::string::npos) note("cd handler");
    if (at == 0x800749a0u) {
        uint32_t byte = r[4] & 0xffu;
        if (g_log.find("cb 800749a0") == std::string::npos) {
            char b[48];
            std::snprintf(b, sizeof b, "cb 800749a0 a0 %02x", byte);
            note(b);
        } else if (byte == 1u && g_log.find("cb 800749a0 a0 01") == std::string::npos) {
            note("cb 800749a0 a0 01");
        }
    }
    if (at == 0x8007490cu && g_log.find("cb 8007490c") == std::string::npos) note("cb 8007490c");
    if (at == 0x8007466cu && g_log.find("cb 8007466c") == std::string::npos) note("cb 8007466c");
    if (at == 0x8008176cu && g_log.find("CdInit") == std::string::npos) note("CdInit");
    if (at == 0x80083194u && g_log.find("CD_init ") == std::string::npos) note("CD_init");
    if ((at == 0x8008317cu || at == 0x800831fcu) && g_log.find("cd intr jal") == std::string::npos) {
        char b[80];
        std::snprintf(b, sizeof b, "cd intr jal %08x a0 %08x a1 %08x", at, r[4], r[5]);
        note(b);
    }
    if (at == 0x800857a8u && g_log.find("hook5 ") == std::string::npos) {
        char b[80];
        std::snprintf(b, sizeof b, "hook5 v0 %08x a0 %08x a1 %08x", r[2], r[4], r[5]);
        note(b);
    }
    if (at == 0x8008f5bcu) {
        uint32_t w = read32(0x800bcde8u);
        if (g_log.find("cb run") == std::string::npos) {
            char b[64];
            std::snprintf(b, sizeof b, "cb run word %08x", w);
            note(b);
        } else if ((w & 0x80000000u) == 0 && g_log.find("cb live") == std::string::npos) {
            char b[64];
            std::snprintf(b, sizeof b, "cb live word %08x", w);
            note(b);
        }
    }
    if (at == 0x8008dc44u) {
        static int n = 0;
        uint32_t st = r[4] >= 0x80010000u && r[4] < 0x80200000u ? read32(r[4]) : 0;
        if (n < 8) {
            n++;
            char b[96];
            std::snprintf(b, sizeof b, "cb body %d a0 %08x st %08x done %08x ra %08x", n, r[4], st,
                          read32(0x800bcdd8u), r[31]);
            note(b);
        }
    }
    if (at == 0x80085714u && r[4] == 2u && g_log.find("cd intr irq2") == std::string::npos) {
        uint32_t p = phys_of(0x800b74e8u);
        uint32_t w = 0;
        if (p + 4 <= k_ram) std::memcpy(&w, g_ram + p, 4);
        char b[96];
        std::snprintf(b, sizeof b, "cd intr irq2 v0 %08x a1 %08x table %08x", r[2], r[5], w);
        note(b);
    }
    if (at == 0x800856e4u && g_log.find("reset jalr") == std::string::npos) {
        char b[48];
        std::snprintf(b, sizeof b, "reset jalr v0 %08x", r[2]);
        note(b);
    }
    if (at == 0x8008587cu && g_log.find("entry half") == std::string::npos) {
        char b[48];
        std::snprintf(b, sizeof b, "entry half %04x", r[2] & 0xffffu);
        note(b);
    }
    if (at == 0x80085b54u && r[17] == 2u && g_log.find("gate ") == std::string::npos) {
        char b[64];
        std::snprintf(b, sizeof b, "gate v0 %04x s2 %08x", r[2] & 0xffffu, r[18]);
        note(b);
    }
    if (at == 0x80085c28u && r[17] == 2u && g_log.find("mask sh") == std::string::npos) {
        char b[64];
        std::snprintf(b, sizeof b, "mask sh ptr %08x s3 %04x", r[2], r[19] & 0xffffu);
        note(b);
    }
    if (at == 0x800955bcu) {
        if (g_log.find("h955 ") == std::string::npos) {
            char b[64];
            std::snprintf(b, sizeof b, "h955 v0 %04x v1 %08x", r[2] & 0xffffu, r[3]);
            note(b);
        } else if (g_slots_logged && g_log.find("h955 legal") == std::string::npos) {
            char b[64];
            std::snprintf(b, sizeof b, "h955 legal v0 %04x v1 %08x", r[2] & 0xffffu, r[3]);
            note(b);
        }
    }
    if (at == 0x80082090u) {
        uint32_t bits = r[2] & 7u;
        if (g_log.find("intr ") == std::string::npos) {
            char b[64];
            std::snprintf(b, sizeof b, "intr %u index %u", bits, g_cd_index);
            note(b);
        } else if (g_slots_logged && g_log.find("intr legal") == std::string::npos) {
            char b[64];
            std::snprintf(b, sizeof b, "intr legal %u index %u", bits, g_cd_index);
            note(b);
        }
    }
    if (at == 0x800844f8u && g_log.find("cd001 ok") == std::string::npos) note("cd001 ok");
    if (at == 0x80095eecu && !g_wait_95_returned) {
        g_wait_95_returned = true;
        note("wait 0x80095cf8 returned");
    }
    if (at == 0x80095d08u && !g_wait_95_returned) {
        g_wait_95_returned = true;
        note("wait 0x80095cf8 returned");
    }
    if (at == 0x80095cf8u) {
        g_read_wait++;
        if (g_read_wait > 100000u) {
            last_wait = at;
            std::snprintf(stop_reason, sizeof stop_reason, "wait 0x80095cf8 did not return");
            stopped = true;
            return true;
        }
    }
    if (at == 0x800840d8u && !g_serving_cd && g_cd_data_ready) {
        uint32_t left = read32(0x800b62ecu);
        if (left > 0 && left < 0x1000u) {
            uint32_t saved_r[32];
            std::memcpy(saved_r, r, sizeof saved_r);
            uint32_t saved_pc = pc;
            int saved_slot = slot;
            HeldLoad held = hold_load(*this);
            g_serving_cd = true;
            write8(0x800e1c60u, 0x02);
            slot = 0;
            r[4] = 1;
            r[5] = 0x800e1c60u;
            r[31] = k_sentinel;
            cover(0x80083840u);
            pc = 0x80083840u;
            if (g_log.find("cd cb") == std::string::npos) {
                char b[80];
                std::snprintf(b, sizeof b, "cd cb left %u mode %08x", left, read32(0x800b62e8u));
                note(b);
            }
            host_dispatch(*this);
            if (read32(0x800b62ecu) == 0) {
                // Pause complete clears the busy flag. A set flag makes CdReadSync stall.
                write32(0x800b62fcu, 0);
                g_cd_data_ready = false;
                write32(0x800b62f0u, read32(0x800b7528u));
                if (g_log.find("pvd buf") == std::string::npos) {
                    uint32_t buf = read32(0x800b62dcu);
                    char b[80];
                    std::snprintf(b, sizeof b, "pvd buf %08x %02x %02x %02x %02x %02x %02x", buf,
                                  read8(buf), read8(buf + 1), read8(buf + 2), read8(buf + 3),
                                  read8(buf + 4), read8(buf + 5));
                    note(b);
                }
            }
            std::memcpy(r, saved_r, sizeof saved_r);
            pc = saved_pc;
            slot = saved_slot;
            slot_gen++;
            restore_load(*this, held);
            g_serving_cd = false;
            if (stopped) return true;
        }
    }
    if (at == 0x80082ef4u && !g_cd_wait_done) {
        g_cd_wait_done = true;
        char b[64];
        std::snprintf(b, sizeof b, "wait 0x80082e7c returned sync %u after cmd 0x%02x",
                      g_ram[0xb628c], g_cd_last);
        note(b);
    }
    if (at == 0x8008549cu && (r[4] & 0x80000000u)) {
        uint32_t n = read32(0x800b7528u) + 1u;
        write32(0x800b7528u, n);
        vblanks = n;
        if (g_cdda) g_vsync_credit += k_ntsc_frame_cycles;
        if ((vblanks % 60u) == 0) check_names(*this);
        maybe_stop_screen(*this);
        if (vblanks >= 1900u) g_tail_done = true;
        if (!stopped && std::getenv("AM3D_CDTRACE") != nullptr && vblanks > 1900u) {
            std::snprintf(stop_reason, sizeof stop_reason, "cd trace stop vblank %u", vblanks);
            stopped = true;
            return true;
        }
        if (!stopped && std::getenv("AM3D_CONTINUE") != nullptr && vblanks > 4500u &&
            g_log.find("mask hit") == std::string::npos) {
            std::snprintf(stop_reason, sizeof stop_reason, "intro mask missed at vblank %u", vblanks);
            stopped = true;
            return true;
        }
        if (!stopped && vblanks > 8000u && screen[0] == 0 &&
            std::getenv("AM3D_CONTINUE") == nullptr) {
            if (!g_cd_wait_done && g_ram[0xb628c] == 0) {
                last_wait = 0x80082e7cu;
                std::snprintf(stop_reason, sizeof stop_reason, "wait 0x80082e7c CD sync did not return");
            } else {
                if (last_wait == 0) last_wait = at;
                std::snprintf(stop_reason, sizeof stop_reason, "wait 0x%08x did not return", last_wait);
            }
            stopped = true;
            return true;
        }
        if (stopped) return true;
    }
    if ((insns & 0xffffu) == 0 && (g_i_mask & 1u)) pulse_vblank(false);
    return stopped;
}

void Host::end_nop() {
    if (delay_annulled()) return;
    commit_pend(*this, -1);
}

void Host::end_normal(int rd, uint32_t val) {
    if (delay_annulled()) return;
    commit_pend(*this, rd);
    if (rd > 0) r[rd] = val;
    r[0] = 0;
}

void Host::end_load(int rt, uint32_t val) {
    if (delay_annulled()) return;
    commit_pend(*this, rt);
    if (rt > 0) {
        // The next instruction must see this value. memcpy's lwl reads the
        // register written by the lwr in front of it. A pending write that
        // stays out of the register file drops that half of the word.
        r[rt] = val;
        pend = rt;
        pval = val;
    }
}

void Host::arm_b(bool take, uint32_t target, uint32_t fall, bool link, uint32_t link_pc) {
    stage1_branch(pc, take);
    uint32_t word = ram32(pc);
    uint32_t op = word >> 26;
    uint32_t regimm = (word >> 16) & 31u;
    bool likely = op == 0x14u || op == 0x15u || op == 0x16u || op == 0x17u ||
                  (op == 0x01u && (regimm == 0x10u || regimm == 0x11u || regimm == 0x12u ||
                                   regimm == 0x13u));
    if (link) end_normal(31, link_pc);
    else end_nop();
    if (likely && !take) g_annul_delay = 1;
    slot = 1;
    slot_pc = take ? target : fall;
    slot_gen++;
    suppress_irq = true;
}

void Host::arm_jal(uint32_t target, uint32_t link) {
    cover(target);
    end_normal(31, link);
    slot = 2;
    slot_pc = target;
    slot_cont = link;
    slot_gen++;
    suppress_irq = true;
}

void Host::arm_jalr(int rd, uint32_t dest, uint32_t link) {
    cover(dest);
    end_normal(rd, link);
    if (dest == 0 && g_log.find("jalr 0") == std::string::npos) {
        char b[96];
        std::snprintf(b, sizeof b, "jalr 0 at %08x ra %08x sp %08x", pc, r[31], r[29]);
        note(b);
    }
    slot = 2;
    slot_pc = dest;
    slot_cont = link;
    slot_gen++;
    suppress_irq = true;
}

void Host::arm_jr(uint32_t dest) {
    end_nop();
    slot = 3;
    slot_pc = dest;
    slot_gen++;
    suppress_irq = true;
}

int Host::consume(uint32_t my_ra) {
    if (!slot) {
        suppress_irq = false;
        return 0;
    }
    int k = slot;
    uint32_t t = slot_pc;
    uint32_t cont = slot_cont;
    slot = 0;
    suppress_irq = false;
    if (k == 1 && t <= pc) {
        if (hot_pc == t) hot_n++;
        else {
            hot_pc = t;
            hot_n = 1;
        }
        bool vsync = t >= 0x8008549cu && t < 0x80085780u;
        uint32_t trip = vsync ? 64u : 2000000u;
        if (hot_n == trip) {
            last_wait = t;
            hot_n = 0;
            force_pulses++;
            if (vsync) {
                force_pulses = 0;
                if (g_cdda) g_vsync_credit += k_ntsc_frame_cycles;
            }
            pulse_vblank(vsync);
            if (force_pulses > 30 && !clean) {
                std::snprintf(stop_reason, sizeof stop_reason, "wait 0x%08x did not return", t);
                stopped = true;
                g_fn_returned = true;
                return 1;
            }
        }
    }
    if (k == 1) {
        pc = t;
        if (stopped) g_fn_returned = true;
        return stopped ? 1 : 2;
    }
    if (k == 2) {
        if (cd_watch_target(t)) {
            uint32_t site = pc - 4u;
            g_stage1_out << std::hex << "cdcall " << t << " site " << site << " a0 " << r[4]
                         << " a1 " << r[5] << " a2 " << r[6] << " a3 " << r[7];
            if (t == 0x80081fccu) {
                g_stage1_out << " b0 " << (ram32(r[4]) & 0xffu) << " b1 " << (ram32(r[4] + 1) & 0xffu)
                             << " b2 " << (ram32(r[4] + 2) & 0xffu);
            }
            g_stage1_out << "\n";
            g_cd_watch.push_back(CdWatch{t, cont, site, r[4], r[5]});
        }
        stage1_call(pc, t, vblanks);
        stage1_enter(t, r, vblanks);
        uint32_t caller = stage1_of(pc);
        bool watch = caller && g_stage1_set.count(caller) && g_stage1_entered.count(caller) &&
                     !g_stage1_left.count(caller) && !g_stage1_set.count(t);
        if (watch) {
            LibFrame frame;
            frame.fn = caller;
            frame.target = t;
            frame.arg[0] = r[4];
            frame.arg[1] = r[5];
            frame.arg[2] = r[6];
            frame.arg[3] = r[7];
            frame.active = 1;
            g_lib_stack.push_back(std::move(frame));
        }
        pc = t;
        host_dispatch(*this);
        if (watch && !g_lib_stack.empty()) {
            LibFrame frame = std::move(g_lib_stack.back());
            g_lib_stack.pop_back();
            g_stage1_out << std::hex << "libret " << frame.fn << " " << frame.target << " a0 "
                         << frame.arg[0] << " a1 " << frame.arg[1] << " a2 " << frame.arg[2]
                         << " a3 " << frame.arg[3] << " v0 " << r[2] << "\n";
            for (const LibOut& out : frame.outs) {
                // Other callees' captured writes have no declared output ABI yet.
                const char* kind = frame.target == 0x8008ef2cu ? "out " : "write ";
                g_stage1_out << std::hex << kind << frame.fn << " " << frame.target << " "
                             << out.addr << " " << std::dec << out.total << " ";
                for (uint8_t byte : out.bytes)
                    g_stage1_out << std::hex << std::setw(2) << std::setfill('0') << (unsigned)byte;
                if (out.total > static_cast<int>(out.bytes.size()))
                    g_stage1_out << " trunc";
                g_stage1_out << "\n";
            }
        }
        if (stopped || unwind) {
            g_fn_returned = true;
            return 1;
        }
        pc = cont;
        return 2;
    }
    // The delay slot has already stored. v0 includes that slot.
    if (!g_cd_watch.empty() && g_cd_watch.back().link == t) {
        CdWatch watch = g_cd_watch.back();
        g_cd_watch.pop_back();
        g_stage1_out << std::hex << "cdret " << watch.target << " site " << watch.site << " v0 "
                     << r[2];
        if (watch.target == 0x80081e44u && watch.a1 > 0 && watch.a1 <= 4u) {
            for (uint32_t i = 0; i < watch.a1; i++)
                g_stage1_out << " w" << std::dec << i << " " << std::hex << ram32(watch.a0 + i * 4u);
        }
        g_stage1_out << "\n";
    }
    stage1_leave(pc, r[2], vblanks);
    // Directory walk at 0x8005c3d8 returns through a zeroed slot. Use the entry ra.
    if (t == 0 && my_ra >= 0x80010000u && my_ra < 0x800c5800u) t = my_ra;
    if (t == my_ra || t == k_sentinel) {
        g_fn_returned = true;
        return 1;
    }
    // Re-entering a return address runs that function's epilogue again and
    // reloads whatever word now sits in the saved slot. Resume the live frame.
    int n = g_fn_depth < 256 ? g_fn_depth : 256;
    for (int i = 0; i + 1 < n; i++) {
        if (g_fn_stack[i].ra == t && t != g_fn_stack[i].pc) {
            g_fn_returned = true;
            return 1;
        }
    }
    pc = t;
    host_dispatch(*this);
    g_fn_returned = true;
    return 1;
}

void Host::stop_op(uint32_t at, uint32_t word) {
    if (stopped) return;
    std::snprintf(stop_reason, sizeof stop_reason, "stop 0x%08x word 0x%08x vblank %u", at, word, vblanks);
    last_wait = at;
    stopped = true;
}

void Host::mtc0(int rd, uint32_t val) {
    if (rd >= 0 && rd < 16) cop0[rd] = val;
    end_nop();
}

void Host::rfe() {
    uint32_t s = cop0[12];
    cop0[12] = (s & ~0xfu) | ((s >> 2) & 0xfu);
    end_nop();
}

void Host::do_syscall() {
    if (r[4] == 1) cop0[12] &= ~1u;
    else if (r[4] == 2) cop0[12] |= 1u;
    end_nop();
}

void Host::gte_cmd(uint32_t) {
    gte_c[31] &= ~0x80000000u;
    end_nop();
}

void Host::mul_s(uint32_t a, uint32_t b) {
    int64_t v = static_cast<int64_t>(static_cast<int32_t>(a)) * static_cast<int64_t>(static_cast<int32_t>(b));
    lo = static_cast<uint32_t>(v);
    hi = static_cast<uint32_t>(static_cast<uint64_t>(v) >> 32);
}

void Host::mul_u(uint32_t a, uint32_t b) {
    uint64_t v = static_cast<uint64_t>(a) * static_cast<uint64_t>(b);
    lo = static_cast<uint32_t>(v);
    hi = static_cast<uint32_t>(v >> 32);
}

void Host::div_s(uint32_t a, uint32_t b) {
    if (b == 0) {
        lo = 0xffffffffu;
        hi = a;
        return;
    }
    lo = static_cast<uint32_t>(static_cast<int32_t>(a) / static_cast<int32_t>(b));
    hi = static_cast<uint32_t>(static_cast<int32_t>(a) % static_cast<int32_t>(b));
}

void Host::div_u(uint32_t a, uint32_t b) {
    if (b == 0) {
        lo = 0xffffffffu;
        hi = a;
        return;
    }
    lo = a / b;
    hi = a % b;
}

uint32_t Host::read8(uint32_t addr) {
    uint8_t* p = byte_ptr(addr);
    if (!p) return hw_read(phys_of(addr)) & 0xffu;
    uint32_t val = *p;
    stage1_mem(pc, 'L', 8, addr, val);
    return val;
}

uint32_t Host::read8s(uint32_t addr) {
    return static_cast<uint32_t>(static_cast<int32_t>(static_cast<int8_t>(read8(addr))));
}

uint32_t Host::read16(uint32_t addr) {
    uint8_t* p = byte_ptr(addr);
    if (!p) return hw_read(phys_of(addr)) & 0xffffu;
    uint16_t v = 0;
    std::memcpy(&v, p, 2);
    stage1_mem(pc, 'L', 16, addr, v);
    return v;
}

uint32_t Host::read16s(uint32_t addr) {
    return static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(read16(addr))));
}

uint32_t Host::read32(uint32_t addr) {
    uint32_t phys = phys_of(addr);
    if (phys >= 0x1f801000u && phys < 0x1f804000u) return hw_read(phys);
    uint8_t* p = byte_ptr(addr & ~3u);
    if (!p) return 0;
    uint32_t v = 0;
    std::memcpy(&v, p, 4);
    stage1_mem(pc, 'L', 32, addr, v);
    return v;
}

void Host::write8(uint32_t addr, uint32_t val) {
    if (delay_annulled()) return;
    uint32_t phys = phys_of(addr);
    // The pad library writes the controller data port with a byte store.
    // A halfword store already reaches hw_write. A byte store did not,
    // so the command never queued a reply and the status byte stayed 0xff.
    if ((phys >= 0x1f801800u && phys <= 0x1f801803u) || phys == 0x1f801040u) {
        hw_write(*this, phys, val & 0xffu);
        return;
    }
    uint8_t* p = byte_ptr(addr);
    if (!p) return;
    *p = static_cast<uint8_t>(val);
    stage1_mem(pc, 'S', 8, addr, val & 0xffu);
    uint8_t byte = static_cast<uint8_t>(val);
    lib_note(pc, addr, &byte, 1);
    note_padbyte(*this, addr, 1, val);
    watch_ra(*this, addr, 1, "b");
}

void Host::write16(uint32_t addr, uint32_t val) {
    if (delay_annulled()) return;
    if ((addr & ~1u) == 0x800e196cu || (addr & ~1u) == 0x800e196eu) {
        static int n = 0;
        if (n < 4) {
            n++;
            char b[64];
            std::snprintf(b, sizeof b, "rcnt2 h %d pc %08x val %04x", n, pc, val & 0xffffu);
            note(b);
        }
    }
    uint32_t phys = phys_of(addr);
    if (phys >= 0x1f801000u && phys < 0x1f804000u) {
        hw_write(*this, phys, val & 0xffffu);
        return;
    }
    uint8_t* p = byte_ptr(addr);
    if (!p) return;
    uint16_t v = static_cast<uint16_t>(val);
    std::memcpy(p, &v, 2);
    stage1_mem(pc, 'S', 16, addr, val & 0xffffu);
    uint16_t half = static_cast<uint16_t>(val);
    lib_note(pc, addr, &half, 2);
    watch_ra(*this, addr, 2, "h");
}

void Host::write32(uint32_t addr, uint32_t val) {
    if (delay_annulled()) return;
    if ((addr & ~3u) == 0x800e196cu) {
        static int n = 0;
        if (n < 8) {
            n++;
            char b[64];
            std::snprintf(b, sizeof b, "rcnt2 wr %d pc %08x val %08x", n, pc, val);
            note(b);
        }
    }
    if ((addr & ~3u) == 0x800e152cu || (addr & ~3u) == 0x800dea0cu ||
        (addr & ~3u) == 0x800d845cu) {
        static int n = 0;
        uint32_t old = read32(addr);
        if (n < 24 && old != val) {
            n++;
            char b[120];
            std::snprintf(b, sizeof b, "gate %d addr %08x pc %08x val %08x old %08x ra %08x", n,
                          addr & ~3u, pc, val, old, r[31]);
            note(b);
        }
    }
    if ((addr & ~3u) == 0x800e152cu && tail_log()) {
        uint32_t old = read32(addr);
        if (old != val) {
            char b[96];
            std::snprintf(b, sizeof b, "flag %08x -> %08x pc %08x ra %08x vb %u", old, val, pc,
                          r[31], vblanks);
            note(b);
        }
    }
    if ((addr & ~3u) == 0x800e3678u || (addr & ~3u) == 0x800e3708u ||
        (addr & ~3u) == 0x800bcdd8u || (addr & ~3u) == 0x800bcdf8u) {
        static int n = 0;
        uint32_t old = read32(addr);
        if (n < 40 && old != val) {
            n++;
            char b[120];
            std::snprintf(b, sizeof b, "watch %d addr %08x pc %08x val %08x old %08x ra %08x", n,
                          addr & ~3u, pc, val, old, r[31]);
            note(b);
        }
    }
    if ((addr & ~3u) == 0x800e3778u || (addr & ~3u) == 0x800e377cu ||
        (addr & ~3u) == 0x800e3780u || (addr & ~3u) == 0x800e3784u) {
        static int n = 0;
        uint32_t old = read32(addr);
        if (n < 16 && old != val) {
            n++;
            char b[120];
            std::snprintf(b, sizeof b, "card flag %d addr %08x pc %08x val %08x old %08x ra %08x", n,
                          addr & ~3u, pc, val, old, r[31]);
            note(b);
        }
    }
    if ((addr & ~3u) == 0x800e1980u) {
        static int n = 0;
        uint32_t old = read32(addr);
        if (n < 4 && old != val) {
            n++;
            char b[96];
            std::snprintf(b, sizeof b, "cnt3 %d pc %08x val %08x old %08x ra %08x", n, pc, val, old,
                          r[31]);
            note(b);
        }
    }
    if ((addr & ~3u) == 0x800e197cu) {
        static int n = 0;
        if (n < 8) {
            n++;
            char b[96];
            std::snprintf(b, sizeof b, "rcnt3 wr %d pc %08x val %08x old %08x ra %08x", n, pc, val,
                          read32(addr), r[31]);
            note(b);
        }
    }
    if (addr >= 0x80139f6cu && addr < 0x80139f78u) {
        static int n = 0;
        if (n < 12) {
            n++;
            char b[96];
            std::snprintf(b, sizeof b, "actor st %d pc %08x addr %08x val %08x old %08x ra %08x", n,
                          pc, addr, val, read32(addr), r[31]);
            note(b);
        }
    }
    if ((addr & ~3u) == 0x800e152cu && (val & 0x40u) != 0 && (read32(addr) & 0x40u) == 0 &&
        g_log.find("bit6 set") == std::string::npos) {
        char b[72];
        std::snprintf(b, sizeof b, "bit6 set pc %08x val %08x old %08x ra %08x", pc, val,
                      read32(addr), r[31]);
        note(b);
    }
    if ((addr & ~3u) == 0x800e152cu && (val & 8u) != 0 && (read32(addr) & 8u) == 0 &&
        g_log.find("bit3 set") == std::string::npos) {
        char b[64];
        std::snprintf(b, sizeof b, "bit3 set pc %08x val %08x old %08x", pc, val, read32(addr));
        note(b);
    }
    if ((addr & ~3u) == 0x800e152cu && vblanks >= 1224u && vblanks < 1240u) {
        static int n = 0;
        if (n < 8) {
            n++;
            char b[72];
            std::snprintf(b, sizeof b, "flags wr %d pc %08x val %08x vblank %u", n, pc, val, vblanks);
            note(b);
        }
    }
    if ((addr & ~3u) == 0x800e152cu && g_log.find("fs wr 12") == std::string::npos) {
        int n = 0;
        for (int i = 1; i <= 12; i++) {
            char key[16];
            std::snprintf(key, sizeof key, "fs wr %d ", i);
            if (g_log.find(key) != std::string::npos) n = i;
        }
        char b[64];
        std::snprintf(b, sizeof b, "fs wr %d pc %08x val %08x", n + 1, pc, val);
        note(b);
    }
    if ((addr & ~3u) == 0x800e152cu && (val & 4u) != 0 && g_log.find("bit2 set") == std::string::npos) {
        char s[64];
        std::snprintf(s, sizeof s, "bit2 set pc %08x val %08x", pc, val);
        note(s);
    }
    uint32_t phys = phys_of(addr);
    if (phys >= 0x1f801000u && phys < 0x1f804000u) {
        hw_write(*this, phys, val);
        return;
    }
    uint8_t* p = byte_ptr(addr & ~3u);
    if (!p) return;
    std::memcpy(p, &val, 4);
    stage1_mem(pc, 'S', 32, addr & ~3u, val);
    lib_note(pc, addr & ~3u, &val, 4);
    note_padbyte(*this, addr & ~3u, 4, val);
    watch_ra(*this, addr & ~3u, 4, "w");
    if ((addr & ~3u) == 0x800e1780u) {
        static int n = 0;
        if (n < 6) {
            n++;
            char b[80];
            std::snprintf(b, sizeof b, "e1780 %d pc %08x val %08x", n, pc, val);
            note(b);
        }
    }
}

uint32_t Host::lwl(uint32_t cur, uint32_t addr) {
    uint32_t aligned = read32(addr);
    uint32_t offset = addr & 3u;
    uint32_t mask = 0x00ffffffu >> (offset * 8);
    return (cur & mask) | (aligned << (24 - offset * 8));
}

uint32_t Host::lwr(uint32_t cur, uint32_t addr) {
    uint32_t aligned = read32(addr);
    uint32_t offset = addr & 3u;
    uint32_t mask = 0xffffff00u << ((3 - offset) * 8);
    return (cur & mask) | (aligned >> (offset * 8));
}

void Host::swl(uint32_t cur, uint32_t addr) {
    if (delay_annulled()) return;
    uint32_t aligned_addr = addr & ~3u;
    uint32_t offset = addr & 3u;
    uint32_t word = read32(aligned_addr);
    uint32_t mask = 0xffffff00u << (offset * 8);
    uint32_t merged = (word & mask) | (cur >> (24 - offset * 8));
    write32(aligned_addr, merged);
}

void Host::swr(uint32_t cur, uint32_t addr) {
    if (delay_annulled()) return;
    uint32_t aligned_addr = addr & ~3u;
    uint32_t offset = addr & 3u;
    uint32_t word = read32(aligned_addr);
    uint32_t mask = offset == 0 ? 0u : (0xffffffffu >> ((4u - offset) * 8u));
    uint32_t merged = (word & mask) | (cur << (offset * 8));
    write32(aligned_addr, merged);
}

// Track that owns this absolute LBA. The 150 frames before INDEX 01 are that
// track's pregap (index 0). g_toc[0] is the lead-out.
int cdda_track(uint32_t pos, uint32_t* index1_out) {
    int track = 1;
    uint32_t index1 = g_toc.size() > 1 ? g_toc[1] : 0;
    for (size_t i = 1; i < g_toc.size(); i++) {
        uint32_t pre = g_toc[i] >= 150u ? g_toc[i] - 150u : 0u;
        if (pos >= pre) {
            track = static_cast<int>(i);
            index1 = g_toc[i];
        }
    }
    if (index1_out) *index1_out = index1;
    return track;
}

uint32_t cdda_stop_at() {
    uint32_t lead = g_toc.empty() ? 0u : g_toc[0];
    // AutoPause (mode bit 1) ends the play at the next track. Without it the
    // drive plays through to the lead-out. Report (bit 2) is separate.
    if ((g_cd_mode & 0x02u) == 0) return lead;
    uint32_t index1 = 0;
    int track = cdda_track(g_cdda_base, &index1);
    size_t next = static_cast<size_t>(track) + 1u;
    if (next < g_toc.size()) return g_toc[next];
    return lead;
}

void cdda_service() {
    if (!g_cdda || g_in_irq || g_in_trap || g_cd_int != 0) return;
    uint32_t elapsed = g_emu_cycle - g_cdda_from;
    uint32_t sectors = elapsed / 451584u;
    uint32_t pos = g_cdda_base + sectors;
    g_cd_lba = pos;
    uint32_t stop = cdda_stop_at();
    if (stop != 0 && pos >= stop) {
        g_cdda = false;
        g_cd_resp = {0x02};
        char b[72];
        std::snprintf(b, sizeof b, "cdda end lba %u stop %u mode %02x", pos, stop, g_cd_mode);
        note(b);
        cd_irq(4);
        return;
    }
    if ((g_cd_mode & 0x04u) == 0 || sectors < g_cdda_next_report) return;
    g_cdda_next_report = sectors + 10u;
    uint32_t index1 = 0;
    int track = cdda_track(pos, &index1);
    int index = pos >= index1 ? 1 : 0;
    uint32_t rel = index ? pos - index1 : index1 - pos;
    uint8_t ff = to_bcd(static_cast<int>(rel % 75u));
    // psx-spx puts the odd-track flag on the relative frame. This game's
    // sync callback reads bytes 3 and 4 as absolute minute and second
    // (CdPosToInt, then the TOC window). Relative time there is before
    // that window, so the callback pauses and queues the same track again.
    if (track & 1) ff = static_cast<uint8_t>(ff | 0x80u);
    uint8_t abs_mm = to_bcd(static_cast<int>(pos / 4500u));
    uint8_t abs_ss = to_bcd(static_cast<int>((pos / 75u) % 60u));
    g_cd_resp = {cd_stat(), to_bcd(track), static_cast<uint8_t>(index), abs_mm, abs_ss, ff,
                 abs_mm, abs_ss};
    static int n = 0;
    if (n < 4) {
        n++;
        char b[96];
        std::snprintf(b, sizeof b, "cdda report %d lba %u tr %d idx %d rel %u", n, pos, track, index,
                      rel);
        note(b);
    }
    cd_irq(1);
}

void feed_sector(Host& h) {
    if (!g_cd_due_on || g_in_irq || g_in_trap) return;
    if (g_cd_last != 0x06 && g_cd_last != 0x1bu) return;
    if (static_cast<int32_t>(g_emu_cycle - g_cd_due) < 0) return;
    uint32_t step = cd_sector_cycles();
    bool unread = g_sector_live && (g_cd_data.empty() || g_cd_pos < static_cast<int>(g_cd_data.size()));
    if (unread) {
        g_cd_lba++;
        read_sector(g_cd_lba);
        g_cd_data_ready = !g_cd_data.empty();
        g_overwrite_n++;
        if (g_overwrite_n <= 4) {
            char b[80];
            std::snprintf(b, sizeof b, "sector overwrite lba %u pos %d n %d", g_cd_lba, g_cd_pos,
                          g_overwrite_n);
            note(b);
        }
    }
    if (g_cd_int != 0) {
        if (pal_window()) {
            static int n = 0;
            if (n < 8) {
                n++;
                char b[80];
                std::snprintf(b, sizeof b, "int1 defer %d held %d lba %u", n, g_cd_int, g_cd_lba);
                note(b);
            }
        }
        g_cd_due += step;
        return;
    }
    if (g_cd_data.empty()) read_sector(g_cd_lba);
    g_cd_data_ready = !g_cd_data.empty();
    g_sector_live = true;
    g_cd_resp.clear();
    g_cd_resp.push_back(g_cd_reading ? 0x22 : 0x02);
    uint32_t dt = g_int1_n == 0 ? 0u : g_emu_cycle - g_int1_cycle;
    g_int1_cycle = g_emu_cycle;
    if (g_int1_n > 0) {
        if (dt < g_int1_dt_min) g_int1_dt_min = dt;
        if (dt > g_int1_dt_max) g_int1_dt_max = dt;
        if (dt == step) g_int1_exact++;
        else if (g_log.find("int1 off") == std::string::npos) {
            char b[80];
            std::snprintf(b, sizeof b, "int1 off n %d dt %u step %u", g_int1_n + 1, dt, step);
            note(b);
        }
    }
    g_int1_n++;
    if (g_int1_n == 1) {
        note("int1 clock insn-cycle 33868800/150=225792 double 33868800/75=451584 single");
    }
    if (g_int1_n <= 3 || g_int1_n == 500 || (g_int1_n % 100) == 0) {
        char b[140];
        std::snprintf(b, sizeof b, "int1 n %d dt %u step %u mode %02x lba %u", g_int1_n, dt, step,
                      g_cd_mode, g_cd_lba);
        note(b);
    }
    cd_irq(1);
    bool sync = h.pc == 0x80082d04u || h.pc == 0x80082e74u || h.pc == 0x80082628u ||
                h.pc == 0x800828a8u;
    if (!sync) g_cd_cont = true;
    g_cd_due += step;
}

#ifdef AM3D_HYBRID_SDL
static void present_legal_vblank(uint32_t vblank) {
    if (g_sdl_closed) return;
    if (g_sdl_presented && !hybrid_sdl_events(false)) {
        g_sdl_closed = true;
        return;
    }
    // GP1(08h) selects the horizontal pixel clock. Keep the legacy
    // g_disp_w used by the gate separate from this presentation width.
    constexpr int dot_divisors[] = {10, 8, 5, 4};
    const int divisor = (g_display_mode & 0x40u) ? 7 : dot_divisors[g_display_mode & 3u];
    const int width = g_display_dots / divisor;
    if (!g_slots_logged || !g_display_enabled || (g_display_mode & 0x10u) || g_img_on ||
        width <= 0 || g_disp_h <= 0 || g_disp_x + width > 1024 || g_disp_y + g_disp_h > 512 ||
        g_disp_x != g_img_x || g_disp_y != g_img_y || width != g_img_w || g_disp_h != g_img_h)
        return;
    if (!hybrid_sdl_present(g_vram, g_disp_x, g_disp_y, width, g_disp_h)) {
        g_sdl_closed = true;
        return;
    }
    if (!g_sdl_presented) {
        g_sdl_presented = true;
        std::ofstream log("build/window-legal.txt");
        log << "vblank " << vblank << " origin " << g_disp_x << "," << g_disp_y
            << " size " << width << "x" << g_disp_h << " scale 2\n";
    }
}
#endif

void Host::pulse_vblank(bool from_vsync) {
    if (unwind || g_in_irq || g_in_trap) return;
    vblanks++;
#ifdef AM3D_HYBRID_SDL
    present_legal_vblank(vblanks);
#endif
    g_i_stat |= 1u;
    // The vblank callback at 0x80085eb4 is the store of this counter.
    write32(0x800b7528u, read32(0x800b7528u) + 1u);
    if (from_vsync) {
        uint32_t p = read32(0x800b63f4);
        if (vblanks < 4) {
            std::fprintf(stderr, "vsync ptr %08x val %08x a1 %08x\n", p, p ? read32(p) : 0, r[5]);
        }
        uint32_t pp = phys_of(p);
        if (pp + 4 <= k_ram && pp >= 0x10000u) {
            uint32_t n = read32(p) + 1u;
            write32(p, n);
        }
    }
    bool ie = (cop0[12] & 1u) != 0;
    uint32_t im = (cop0[12] >> 8) & 0xffu;
    if (!ie || ((g_i_stat & g_i_mask & im) == 0) || unwind) {
        if (g_slots_logged && g_log.find("irq skip") == std::string::npos) {
            char b[96];
            std::snprintf(b, sizeof b, "irq skip ie %u stat %08x mask %08x im %02x", ie ? 1u : 0u,
                          g_i_stat, g_i_mask, im);
            note(b);
        }
        if ((vblanks % 30u) == 0) check_names(*this);
        maybe_stop_screen(*this);
        return;
    }
    g_in_irq = true;
    HeldLoad held = hold_load(*this);
    uint32_t saved_r[32];
    std::memcpy(saved_r, r, sizeof saved_r);
    uint32_t saved_hi = hi;
    uint32_t saved_lo = lo;
    uint32_t saved_pc = pc;
    cop0[14] = saved_pc;
    cop0[13] = 0x400;
    uint32_t st = cop0[12];
    cop0[12] = (st & ~0x3fu) | ((st << 2) & 0x3fu);
    for (int pri = 0; pri < 4 && !stopped && !unwind; pri++) {
        uint32_t node = g_int_rp[pri];
        for (int guard = 0; node && guard < 8 && !stopped && !unwind; guard++) {
            uint32_t func = read32(node + 4);
            uint32_t next = read32(node);
            if (func < 0x80010000u || func >= 0x800c5800u) {
                node = next;
                continue;
            }
            if (g_slots_logged && g_log.find("irq func") == std::string::npos) {
                char b[64];
                std::snprintf(b, sizeof b, "irq func %08x", func);
                note(b);
            }
            r[4] = node;
            r[31] = k_sentinel;
            cover(func);
            pc = func;
            host_dispatch(*this);
            node = next;
        }
    }
    deliver_events(*this, 0xF2000001u, 2u);
    deliver_events(*this, 0xF2000002u, 2u);
    if (!from_vsync) {
        uint32_t vb = read32(0x800B6464u);
        if (vb >= 0x80010000u && vb < 0x800c5800u) {
            if (g_log.find("vb irq") == std::string::npos) {
                char b[48];
                std::snprintf(b, sizeof b, "vb irq %08x", vb);
                note(b);
            }
            call_guest(*this, vb, true);
        }
    }
    if (g_log.find("rcnt2 none") == std::string::npos) {
        bool any = false;
        for (const Event& e : g_events) {
            if (e.enabled && e.cls == 0xF2000003u) any = true;
        }
        if (!any && vblanks > 1000u) note("rcnt2 none");
    }
    rfe();
    std::memcpy(r, saved_r, sizeof saved_r);
    hi = saved_hi;
    lo = saved_lo;
    pc = saved_pc;
    restore_load(*this, held);
    unwind = false;
    g_in_irq = false;
    if ((vblanks % 30u) == 0) check_names(*this);
    maybe_stop_screen(*this);
}

void Host::bios(char table) {
    uint32_t n = r[9];
    uint32_t a0 = r[4];
    uint32_t a1 = r[5];
    uint32_t a2 = r[6];
    auto ret = [&](uint32_t v) { end_normal(2, v); };
    if (table == 'A' && n == 0x44) {
        ret(0);
        return;
    }
    if (table == 'A' && n == 0x49) {
        write32(0x1f801810, a0);
        ret(0);
        return;
    }
    if (table == 'A' && (n == 0x70 || n == 0x72)) {
        ret(0);
        return;
    }
    if (table == 'A' && (n == 0xab || n == 0xac)) {
        card_begin(n == 0xab ? 0x08 : 0x02, a0);
        ret(0);
        return;
    }
    if (table == 'B' && n == 0x07) {
        deliver_events(*this, a0, a1);
        ret(1);
        return;
    }
    if (table == 'B' && n == 0x08) {
        Event e;
        e.cls = a0;
        e.spec = a1;
        e.mode = a2;
        e.func = r[7];
        g_events.push_back(e);
        uint32_t id = static_cast<uint32_t>(g_events.size() - 1);
        if (id <= 24u) {
            char b[96];
            std::snprintf(b, sizeof b, "open event %u cls %08x spec %08x mode %08x func %08x", id,
                          a0, a1, a2, r[7]);
            note(b);
        }
        ret(id);
        return;
    }
    if (table == 'B' && (n == 0x09 || n == 0x0c || n == 0x0d)) {
        if (a0 < g_events.size()) g_events[a0].enabled = n == 0x0c;
        if (a0 <= 24u) {
            char b[64];
            std::snprintf(b, sizeof b, "event %02x id %u", n, a0);
            note(b);
        }
        ret(1);
        return;
    }
    if (table == 'B' && (n == 0x0a || n == 0x0b)) {
        static int waits = 0;
        if (waits < 12) {
            waits++;
            char b[64];
            std::snprintf(b, sizeof b, "event %02x id %u n %d", n, a0, waits);
            note(b);
        }
        ret(1);
        return;
    }
    if (table == 'B' && (n == 0x12 || n == 0x13 || n == 0x14 || n == 0x15 || n == 0x5b)) {
        ret(0);
        return;
    }
    if (table == 'B' && n == 0x17) {
        if (g_in_trap) {
            ret(0);
            return;
        }
        rfe();
        unwind = true;
        ret(0);
        return;
    }
    if (table == 'B' && n == 0x18) {
        ret(0);
        return;
    }
    if (table == 'B' && n == 0x19) {
        g_hook_buf = a0;
        if (g_log.find("hook ") == std::string::npos) {
            char b[48];
            std::snprintf(b, sizeof b, "hook %08x", a0);
            note(b);
        }
        ret(0);
        return;
    }
    if (table == 'B' && n == 0x32) {
        std::string name = guest_string(a0);
        note_name(name);
        auto data = load_disc_file(name);
        if (data.empty() && !name.empty()) {
            char b[160];
            std::snprintf(b, sizeof b, "open miss %s", name.c_str());
            note(b);
            ret(0xffffffffu);
            return;
        }
        File f;
        f.name = name;
        f.data = std::move(data);
        g_files.push_back(std::move(f));
        char b[160];
        std::snprintf(b, sizeof b, "open %s fd %zu", name.c_str(), g_files.size() - 1);
        note(b);
        ret(static_cast<uint32_t>(g_files.size() - 1));
        return;
    }
    if (table == 'B' && n == 0x33) {
        if (a0 < g_files.size()) {
            if (a2 == 0) g_files[a0].pos = a1;
            else if (a2 == 1) g_files[a0].pos += a1;
            else g_files[a0].pos = static_cast<uint32_t>(g_files[a0].data.size()) + a1;
            ret(g_files[a0].pos);
        } else ret(0xffffffffu);
        return;
    }
    if (table == 'B' && n == 0x34) {
        if (a0 == 0 || a0 >= g_files.size()) {
            ret(0);
            return;
        }
        File& f = g_files[a0];
        uint32_t left = f.pos < f.data.size() ? static_cast<uint32_t>(f.data.size() - f.pos) : 0;
        uint32_t nread = a2 < left ? a2 : left;
        uint32_t dst = phys_of(a1);
        if (dst + nread <= k_ram) std::memcpy(g_ram + dst, f.data.data() + f.pos, nread);
        if (g_ra_hot && dst < g_ra_slot + 4 && g_ra_slot < dst + nread && g_ra_hits < 4) {
            g_ra_hits++;
            char hb[120];
            std::snprintf(hb, sizeof hb, "ra hit %d who host-read dst %08x n %u", g_ra_hits, dst,
                          nread);
            note(hb);
        }
        f.pos += nread;
        note_name(f.name);
        ret(nread);
        return;
    }
    if (table == 'B' && n == 0x35) {
        if (a0 == 1) {
            uint32_t dst = phys_of(a1);
            uint32_t nwrite = a2 > 200 ? 200 : a2;
            std::string s;
            for (uint32_t i = 0; i < nwrite && dst + i < k_ram; i++) s.push_back(static_cast<char>(g_ram[dst + i]));
            note("write " + s);
        }
        ret(a2);
        return;
    }
    if (table == 'B' && n == 0x36) {
        ret(0);
        return;
    }
    if (table == 'B' && (n == 0x42 || n == 0x43 || n == 0x45)) {
        ret(0);
        return;
    }
    if (table == 'B' && (n == 0x4e || n == 0x4f)) {
        card_begin(n == 0x4e ? 0x04 : 0x02, a0);
        ret(1);
        return;
    }
    if (table == 'B' && n == 0x5c) {
        ret(static_cast<uint32_t>(g_card_status));
        return;
    }
    if (table == 'B' && (n == 0x4a || n == 0x4b || n == 0x4c || n == 0x50 || n == 0x56 || n == 0x57)) {
        ret(0);
        return;
    }
    if (table == 'C' && n == 0x02) {
        uint32_t pri = a0 & 3u;
        uint32_t prev = g_int_rp[pri];
        g_int_rp[pri] = a1;
        write32(a1, prev);
        end_normal(2, prev);
        char b[64];
        std::snprintf(b, sizeof b, "SysEnqIntRP pri %u struc 0x%08x", pri, a1);
        note(b);
        return;
    }
    if (table == 'C' && n == 0x03) {
        uint32_t pri = a0 & 3u;
        g_int_rp[pri] = 0;
        ret(0);
        return;
    }
    if (table == 'C' && n == 0x0a) {
        ret(0);
        return;
    }
    char b[80];
    std::snprintf(b, sizeof b, "bios %c(0x%02x) a0 0x%08x", table, n, a0);
    note(b);
    ret(0);
}

void Host::write_log() const {
    std::ofstream out("build/coverage-run.log");
    out << "G3 headless\n";
    out << "screen_note docs/research/re/first-screen-observation.md\n";
    out << g_log;
    out << "screen " << (screen[0] ? screen : "none") << "\n";
    out << "frame " << vblanks << "\n";
    out << "pad_polls " << g_pad_polls << "\n";
    out << "gpu_words " << gpu_words << "\n";
    out << "insns " << insns << "\n";
    out << "last_wait 0x" << std::hex << last_wait << std::dec << "\n";
    auto ram_word = [](uint32_t addr) {
        uint32_t p = addr - 0x80000000u;
        uint32_t w = 0;
        if (p + 4 <= k_ram) std::memcpy(&w, g_ram + p, 4);
        return w;
    };
    char actor[80];
    std::snprintf(actor, sizeof actor, "actor %08x %08x %08x\n", ram_word(0x80139f54u + 0x18u),
                  ram_word(0x80139f54u + 0x1cu), ram_word(0x80139f54u + 0x20u));
    char stream[200];
    std::snprintf(stream, sizeof stream,
                  "int1_n %d exact %d dt_min %u dt_max %u step %u overwrite %d depth_max %d reenter %d sp %08x %08x\n",
                  g_int1_n, g_int1_exact, g_int1_n > 1 ? g_int1_dt_min : 0u, g_int1_dt_max,
                  cd_sector_cycles(), g_overwrite_n, g_cd_depth_max, g_cd_reenter, g_cd_sp_lo,
                  g_cd_sp_hi);
    out << stream;
    out << actor;
    out << "stop " << stop_reason << "\n";
    out << "exit " << (clean ? "clean" : "stop") << "\n";
}
