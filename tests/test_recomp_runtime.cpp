// SPDX-License-Identifier: GPL-3.0-or-later
#include "runtime.hpp"
#include "runtime_internal.hpp"
#include "cd_track.hpp"

#include <fstream>

#include <cstring>
#include <thread>

namespace {

constexpr uint32_t translated_entry = 0x80010000;
constexpr uint32_t overridden_entry = 0x80010004;
constexpr uint32_t guest_address = 0x80000100;
constexpr uint32_t clear_otag_r_dma = 0x80087a80;
constexpr uint32_t startup_byte_compare = 0x8007fb1c;
constexpr uint32_t interrupt_callback = 0x800856fc;
constexpr uint32_t event_callback = 0x80010020;
constexpr uint32_t cd_sync_callback = 0x80010024;
constexpr uint32_t cd_ready_callback = 0x80010028;
constexpr uint32_t cd_data_callback = 0x8001002c;
constexpr uint32_t dma_dispatch = 0x80085fc8;
constexpr uint32_t vblank_dispatch = 0x80085eb4;
constexpr uint32_t two_player_handler = 0x8005ecb0;
constexpr uint32_t sprintf_guest = 0x80080c6c;

void read_guest_word(CPU *cpu) {
    cpu->r[2] = am3d_lw(cpu, guest_address);
}

void read_guest_halfword(CPU *cpu) {
    cpu->r[2] = am3d_lhu(cpu, guest_address + 2);
}

void record_interrupt_callback(CPU *cpu) {
    am3d_sw(cpu, guest_address + 4, cpu->r[4]);
    am3d_sw(cpu, guest_address + 8, cpu->r[5]);
}

void record_event_callback(CPU *cpu) {
    am3d_sw(cpu, guest_address + 12, 1);
    cpu->r[31] = 0;
}

void record_cd_completion(CPU *cpu) {
    am3d_sw(cpu, guest_address + 0x50, cpu->r[4]);
    am3d_sw(cpu, guest_address + 0x54, cpu->r[5]);
    cpu->r[18] = 0;
}

void record_cd_ready(CPU *cpu) {
    am3d_sw(cpu, guest_address + 0x58, cpu->r[4]);
    am3d_sw(cpu, guest_address + 0x5c, cpu->r[5]);
    cpu->r[18] = 0;
}

void copy_cd_payload(CPU *cpu) {
    constexpr uint32_t channel_slot = 0x800b7548;
    am3d_sw(cpu, channel_slot, 0);
    cpu->r[4] = 0x8000400c;
    cpu->r[5] = 512;
    am3d_dispatch(cpu, 0x800834dc);
}

void run_cd_dma(CPU *cpu) {
    constexpr uint32_t dma_interrupt = 0x1f8010f4;
    constexpr uint32_t channel_slot = 0x800b7548;
    constexpr uint32_t channel_flag = 1u << 27;
    am3d_sw(cpu, dma_interrupt, (am3d_lw(cpu, dma_interrupt) & 0x00ffffffu) | channel_flag);
    const uint32_t callback = am3d_lw(cpu, channel_slot);
    if (callback != 0) am3d_dispatch(cpu, callback);
}

void count_vblank(CPU *cpu) {
    constexpr uint32_t tick = 0x800b7528;
    am3d_sw(cpu, tick, am3d_lw(cpu, tick) + 1);
    cpu->r[18] = 0;
}

void write_two_player_mode(CPU *cpu) {
    am3d_sw(cpu, 0x8009f820, 4);
}

void leave_two_player_continue(CPU *) {}

void leave_two_player_card_probe(CPU *) {}

void leave_sprintf_operands(CPU *) {}

void store_two_player_event_six(CPU *cpu) {
    am3d_sw(cpu, 0x8009f860u, 6u);
}

// A stand-in for the blast FUN_8003d4f0: records its source and the
// weapon slot it would read, then clobbers ra as a real body may.
uint32_t blast_calls = 0;
uint32_t blast_source = 0;
uint32_t blast_weapon = 0;
void record_blast(CPU *cpu) {
    ++blast_calls;
    blast_source = cpu->r[4];
    blast_weapon = am3d_lhu(cpu, cpu->r[4] + 152);
    cpu->r[31] = 0;
}

am3d::recomp::CompiledFunction lookup(uint32_t address) {
    switch (address) {
    case 0x8003d4f0u:
        return record_blast;
    case translated_entry:
    case overridden_entry:
        return read_guest_word;
    case clear_otag_r_dma:
    case startup_byte_compare:
        return read_guest_halfword;
    case interrupt_callback:
        return record_interrupt_callback;
    case event_callback:
        return record_event_callback;
    case cd_sync_callback:
        return record_cd_completion;
    case cd_ready_callback:
        return record_cd_ready;
    case cd_data_callback:
        return copy_cd_payload;
    case dma_dispatch:
        return run_cd_dma;
    case vblank_dispatch:
        return count_vblank;
    case two_player_handler:
        return write_two_player_mode;
    case 0x8005e640u:
        return leave_two_player_continue;
    case 0x800656f4u:
        return leave_two_player_continue;
    case 0x80065728u:
        return leave_two_player_card_probe;
    case sprintf_guest:
        return leave_sprintf_operands;
    case 0x8001b870u:
        return store_two_player_event_six;
    default:
        return nullptr;
    }
}

bool native_clear_matches_dma(CPU *cpu) {
    constexpr uint32_t first = 0x80000200;
    constexpr uint32_t dma_madr = 0x1f8010e0;
    constexpr uint32_t dma_bcr = 0x1f8010e4;
    constexpr uint32_t dma_chcr = 0x1f8010e8;
    constexpr uint32_t dma_control = 0x1f8010f0;
    constexpr uint32_t count = 3;

    am3d_sw(cpu, dma_control, 0x08000000);
    am3d_sw(cpu, dma_madr, first + 8);
    am3d_sw(cpu, dma_bcr, count);
    am3d_sw(cpu, dma_chcr, 0x11000002);
    uint32_t expected[count];
    for (uint32_t index = 0; index < count; ++index) {
        expected[index] = am3d_lw(cpu, first + index * 4);
        am3d_sw(cpu, first + index * 4, 0);
    }
    am3d_sw(cpu, dma_control, 0);
    am3d_sw(cpu, dma_madr, 0);
    am3d_sw(cpu, dma_bcr, 0);
    am3d_sw(cpu, dma_chcr, 0);
    am3d_sw(cpu, first + 12, 0x11223344);

    cpu->r[4] = first | 0x20000000;
    cpu->r[5] = count;
    am3d_dispatch(cpu, clear_otag_r_dma);
    if (cpu->r[2] != count || expected[0] != 0x00ffffff) return false;
    for (uint32_t index = 0; index < count; ++index) {
        if (am3d_lw(cpu, first + index * 4) != expected[index]) return false;
    }
    if (am3d_lw(cpu, first + 12) != 0x11223344) return false;
    if (am3d_lw(cpu, dma_madr) || am3d_lw(cpu, dma_bcr) ||
        am3d_lw(cpu, dma_chcr) || am3d_lw(cpu, dma_control)) return false;

    cpu->r[4] = first + 1;
    am3d_dispatch(cpu, clear_otag_r_dma);
    return cpu->r[2] == 0x1234;
}

bool writes_guest_console(CPU *cpu) {
    constexpr uint32_t buffer = 0x80000301;
    constexpr char message[] = "console write probe\n";
    for (std::size_t i = 0; i < sizeof(message) - 1; ++i) {
        am3d_sb(cpu, buffer + static_cast<uint32_t>(i), message[i]);
    }
    cpu->r[4] = 1;
    cpu->r[5] = buffer;
    cpu->r[6] = sizeof(message) - 1;
    cpu->r[9] = 0x35;
    am3d_bios(cpu, 0xb0);
    if (cpu->r[2] != sizeof(message) - 1) return false;

    cpu->r[5] = 0x801fffff;
    cpu->r[6] = 2;
    cpu->r[9] = 0x03;
    am3d_bios(cpu, 0xa0);
    return cpu->r[2] == 0xffffffffu;
}

bool selects_retail_startup(CPU *cpu) {
    constexpr uint32_t queries[][3] = {
        {0x8007fa9c, 0x8007f9d8, 0x1fc00129},
        {0x8007fab8, 0x8007f9e2, 0x1fc0012c},
        {0x8007fad4, 0x8007f9ec, 0x1fc0012c},
    };
    for (const auto &query : queries) {
        cpu->r[31] = query[0];
        cpu->r[4] = query[1];
        cpu->r[5] = query[2];
        cpu->r[2] = 1;
        am3d_dispatch(cpu, startup_byte_compare);
        if (cpu->r[2] != 0 || cpu->r[4] != query[1] + 1 || cpu->r[5] != query[2] + 1) {
            return false;
        }
    }

    // A different source pointer still uses the translated lookup.
    cpu->r[4] = queries[2][1] + 4;
    cpu->r[5] = queries[2][2];
    am3d_dispatch(cpu, startup_byte_compare);
    return cpu->r[2] == 0x1234;
}

bool selects_alp1_mission_fields(CPU *cpu) {
    constexpr uint32_t table = 0x8009f820;
    am3d_sw(cpu, table, 3);
    am3d_sw(cpu, table + 4u, 0);
    am3d_sw(cpu, table + 8u, 7);
    cpu->r[17] = table;
    am3d_step(cpu, 0x80025858);
    if (am3d_lw(cpu, table + 4u) != 1 || am3d_lw(cpu, table + 8u) != 0) return false;
    am3d_sw(cpu, table + 4u, 0);
    am3d_sw(cpu, table + 8u, 7);
    am3d_step(cpu, 0x800259fc);
    return am3d_lw(cpu, table + 4u) == 1 && am3d_lw(cpu, table + 8u) == 0;
}

bool skips_the_ini_fallback_scene(CPU *cpu) {
    cpu->r[2] = 0x1234;
    cpu->r[31] = 0x800257e8;
    am3d_dispatch(cpu, 0x8005d374);
    return cpu->r[2] == 0 && cpu->r[31] == 0x800257e8;
}

bool selects_two_player_mode_from_original_handler(CPU *cpu) {
    constexpr uint32_t mode = 0x8009f820;
    am3d_sw(cpu, mode, 3);
    cpu->r[2] = 0x1234;
    cpu->r[31] = 0x800257e8;
    am3d_dispatch(cpu, 0x8005d374);
    return am3d_lw(cpu, mode) == 4 && cpu->r[2] == 0 && cpu->r[31] == 0x800257e8;
}

bool keeps_two_player_sprintf_operands(CPU *cpu) {
    constexpr uint32_t table = 0x8009f820;
    am3d_sw(cpu, table, 4);
    am3d_sw(cpu, table + 200u, 0x8000abcd);
    cpu->r[5] = 0x800bfeccu;
    cpu->r[6] = 0x8009fc64u;
    cpu->r[7] = 1;
    cpu->r[17] = table;
    am3d_dispatch(cpu, sprintf_guest);
    if (cpu->r[6] != 0x8009fc64u || cpu->r[7] != 1u) return false;
    am3d_sw(cpu, table, 3);
    cpu->r[6] = 0x11111111u;
    cpu->r[7] = 9;
    am3d_dispatch(cpu, sprintf_guest);
    return cpu->r[6] == 0x8000abcdu && cpu->r[7] == 1u;
}

bool copies_ini_fog_when_event_six_is_patched(CPU *cpu) {
    am3d_sw(cpu, 0x8009f844u, 24576u);
    am3d_sw(cpu, 0x8009f848u, 3u);
    am3d_sw(cpu, 0x80073100u, 0x7fffu);
    am3d_sw(cpu, 0x80073104u, 0u);
    am3d_sw(cpu, 0x8009f860u, 6u);
    am3d_dispatch(cpu, 0x8001b870u);
    return am3d_lw(cpu, 0x80073100u) == 24576u && am3d_lw(cpu, 0x80073104u) == 3u &&
           am3d_lw(cpu, 0x8009f860u) == 0u;
}

bool leaves_mode4_campaign_arm_alone(CPU *cpu) {
    constexpr uint32_t table = 0x8009f820;
    am3d_sw(cpu, table, 4);
    am3d_sw(cpu, table + 4u, 9);
    am3d_sw(cpu, table + 8u, 9);
    cpu->r[17] = table;
    am3d_step(cpu, 0x800259fc);
    return am3d_lw(cpu, table + 4u) == 9 && am3d_lw(cpu, table + 8u) == 9;
}

bool latches_dma_interrupt(CPU *cpu) {
    constexpr uint32_t status = 0x1f801070;
    constexpr uint32_t mask = 0x1f801074;
    constexpr uint32_t dma_priority = 0x1f8010f0;
    constexpr uint32_t dma_interrupt = 0x1f8010f4;
    constexpr uint32_t channel_enable = 1u << 22;
    constexpr uint32_t master_enable = 1u << 23;
    constexpr uint32_t channel_flag = 1u << 30;
    constexpr uint32_t master_flag = 1u << 31;
    constexpr uint32_t dma_line = 1u << 3;

    am3d_sh(cpu, mask, 0xffff);
    if (am3d_lhu(cpu, mask) != 0x07ff) return false;
    am3d_sh(cpu, mask, 0);
    am3d_sw(cpu, dma_priority, 0x08000000);
    am3d_sw(cpu, 0x1f8010e0, 0x80000500);
    am3d_sw(cpu, 0x1f8010e4, 1);

    am3d_sw(cpu, dma_interrupt, master_enable);
    am3d_sw(cpu, 0x1f8010e8, 0x11000002);
    if (am3d_lw(cpu, dma_interrupt) != master_enable || am3d_lhu(cpu, status) != 0) return false;

    am3d_sw(cpu, dma_interrupt, channel_enable);
    am3d_sw(cpu, 0x1f8010e8, 0x11000002);
    if (am3d_lw(cpu, dma_interrupt) != (channel_enable | channel_flag) ||
        am3d_lhu(cpu, status) != 0) return false;

    am3d_sw(cpu, dma_interrupt, channel_enable | master_enable);
    if (am3d_lw(cpu, dma_interrupt) != (channel_enable | master_enable | channel_flag | master_flag) ||
        am3d_lhu(cpu, status) != dma_line || am3d_mfc0(cpu, 13) != 0) return false;

    am3d_sh(cpu, mask, dma_line);
    if (am3d_mfc0(cpu, 13) != (1u << 10)) return false;
    am3d_sh(cpu, status, 0);
    am3d_sw(cpu, dma_interrupt, channel_enable | master_enable);
    if (am3d_lhu(cpu, status) != 0 || am3d_mfc0(cpu, 13) != 0) return false;

    am3d_sw(cpu, dma_interrupt, channel_enable | master_enable | channel_flag);
    if (am3d_lw(cpu, dma_interrupt) != (channel_enable | master_enable)) return false;
    am3d_sw(cpu, 0x1f8010e8, 0x11000002);
    return am3d_lhu(cpu, status) == dma_line && am3d_mfc0(cpu, 13) == (1u << 10);
}

bool registers_exception_hook(CPU *cpu) {
    using namespace am3d::recomp::detail;
    constexpr uint32_t buffer = 0x80000700;
    constexpr uint32_t marker = 0x12345678;
    am3d_sw(cpu, buffer, marker);
    cpu->r[4] = buffer;
    cpu->r[9] = 0x19;
    am3d_bios(cpu, 0xb0);
    if (exception_hook != buffer || am3d_lw(cpu, buffer) != marker) return false;

    const int old_failures = failures;
    cpu->r[4] = 0x801ffffc;
    am3d_bios(cpu, 0xb0);
    return failures == old_failures + 1 && exception_hook == buffer;
}

bool starts_vsync_interrupt(CPU *cpu) {
    using namespace am3d::recomp::detail;
    constexpr uint32_t callbacks = 0x800b7508;
    constexpr uint32_t tick_count = 0x800b7528;
    constexpr uint32_t stack = 0x80001000;
    constexpr uint32_t return_address = 0x80010010;
    for (uint32_t offset = 0; offset <= 32; offset += 4) {
        am3d_sw(cpu, callbacks + offset, 0xdeadbeef);
    }
    am3d_sw(cpu, guest_address + 4, 0xffffffff);
    timer1_count = 42;
    cpu->r[29] = stack;
    cpu->r[31] = return_address;
    am3d_dispatch(cpu, 0x80085e5c);

    for (uint32_t offset = 0; offset < 32; offset += 4) {
        if (am3d_lw(cpu, callbacks + offset) != 0) return false;
    }
    return am3d_lw(cpu, tick_count) == 0 && timer1_count == 0 &&
           am3d_lw(cpu, guest_address + 4) == 0 &&
           am3d_lw(cpu, guest_address + 8) == 0x80085eb4 &&
           cpu->r[2] == 0x80085f20 && cpu->r[29] == stack &&
           cpu->r[31] == return_address;
}

bool sets_interrupt_ack_policy(CPU *cpu) {
    using namespace am3d::recomp::detail;
    cpu->r[9] = 0x5b;
    cpu->r[4] = 1;
    am3d_bios(cpu, 0xb0);
    if (!pad_irq_auto_ack) return false;
    cpu->r[4] = 0;
    am3d_bios(cpu, 0xb0);
    if (pad_irq_auto_ack) return false;

    cpu->r[9] = 0x0a;
    cpu->r[4] = 3;
    cpu->r[5] = 1;
    am3d_bios(cpu, 0xc0);
    cpu->r[4] = 2;
    cpu->r[5] = 0;
    am3d_bios(cpu, 0xc0);
    if (cpu->r[2] != 0) return false;
    cpu->r[4] = 3;
    am3d_bios(cpu, 0xc0);
    return cpu->r[2] == 1;
}

bool programs_root_counters(CPU *cpu) {
    using namespace am3d::recomp::detail;
    am3d_sh(cpu, 0x1f801110, 0);
    am3d_sh(cpu, 0x1f801114, 0x100);
    am3d_sh(cpu, 0x1f801118, 1);
    am3d_sw(cpu, 0x1f801074, 1);
    return am3d_lhu(cpu, 0x1f801110) == 0 && am3d_lw(cpu, 0x1f801110) == 0 &&
           am3d_lhu(cpu, 0x1f801114) == 0x100 && am3d_lhu(cpu, 0x1f801118) == 1 &&
           am3d_lw(cpu, 0x1f801074) == 1 && timer1_count == 0;
}

bool waits_for_vblank_with_the_native_clock(CPU *cpu) {
    using namespace am3d::recomp::detail;
    constexpr uint32_t tick = 0x800b7528;
    const int old_failures = failures;
    am3d_sw(cpu, tick, 0);
    am3d_sh(cpu, 0x1f801074, 1);
    am3d_mtc0(cpu, 12, 0x401);
    const uint32_t gpu_status = am3d_lw(cpu, 0x1f801814);
    for (int sample = 0; sample < 12; ++sample) {
        if (am3d_lw(cpu, 0x1f801110) != 0) return false;
    }
    if (am3d_lw(cpu, tick) != 0) return false;
    cpu->r[4] = 1;
    cpu->r[18] = 0x800a1234;
    am3d_dispatch(cpu, 0x80085614);
    if (am3d_lw(cpu, tick) != 1 || am3d_lhu(cpu, 0x1f801110) != 263 ||
        am3d_lw(cpu, 0x1f801814) != (gpu_status ^ 0x80000000) || cpu->r[18] != 0x800a1234) return false;
    am3d_dispatch(cpu, 0x80085614);
    return failures == old_failures && am3d_lw(cpu, tick) == 1 &&
           (am3d_lhu(cpu, 0x1f801070) & 1u) == 0 && am3d_mfc0(cpu, 12) == 0x401;
}

bool programs_int_rp_queues(CPU *cpu) {
    using namespace am3d::recomp::detail;
    constexpr uint32_t first = 0x80000200;
    constexpr uint32_t second = 0x80000210;
    constexpr uint32_t tick = 0x800b7528;
    const int old_failures = failures;
    am3d_sw(cpu, first, 0);
    am3d_sw(cpu, first + 4, event_callback);
    am3d_sw(cpu, second, 0);
    am3d_sw(cpu, second + 4, event_callback);
    am3d_sw(cpu, guest_address + 12, 0);

    cpu->r[9] = 0x02;
    cpu->r[4] = 2;
    cpu->r[5] = first;
    am3d_bios(cpu, 0xc0);
    if (cpu->r[2] != 0 || am3d_lw(cpu, first) != 0) return false;
    cpu->r[5] = second;
    am3d_bios(cpu, 0xc0);
    if (am3d_lw(cpu, second) != first) return false;

    cpu->r[9] = 0x03;
    cpu->r[5] = first;
    am3d_bios(cpu, 0xc0);
    if (am3d_lw(cpu, second) != 0) return false;
    cpu->r[5] = second;
    am3d_bios(cpu, 0xc0);

    cpu->r[9] = 0x02;
    cpu->r[5] = first;
    am3d_bios(cpu, 0xc0);
    am3d_sw(cpu, tick, 0);
    cpu->r[4] = 1;
    cpu->r[18] = 0x800a1234;
    am3d_dispatch(cpu, 0x80085614);
    if (am3d_lw(cpu, guest_address + 12) != 1 || cpu->r[18] != 0x800a1234) return false;

    cpu->r[9] = 0x03;
    cpu->r[4] = 2;
    cpu->r[5] = first;
    am3d_bios(cpu, 0xc0);
    am3d_sw(cpu, 0x1f801070, 0xfffffffe);
    return failures == old_failures && cpu->r[2] == 0 &&
           (am3d_lw(cpu, 0x1f801070) & 1u) == 0;
}

bool removes_bios_cd_handlers(CPU *cpu) {
    using namespace am3d::recomp::detail;
    const int old_failures = failures;
    const uint32_t pending = am3d_lhu(cpu, 0x1f801070);
    cpu->r[2] = 0xdeadbeef;
    cpu->r[9] = 0x72;
    am3d_bios(cpu, 0xa0);
    cpu->r[9] = 0x56;
    am3d_bios(cpu, 0xa0);
    return failures == old_failures && cpu->r[2] == 0xdeadbeef &&
           am3d_lhu(cpu, 0x1f801070) == pending;
}

bool switches_critical_sections(CPU *cpu) {
    using namespace am3d::recomp::detail;
    constexpr uint32_t cop2_enabled = 1u << 30;
    constexpr uint32_t irq_enable = (1u << 10) | 1u;
    constexpr uint32_t previous_irq_enable = 1u << 2;
    constexpr uint32_t old_irq_enable = 1u << 4;
    const uint32_t cause = am3d_mfc0(cpu, 13);
    am3d_mtc0(cpu, 12, cop2_enabled | irq_enable | previous_irq_enable);
    cpu->r[4] = 1;
    am3d_syscall(cpu, 0);
    const uint32_t disabled = cop2_enabled | previous_irq_enable | old_irq_enable;
    if (cpu->r[2] != 1 || am3d_mfc0(cpu, 12) != disabled) return false;
    am3d_syscall(cpu, 0);
    if (cpu->r[2] != 0 || am3d_mfc0(cpu, 12) != disabled) return false;
    cpu->r[4] = 2;
    cpu->r[2] = 0xdeadbeef;
    am3d_syscall(cpu, 0);
    if (cpu->r[2] != 0xdeadbeef || am3d_mfc0(cpu, 12) != (disabled | irq_enable) ||
        am3d_mfc0(cpu, 13) != cause) return false;

    const int old_failures = failures;
    cpu->r[4] = 3;
    am3d_syscall(cpu, 0);
    return failures == old_failures + 1;
}

bool sends_bios_gpu_commands(CPU *cpu) {
    using namespace am3d::recomp::detail;
    constexpr uint32_t gp0 = 0x1f801810;
    const auto first_word = gpu_data_words.size();
    am3d_sw(cpu, gp0, 0xe3000000);
    cpu->r[4] = 0xe4000000;
    cpu->r[9] = 0x49;
    cpu->r[2] = 0xffffffff;
    am3d_bios(cpu, 0xa0);
    if (cpu->r[2] != 0 || gpu_data_words.size() != first_word + 2 ||
        gpu_data_words[first_word] != 0xe3000000 ||
        gpu_data_words[first_word + 1] != 0xe4000000) return false;

    const int old_failures = failures;
    am3d_sw(cpu, 0x1f8010a8, 0x01000201);
    am3d_bios(cpu, 0xa0);
    am3d_sw(cpu, 0x1f8010a8, 0);
    return failures == old_failures + 1 && gpu_data_words.size() == first_word + 2;
}

bool uploads_dma2_blocks_in_order(CPU *cpu) {
    using namespace am3d::recomp::detail;
    constexpr uint32_t madr = 0x1f8010a0;
    constexpr uint32_t bcr = 0x1f8010a4;
    constexpr uint32_t chcr = 0x1f8010a8;
    constexpr uint32_t dpcr = 0x1f8010f0;
    constexpr uint32_t dicr = 0x1f8010f4;
    constexpr uint32_t interrupt_status = 0x1f801070;
    constexpr uint32_t interrupt_enable = (1u << 23) | (1u << 18);
    constexpr uint32_t interrupt_flags = (1u << 31) | (1u << 26);
    constexpr uint32_t upload = 0x01000201;
    constexpr uint32_t source = 0x80000400;
    constexpr uint32_t data[] = {0x12345678, 0xabcd1234, 0x01020304, 0x05060708};
    const auto first = gpu_data_words.size();
    for (unsigned index = 0; index < 4; ++index) am3d_sw(cpu, source + index * 4u, data[index]);
    am3d_sw(cpu, dpcr, 1u << 11);
    am3d_sw(cpu, dicr, 0x7f000000 | interrupt_enable);
    am3d_sw(cpu, madr, source);
    am3d_sw(cpu, bcr, 0x00020002);
    am3d_sw(cpu, chcr, upload);
    if (gpu_data_words.size() != first + 4 || am3d_lw(cpu, madr) != 0x410 ||
        am3d_lw(cpu, bcr) != 2 || am3d_lw(cpu, chcr) != 0x201 ||
        am3d_lw(cpu, dicr) != (interrupt_enable | interrupt_flags) ||
        (am3d_lhu(cpu, interrupt_status) & 8u) == 0u) return false;
    for (unsigned index = 0; index < 4; ++index) {
        if (gpu_data_words[first + index] != data[index]) return false;
    }

    am3d_sw(cpu, dicr, 1u << 26);
    am3d_sh(cpu, interrupt_status, 0xfff7);
    am3d_sw(cpu, madr, 0x801ffffc);
    am3d_sw(cpu, bcr, 0x00010002);
    am3d_sw(cpu, chcr, upload);
    const bool rejected = am3d_lw(cpu, chcr) == upload && gpu_data_words.size() == first + 4;
    am3d_sw(cpu, chcr, 0);
    am3d_sw(cpu, dpcr, 0);
    return rejected;
}

bool completes_a_long_dma2_list(CPU *cpu) {
    using namespace am3d::recomp::detail;
    constexpr uint32_t madr = 0x1f8010a0;
    constexpr uint32_t chcr = 0x1f8010a8;
    constexpr uint32_t start = 0x80001000;
    constexpr uint32_t nodes = 5000;
    constexpr uint32_t packet = start + nodes * 4u;
    constexpr uint32_t list = 0x01000401;
    const auto first = gpu_data_words.size();
    for (unsigned index = 0; index < nodes; ++index) {
        const uint32_t addr = start + index * 4u;
        const uint32_t next = index + 1u == nodes ? packet : addr + 4u;
        am3d_sw(cpu, addr, next & 0x00ffffffu);
    }
    am3d_sw(cpu, packet, (1u << 24) | 0x00ffffffu);
    am3d_sw(cpu, packet + 4u, 0x12345678u);
    am3d_sw(cpu, madr, start);
    am3d_sw(cpu, chcr, list);
    const bool done = am3d_lw(cpu, chcr) == 0x00000401u &&
                      gpu_data_words.size() == first + 1 &&
                      gpu_data_words[first] == 0x12345678u;
    am3d_sw(cpu, chcr, 0);
    return done;
}

bool reports_gpu_busy_until_submitted_words_drain(CPU *cpu) {
    using namespace am3d::recomp::detail;
    constexpr uint32_t gpustat = 0x1f801814;
    constexpr uint32_t madr = 0x1f8010a0;
    constexpr uint32_t chcr = 0x1f8010a8;
    constexpr uint32_t packet = 0x80002000;
    constexpr uint32_t ready = 0x04000000;
    for (int index = 0; index < 100000 && (am3d_lw(cpu, gpustat) & ready) == 0; ++index) {
        am3d_step(cpu, translated_entry);
    }
    if ((am3d_lw(cpu, gpustat) & ready) == 0) return false;

    am3d_sw(cpu, packet, (1u << 24) | 0x00ffffffu);
    am3d_sw(cpu, packet + 4u, 0x11111111u);
    am3d_sw(cpu, madr, packet);
    am3d_sw(cpu, chcr, 0x01000401);
    if (am3d_lw(cpu, chcr) != 0x00000401u) return false;
    if ((am3d_lw(cpu, gpustat) & ready) != 0) return false;
    int waited = 0;
    while (waited < 256 && (am3d_lw(cpu, gpustat) & ready) == 0) {
        am3d_step(cpu, translated_entry);
        waited++;
    }
    am3d_sw(cpu, chcr, 0);
    return waited >= 16 && waited <= 256 && (am3d_lw(cpu, gpustat) & ready) != 0;
}

bool resets_mdec_through_dec_dct_reset(CPU *cpu) {
    using namespace am3d::recomp::detail;
    constexpr uint32_t mdec_data = 0x1f801820;
    constexpr uint32_t mdec_ctrl = 0x1f801824;
    constexpr uint32_t dma0_madr = 0x1f801080;
    constexpr uint32_t dma0_bcr = 0x1f801084;
    constexpr uint32_t dma0_chcr = 0x1f801088;
    constexpr uint32_t dma1_chcr = 0x1f801098;
    constexpr uint32_t dpcr = 0x1f8010f0;
    constexpr uint32_t source = 0x80000480;
    constexpr uint32_t data[] = {0x11111111, 0x22222222, 0x33333333, 0x44444444};

    am3d_sw(cpu, mdec_ctrl, 0x80000000);
    if (am3d_lw(cpu, mdec_ctrl) != 0x80040000) return false;
    am3d_sw(cpu, dma0_chcr, 0);
    am3d_sw(cpu, dma1_chcr, 0);
    am3d_sw(cpu, mdec_ctrl, 0x60000000);
    if (am3d_lw(cpu, mdec_ctrl) != 0x80040000 || am3d_lw(cpu, dma1_chcr) != 0) return false;

    for (unsigned index = 0; index < 4; ++index) am3d_sw(cpu, source + index * 4u, data[index]);
    am3d_sw(cpu, dpcr, 0x88);
    am3d_sw(cpu, mdec_data, data[0]);
    am3d_sw(cpu, dma0_madr, source);
    am3d_sw(cpu, dma0_bcr, 0x00010004);
    am3d_sw(cpu, dma0_chcr, 0x01000201);
    if (am3d_lw(cpu, dma0_chcr) != 0x201 || am3d_lw(cpu, dma0_madr) != 0x490 ||
        am3d_lw(cpu, dma0_bcr) != 4) {
        return false;
    }

    am3d_sw(cpu, dma0_madr, 0x801ffffc);
    am3d_sw(cpu, dma0_bcr, 0x00010004);
    am3d_sw(cpu, dma0_chcr, 0x01000201);
    const bool rejected = am3d_lw(cpu, dma0_chcr) == 0x01000201;
    am3d_sw(cpu, dma0_chcr, 0);
    am3d_sw(cpu, dpcr, 0);
    return rejected;
}

bool completes_mdec_output_dma(CPU *cpu) {
    using namespace am3d::recomp::detail;
    constexpr uint32_t dma1_madr = 0x1f801090;
    constexpr uint32_t dma1_bcr = 0x1f801094;
    constexpr uint32_t dma1_chcr = 0x1f801098;
    constexpr uint32_t dpcr = 0x1f8010f0;
    constexpr uint32_t dest = 0x80000500;

    am3d_sw(cpu, dest, 0xdeadbeef);
    am3d_sw(cpu, dest + 4, 0xdeadbeef);
    am3d_sw(cpu, dest + 8, 0xdeadbeef);
    am3d_sw(cpu, dest + 12, 0xdeadbeef);
    am3d_sw(cpu, dpcr, 0x80);
    am3d_sw(cpu, dma1_madr, dest);
    am3d_sw(cpu, dma1_bcr, 0x00010004);
    am3d_sw(cpu, dma1_chcr, 0x01000200);
    if (am3d_lw(cpu, dma1_chcr) != 0x200 || am3d_lw(cpu, dma1_madr) != 0x510 ||
        am3d_lw(cpu, dma1_bcr) != 4 || am3d_lw(cpu, dest) != 0 ||
        am3d_lw(cpu, dest + 12) != 0) {
        return false;
    }

    am3d_sw(cpu, dma1_madr, dest);
    am3d_sw(cpu, dma1_bcr, 0x00010004);
    am3d_sw(cpu, dma1_chcr, 0x01000201);
    if (am3d_lw(cpu, dma1_chcr) != 0x01000201) return false;

    am3d_sw(cpu, dma1_madr, 0x801ffffc);
    am3d_sw(cpu, dma1_bcr, 0x00010004);
    am3d_sw(cpu, dma1_chcr, 0x01000200);
    const bool rejected = am3d_lw(cpu, dma1_chcr) == 0x01000200;
    am3d_sw(cpu, dma1_chcr, 0);
    am3d_sw(cpu, dpcr, 0);
    return rejected;
}

bool unsets_the_movie_ring(CPU *cpu) {
    constexpr uint32_t ready_slot = 0x800b5fb4;
    constexpr uint32_t ds_slot = 0x800e1c94;
    constexpr uint32_t mode_slot = 0x800b5fd0;

    am3d_sw(cpu, mode_slot, 0);
    am3d_sw(cpu, ready_slot, 0x80010028);
    am3d_sw(cpu, ds_slot, 0x8001002c);
    cpu->r[31] = 0;
    am3d_dispatch(cpu, 0x8008457c);
    if (am3d_lw(cpu, ready_slot) != 0 || am3d_lw(cpu, ds_slot) != 0x8001002c ||
        cpu->r[2] != 0x80010028) {
        return false;
    }

    am3d_sw(cpu, mode_slot, 1);
    am3d_sw(cpu, ready_slot, 0x80010028);
    am3d_sw(cpu, ds_slot, 0x8001002c);
    cpu->r[31] = 0;
    am3d_dispatch(cpu, 0x8008457c);
    const bool cleared = am3d_lw(cpu, ds_slot) == 0 && am3d_lw(cpu, ready_slot) == 0x80010028 &&
        cpu->r[2] == 0x8001002c;
    am3d_sw(cpu, mode_slot, 0);
    am3d_sw(cpu, ready_slot, 0);
    am3d_sw(cpu, ds_slot, 0);
    return cleared;
}

bool reads_gpu_information(CPU *cpu) {
    using namespace am3d::recomp::detail;
    constexpr uint32_t gp1 = 0x1f801814;
    constexpr uint32_t gpu_read = 0x1f801810;
    am3d_sw(cpu, gp1, 0x10000007);
    if (am3d_lw(cpu, gpu_read) != 2 || am3d_lw(cpu, gpu_read) != 2) return false;
    am3d_sw(cpu, gp1, 0x10000006);
    if (am3d_lw(cpu, gpu_read) != 2) return false;
    am3d_sw(cpu, gp1, 0x1f000018);
    if (am3d_lw(cpu, gpu_read) != 0) return false;

    am3d_sw(cpu, gp1, 0x10000007);
    am3d_sw(cpu, gp1, 0x10000004);
    const int old_failures = failures;
    am3d_lw(cpu, gpu_read);
    return failures == old_failures + 1;
}

bool initializes_gte_without_bios_patch(CPU *cpu) {
    using namespace am3d::recomp::detail;
    constexpr uint32_t irq_enable = (1u << 10) | 1u;
    constexpr uint32_t return_address = 0x8008b4c4;
    constexpr uint32_t bios_vector = 0x80000080;
    const int old_failures = failures;
    const uint32_t cause = am3d_mfc0(cpu, 13);
    am3d_mtc0(cpu, 12, 0);
    am3d_sw(cpu, bios_vector, 0xdeadbeef);
    cpu->r[31] = return_address;
    am3d_dispatch(cpu, 0x8008d9dc);
    return failures == old_failures && am3d_mfc0(cpu, 12) == irq_enable &&
           am3d_mfc0(cpu, 13) == cause && am3d_lw(cpu, bios_vector) == 0xdeadbeef &&
           am3d_lw(cpu, 0x800e3638) == return_address && cpu->r[31] == return_address;
}

bool transfers_spu_startup_samples(CPU *cpu) {
    using namespace am3d::recomp::detail;
    constexpr uint32_t transfer_address = 0x1f801da6;
    constexpr uint32_t fifo = 0x1f801da8;
    constexpr uint32_t control = 0x1f801daa;
    constexpr uint32_t transfer_control = 0x1f801dac;
    constexpr uint32_t status = 0x1f801dae;
    am3d_sh(cpu, 0x1f801d80, 0xa123);
    if (am3d_lh(cpu, 0x1f801d80) != 0xffffa123) return false;

    am3d_sh(cpu, transfer_control, 4);
    am3d_sh(cpu, transfer_address, 0xffff);
    am3d_sh(cpu, fifo, 1);
    am3d_sh(cpu, fifo, 2);
    am3d_sh(cpu, fifo, 3);
    am3d_sh(cpu, fifo, 4);
    am3d_sh(cpu, fifo, 5);
    if (spu_ram[0x3fffc] != 0) return false;
    am3d_sh(cpu, control, 0x10);
    if (spu_ram[0x3fffc] != 1 || spu_ram[0x3ffff] != 4 || spu_ram[0] != 5 ||
        am3d_lhu(cpu, status) != 0x10 || am3d_lhu(cpu, transfer_address) != 0xffff) return false;

    am3d_sh(cpu, fifo, 6);
    am3d_sh(cpu, control, 0x10);
    if (spu_ram[0] != 5 || spu_ram[1] != 6) return false;
    am3d_sh(cpu, control, 0xc000);
    am3d_sh(cpu, control, 0xc020);
    if (am3d_lhu(cpu, control) != 0xc020 || am3d_lhu(cpu, status) != 0x20) return false;
    const int old_failures = failures;
    am3d_sh(cpu, control, 0xc040);
    return failures == old_failures + 1 && am3d_lhu(cpu, control) == 0xc020;
}

bool transfers_spu_dma_blocks(CPU *cpu) {
    using namespace am3d::recomp::detail;
    constexpr uint32_t dma4_madr = 0x1f8010c0;
    constexpr uint32_t dma4_bcr = 0x1f8010c4;
    constexpr uint32_t dma4_chcr = 0x1f8010c8;
    constexpr uint32_t dpcr = 0x1f8010f0;
    constexpr uint32_t transfer_address = 0x1f801da6;
    constexpr uint32_t source = 0x80000500;

    am3d_sw(cpu, source, 0x00020001);
    am3d_sw(cpu, source + 4, 0x00040003);
    am3d_sh(cpu, transfer_address, 0);
    am3d_sw(cpu, dpcr, 0);
    cpu->r[31] = 0;
    am3d_dispatch(cpu, 0x80092d7c);
    if ((am3d_lw(cpu, dpcr) & (1u << 19)) == 0) return false;
    am3d_sw(cpu, dma4_madr, source);
    am3d_sw(cpu, dma4_bcr, 0x00010002);
    am3d_sw(cpu, dma4_chcr, 0x01000201);
    if (am3d_lw(cpu, dma4_chcr) != 0x201 || spu_ram[0] != 1 || spu_ram[1] != 2 ||
        spu_ram[2] != 3 || spu_ram[3] != 4 || am3d_lw(cpu, dma4_madr) != 0x508) {
        return false;
    }

    am3d_sw(cpu, source, 0xdeadbeef);
    am3d_sw(cpu, source + 4, 0xdeadbeef);
    am3d_sh(cpu, transfer_address, 0);
    am3d_sw(cpu, dma4_madr, source);
    am3d_sw(cpu, dma4_bcr, 0x00010002);
    am3d_sw(cpu, dma4_chcr, 0x01000200);
    const bool copied = am3d_lw(cpu, source) == 0x00020001 && am3d_lw(cpu, source + 4) == 0x00040003 &&
        am3d_lw(cpu, dma4_chcr) == 0x200;
    am3d_sw(cpu, dma4_chcr, 0);
    am3d_sw(cpu, dpcr, 0);
    return copied;
}

bool delivers_bios_events(CPU *cpu) {
    constexpr uint32_t event_class = 0xf0000009;
    constexpr uint32_t spec = 0x20;
    const auto call = [cpu](uint32_t selector, uint32_t a0, uint32_t a1 = 0) {
        cpu->r[9] = selector;
        cpu->r[4] = a0;
        cpu->r[5] = a1;
        am3d_bios(cpu, 0xb0);
        return cpu->r[2];
    };
    cpu->r[6] = 0x2000;
    cpu->r[7] = 0;
    const uint32_t event = call(0x08, event_class, spec);
    if (event != 0xf1000000) return false;
    call(0x07, event_class, spec);
    if (call(0x0b, event) != 0 || call(0x0c, event) != 1) return false;
    call(0x07, event_class, 0x10);
    if (call(0x0b, event) != 0) return false;
    call(0x07, event_class, spec);
    if (call(0x0b, event) != 1 || call(0x0b, event) != 0) return false;
    call(0x07, event_class, spec);
    call(0x20, event_class, spec);
    if (call(0x0b, event) != 0 || call(0x0d, event) != 1) return false;
    call(0x07, event_class, spec);
    if (call(0x0b, event) != 0 || call(0x09, event) != 1) return false;

    cpu->r[6] = 0x1000;
    cpu->r[7] = event_callback;
    if (call(0x08, event_class, spec) != event) return false;
    call(0x0c, event);
    am3d_sw(cpu, guest_address + 12, 0);
    const uint32_t ra = cpu->r[31];
    call(0x07, event_class, spec);
    return am3d_lw(cpu, guest_address + 12) == 1 && cpu->r[31] == ra && call(0x0b, event) == 0;
}

bool configures_spu_reverb(CPU *cpu) {
    constexpr uint32_t work_area = 0x1f801da2;
    constexpr uint32_t first_parameter = 0x1f801dc0;
    am3d_sh(cpu, work_area, 0xff00);
    for (uint32_t index = 0; index < 32; ++index) {
        am3d_sh(cpu, first_parameter + index * 2, 0xb000 + index);
    }
    for (uint32_t index = 0; index < 32; ++index) {
        if (am3d_lhu(cpu, first_parameter + index * 2) != 0xb000 + index) return false;
    }
    return am3d_lhu(cpu, work_area) == 0xff00;
}

bool initializes_card_service(CPU *cpu) {
    using namespace am3d::recomp::detail;
    constexpr uint32_t init_card = 0x8009023c;
    constexpr uint32_t start_card = 0x800902a8;
    const int old_failures = failures;
    am3d_dispatch(cpu, start_card);
    if (failures != old_failures + 1) return false;

    am3d_mtc0(cpu, 12, 0);
    pad_irq_auto_ack = true;
    cpu->r[4] = 0;
    am3d_dispatch(cpu, init_card);
    if (pad_irq_auto_ack || am3d_mfc0(cpu, 12) != 0x401) return false;
    cpu->r[9] = 0x70;
    am3d_bios(cpu, 0xa0);
    if (failures != old_failures + 2) return false;

    am3d_dispatch(cpu, start_card);
    am3d_bios(cpu, 0xa0);
    cpu->r[9] = 0x55;
    am3d_bios(cpu, 0xa0);
    if (failures != old_failures + 2) return false;
    cpu->r[9] = 0x50;
    am3d_bios(cpu, 0xb0);
    return failures == old_failures + 2 && cpu->r[2] != 0;
}

bool reports_absent_memory_cards(CPU *cpu) {
    constexpr uint32_t card_event = 0xf0000011;
    constexpr uint32_t device_event = 0xf4000001;
    constexpr uint32_t timeout = 0x100;
    constexpr uint32_t success = 0x04;
    static constexpr uint32_t tick = 0x800b7528;
    const auto bios_event = [cpu](uint32_t selector, uint32_t arg, uint32_t spec = 0) {
        cpu->r[9] = selector;
        cpu->r[4] = arg;
        cpu->r[5] = spec;
        am3d_bios(cpu, 0xb0);
        return cpu->r[2];
    };
    const auto card_info = [cpu](uint32_t port) {
        cpu->r[9] = 0xab;
        cpu->r[4] = port;
        am3d_bios(cpu, 0xa0);
        return cpu->r[2];
    };
    const auto next_frame = [cpu]() {
        cpu->r[4] = am3d_lw(cpu, tick) + 1;
        am3d_dispatch(cpu, 0x80085614);
    };

    cpu->r[6] = 0x2000;
    cpu->r[7] = 0;
    const uint32_t timed_out = bios_event(0x08, card_event, timeout);
    const uint32_t device_timed_out = bios_event(0x08, device_event, timeout);
    const uint32_t completed = bios_event(0x08, card_event, success);
    if (timed_out == 0xffffffff || device_timed_out == 0xffffffff || completed == 0xffffffff) return false;
    bios_event(0x0c, timed_out);
    bios_event(0x0c, device_timed_out);
    bios_event(0x0c, completed);
    am3d_sh(cpu, 0x1f801074, 1);
    if (card_info(0x20) != 0 || card_info(0) != 1 || card_info(0x10) != 0 ||
        bios_event(0x0b, timed_out) != 0) return false;
    next_frame();
    if (bios_event(0x0b, timed_out) != 0 || bios_event(0x0b, device_timed_out) != 0) return false;
    next_frame();
    if (bios_event(0x0b, timed_out) != 1 || bios_event(0x0b, device_timed_out) != 1 ||
        bios_event(0x0b, completed) != 0 || card_info(0x10) != 1) return false;
    next_frame();
    next_frame();
    if (bios_event(0x0b, timed_out) != 1 || bios_event(0x0b, device_timed_out) != 1) return false;
    next_frame();
    return bios_event(0x0b, timed_out) == 0 && bios_event(0x0b, device_timed_out) == 0 &&
           bios_event(0x09, timed_out) == 1 && bios_event(0x09, device_timed_out) == 1 &&
           bios_event(0x09, completed) == 1;
}

bool initializes_cd_audio(CPU *cpu) {
    using namespace am3d::recomp::detail;
    constexpr uint32_t left = 0x1f801d80;
    constexpr uint32_t right = 0x1f801d82;
    constexpr uint32_t cd_left = 0x1f801db0;
    constexpr uint32_t cd_right = 0x1f801db2;
    constexpr uint32_t control = 0x1f801daa;
    am3d_sh(cpu, left, 0);
    am3d_sh(cpu, right, 0);
    am3d_dispatch(cpu, 0x80083058);
    if (cpu->r[2] != 0 || am3d_lhu(cpu, left) != 0x3fff || am3d_lhu(cpu, right) != 0x3fff ||
        am3d_lhu(cpu, cd_left) != 0x3fff || am3d_lhu(cpu, cd_right) != 0x3fff ||
        am3d_lhu(cpu, control) != 0xc001) return false;
    am3d_sh(cpu, left, 0);
    am3d_sh(cpu, right, 0x2aaa);
    am3d_dispatch(cpu, 0x80083058);
    if (am3d_lhu(cpu, left) != 0 || am3d_lhu(cpu, right) != 0x2aaa ||
        cd_audio_matrix[0] != 0x80 || cd_audio_matrix[1] != 0 ||
        cd_audio_matrix[2] != 0 || cd_audio_matrix[3] != 0x80) return false;

    am3d_sw(cpu, guest_address, 0x60502010);
    cpu->r[4] = guest_address;
    am3d_dispatch(cpu, 0x80082efc);
    return cpu->r[2] == 0 && cd_audio_matrix[0] == 0x10 && cd_audio_matrix[1] == 0x20 &&
           cd_audio_matrix[2] == 0x50 && cd_audio_matrix[3] == 0x60;
}

bool reads_mounted_cd_status(CPU *cpu) {
    using namespace am3d::recomp::detail;
    constexpr uint32_t result = guest_address + 0x20;
    am3d_sw(cpu, result, 0xffffffff);
    am3d_sw(cpu, result + 4, 0xffffffff);
    am3d_sw(cpu, result + 8, 0xfeedface);
    cpu->r[4] = 1;
    cpu->r[6] = result;
    am3d_dispatch(cpu, 0x80081cd8);
    if (cpu->r[2] != 0 || am3d_lw(cpu, result) != 0xffffffff) return false;
    cd_motor_on = true;
    am3d_dispatch(cpu, 0x80081cd8);
    if (cpu->r[2] != 1 || am3d_lw(cpu, result) != 2 || am3d_lw(cpu, result + 4) != 0 ||
        am3d_lw(cpu, result + 8) != 0xfeedface || am3d_lbu(cpu, 0x800b5fbc) != 2) return false;
    cpu->r[6] = 0;
    am3d_dispatch(cpu, 0x80081cd8);
    return cpu->r[2] == 1;
}

bool exchanges_a_digital_pad_packet(CPU *cpu) {
    using namespace am3d::recomp::detail;
    constexpr uint32_t data = 0x1f801040;
    constexpr uint32_t status = 0x1f801044;
    constexpr uint32_t control = 0x1f80104a;
    constexpr uint32_t interrupt_status = 0x1f801070;
    constexpr uint32_t pad_irq = 1u << 7;
    const auto advance = [cpu](unsigned cycles) {
        for (unsigned cycle = 0; cycle < cycles; ++cycle) am3d_step(cpu, translated_entry);
    };
    digital_pad_buttons = 0xbfff;
    am3d_sh(cpu, control, 0x1003);
    am3d_sb(cpu, data, 1);
    if ((am3d_lhu(cpu, status) & 2u) == 0 || am3d_lbu(cpu, data) != 0xff ||
        (am3d_lhu(cpu, status) & 2u) != 0 || (am3d_lhu(cpu, interrupt_status) & pad_irq) != 0) return false;
    advance(100);
    if ((am3d_lhu(cpu, status) & 0x280u) != 0x280 ||
        (am3d_lhu(cpu, interrupt_status) & pad_irq) == 0) return false;
    advance(100);
    am3d_sh(cpu, control, 0x1013);
    am3d_sh(cpu, interrupt_status, ~pad_irq);
    if ((am3d_lhu(cpu, status) & 0x280u) != 0 ||
        (am3d_lhu(cpu, interrupt_status) & pad_irq) != 0) return false;

    digital_pad_buttons = 0xffff;
    for (const auto [sent, expected] : {std::pair{0x42, 0x41}, std::pair{0, 0x5a},
                                      std::pair{0, 0xff}, std::pair{0, 0xbf}}) {
        am3d_sb(cpu, data, sent);
        if (am3d_lbu(cpu, data) != uint32_t(expected)) return false;
    }
    am3d_sh(cpu, control, 0);
    am3d_sh(cpu, control, 0x3003);
    am3d_sb(cpu, data, 1);
    advance(200);
    return am3d_lbu(cpu, data) == 0xff && (am3d_lhu(cpu, interrupt_status) & pad_irq) == 0;
}

bool exchanges_a_second_digital_pad_packet(CPU *cpu) {
    using namespace am3d::recomp::detail;
    constexpr uint32_t data = 0x1f801040;
    constexpr uint32_t status = 0x1f801044;
    constexpr uint32_t control = 0x1f80104a;
    constexpr uint32_t interrupt_status = 0x1f801070;
    constexpr uint32_t pad_irq = 1u << 7;
    const auto advance = [cpu](unsigned cycles) {
        for (unsigned cycle = 0; cycle < cycles; ++cycle) am3d_step(cpu, translated_entry);
    };
    digital_pad2_connected = true;
    digital_pad2_buttons = 0xbfff;
    am3d_sh(cpu, control, 0x3003);
    am3d_sb(cpu, data, 1);
    if ((am3d_lhu(cpu, status) & 2u) == 0 || am3d_lbu(cpu, data) != 0xff ||
        (am3d_lhu(cpu, status) & 2u) != 0 || (am3d_lhu(cpu, interrupt_status) & pad_irq) != 0) {
        digital_pad2_connected = false;
        return false;
    }
    advance(100);
    if ((am3d_lhu(cpu, status) & 0x280u) != 0x280 ||
        (am3d_lhu(cpu, interrupt_status) & pad_irq) == 0) {
        digital_pad2_connected = false;
        return false;
    }
    advance(100);
    am3d_sh(cpu, control, 0x3013);
    am3d_sh(cpu, interrupt_status, ~pad_irq);
    digital_pad2_buttons = 0xffff;
    for (const auto [sent, expected] : {std::pair{0x42, 0x41}, std::pair{0, 0x5a},
                                      std::pair{0, 0xff}, std::pair{0, 0xbf}}) {
        am3d_sb(cpu, data, sent);
        if (am3d_lbu(cpu, data) != uint32_t(expected)) {
            digital_pad2_connected = false;
            return false;
        }
    }
    digital_pad2_connected = false;
    am3d_sh(cpu, control, 0);
    return true;
}

bool applies_host_pad_snapshots() {
    using namespace am3d::recomp;
    using namespace am3d::recomp::detail;
    apply_host_pad(true, 0xffef);
    if (digital_pad_buttons != 0xffef || !digital_pad_connected) return false;
    apply_host_pad(false, 0);
    if (digital_pad_buttons != 0xffff || digital_pad_connected) return false;
    apply_host_pad(true, 0xffff);
    return digital_pad_connected && digital_pad_buttons == 0xffff;
}

bool consumes_precredited_host_vsyncs(CPU *cpu) {
    using namespace am3d::recomp;
    using namespace am3d::recomp::detail;
    constexpr uint32_t tick = 0x800b7528;
    const int old_failures = failures;
    am3d_sh(cpu, 0x1f801074, 1);
    am3d_mtc0(cpu, 12, 0x401);
    const uint32_t start = am3d_lw(cpu, tick);
    credit_host_vsync(2);
    cpu->r[4] = start + 2;
    am3d_dispatch(cpu, 0x80085614);
    return failures == old_failures && am3d_lw(cpu, tick) == start + 2 &&
           !host_vsync_wait_pending();
}

bool paces_vblank_from_the_host(CPU *cpu) {
    using namespace am3d::recomp;
    using namespace am3d::recomp::detail;
    constexpr uint32_t tick = 0x800b7528;
    const int old_failures = failures;
    am3d_sh(cpu, 0x1f801074, 1);
    am3d_mtc0(cpu, 12, 0x401);
    const uint32_t start = am3d_lw(cpu, tick);
    std::thread waiter([cpu, start] {
        cpu->r[4] = start + 2;
        am3d_dispatch(cpu, 0x80085614);
        mark_host_guest_stopped();
    });
    const bool first = wait_host_frame_boundary(2000) && host_vsync_wait_pending();
    bool second = false;
    if (first) {
        apply_host_pad(true, 0xffef);
        credit_host_vsync(1);
        second = wait_host_frame_boundary(2000) && host_vsync_wait_pending() &&
                 am3d_lw(cpu, tick) == start + 1 && digital_pad_buttons == 0xffef;
    }
    if (second) {
        apply_host_pad(true, 0xffff);
        credit_host_vsync(1);
    } else {
        request_host_stop();
    }
    waiter.join();
    apply_host_pad(true, 0xffff);
    return first && second && failures == old_failures && am3d_lw(cpu, tick) == start + 2;
}

bool transfers_mounted_cd_sectors(CPU *cpu, const std::filesystem::path &path) {
    using namespace am3d::recomp::detail;
    constexpr uint32_t raw_size = 2352;
    constexpr uint32_t data_offset = 24;
    constexpr uint32_t data_start = 1;
    constexpr uint32_t descriptor = (data_start + 16) * raw_size + data_offset;
    static constexpr uint32_t location = guest_address + 0x40;
    static constexpr uint32_t result = guest_address + 0x48;
    constexpr uint32_t dest = 0x80002000;

    std::vector<char> image(19 * raw_size);
    std::memcpy(image.data() + descriptor, "\x01" "CD001" "\x01", 7);
    image[descriptor + raw_size] = 0x5a;
    image[descriptor + raw_size + 2] = static_cast<char>(0xcd);
    image[descriptor + raw_size + 32] = static_cast<char>(0xab);
    const uint32_t lba16_raw = (data_start + 16) * raw_size;
    image[lba16_raw + 12] = 0x00;
    image[lba16_raw + 13] = 0x02;
    image[lba16_raw + 14] = 0x16;
    image[lba16_raw + 15] = 0x02;
    if (!std::ofstream(path, std::ios::binary).write(image.data(), image.size())) return false;
    if (!mount_cd_track(path, data_start, 18, {120250, 151, 34572})) return false;

    cpu->r[4] = 0x13;
    cpu->r[6] = result;
    am3d_dispatch(cpu, 0x80081cd8);
    if (cpu->r[2] != 1 || am3d_lw(cpu, result) != 0x00020102) return false;
    const auto gettd = [cpu](uint8_t track_number) {
        am3d_sb(cpu, location, track_number);
        cpu->r[4] = 0x14;
        cpu->r[5] = location;
        cpu->r[6] = result;
        am3d_dispatch(cpu, 0x80081cd8);
        return cpu->r[2];
    };
    if (gettd(2) != 1 || am3d_lw(cpu, result) != 0x00400702 ||
        gettd(0) != 1 || am3d_lw(cpu, result) != 0x00432602 || gettd(3) != 0) return false;

    const auto setloc = [cpu](uint32_t bcd_location, uint32_t entry) {
        am3d_sw(cpu, location, bcd_location);
        cpu->r[4] = 2;
        cpu->r[5] = location;
        cpu->r[6] = 0;
        am3d_dispatch(cpu, entry);
        return cpu->r[2];
    };
    constexpr uint32_t sync_callback_slot = 0x800b5fb0;
    constexpr uint32_t sync_result = 0x800e1c58;
    constexpr uint32_t interrupt_status = 0x1f801070;
    constexpr uint32_t interrupt_mask = 0x1f801074;
    constexpr uint32_t cd_irq = 4;
    am3d_sw(cpu, sync_callback_slot, cd_sync_callback);
    am3d_sw(cpu, guest_address + 0x50, 0);
    am3d_mtc0(cpu, 12, 0x401);
    am3d_sh(cpu, interrupt_mask, cd_irq);
    cpu->r[18] = 0xabcdef;
    if (setloc(0x00160200, 0x80082af0) != 0) return false;
    am3d_sh(cpu, interrupt_mask, 0);
    for (int index = 0; index < 256; ++index) am3d_step(cpu, translated_entry);
    am3d_sw(cpu, 0x800b5fcc, 0xa5a5a5a5);
    am3d_dispatch(cpu, 0x80082f84);
    if (am3d_lw(cpu, 0x800b5fcc) != 0xa5000002 ||
        (am3d_lhu(cpu, interrupt_status) & cd_irq) != 0) return false;
    am3d_sh(cpu, interrupt_mask, cd_irq);
    am3d_dispatch(cpu, translated_entry);
    if (am3d_lw(cpu, guest_address + 0x50) != 0) return false;
    cpu->r[4] = 0x15;
    cpu->r[5] = 0;
    am3d_dispatch(cpu, 0x80082af0);
    if (cpu->r[2] != 0) return false;
    for (int index = 0; index < 256; ++index) am3d_step(cpu, translated_entry);
    am3d_poll_interrupts(cpu);
    if (am3d_lw(cpu, guest_address + 0x50) != 2) return false;

    am3d_sw(cpu, guest_address + 0x50, 0);
    if (setloc(0x00160200, 0x80082af0) != 0 ||
        setloc(0x00750200, 0x80082af0) != 0xffffffff ||
        setloc(0x00750200, 0x80081cd8) != 0) return false;
    am3d_dispatch(cpu, translated_entry);
    if (am3d_lw(cpu, guest_address + 0x50) != 0) return false;
    for (int index = 0; index < 256; ++index) am3d_step(cpu, translated_entry);
    am3d_dispatch(cpu, translated_entry);
    if (am3d_lw(cpu, guest_address + 0x50) != 2 ||
        am3d_lw(cpu, guest_address + 0x54) != sync_result ||
        am3d_lw(cpu, sync_result) != 2 || am3d_lw(cpu, sync_result + 4) != 0 ||
        am3d_lbu(cpu, 0x800b628c) != 2 || cpu->r[18] != 0xabcdef ||
        (am3d_lhu(cpu, interrupt_status) & cd_irq) != 0) return false;
    am3d_sw(cpu, sync_callback_slot, 0);

    am3d_sb(cpu, location, 0xa0);
    cpu->r[4] = 0x0e;
    cpu->r[5] = location;
    cpu->r[6] = 0;
    am3d_dispatch(cpu, 0x80081cd8);
    if (cpu->r[2] != 1 || am3d_lbu(cpu, 0x800b5fcc) != 0xa0) return false;
    am3d_sw(cpu, dest + 4096, 0xfeedface);
    cpu->r[4] = 2;
    cpu->r[5] = dest;
    cpu->r[6] = 0x80;
    am3d_dispatch(cpu, 0x80083f0c);
    if (cpu->r[2] != 1 || am3d_lw(cpu, dest) != 0x30444301 ||
        am3d_lbu(cpu, dest + 2048) != 0x5a || am3d_lw(cpu, dest + 4096) != 0xfeedface ||
        cd_sectors_read != 2 || cd_first_read_lba != 16 || cd_first_read_address != dest) return false;

    cpu->r[4] = 0;
    cpu->r[5] = result;
    am3d_dispatch(cpu, 0x800840a8);
    if (cpu->r[2] != 0 || am3d_lw(cpu, result) != 2 || am3d_lw(cpu, result + 4) != 0) return false;

    if (setloc(0x00170200, 0x80081cd8) != 1) return false;
    cpu->r[4] = 2;
    cpu->r[5] = dest;
    cpu->r[6] = 0x80;
    am3d_dispatch(cpu, 0x80083f0c);
    if (cpu->r[2] != 0 || cd_sectors_read != 2 || am3d_lw(cpu, dest) != 0x30444301) return false;

    am3d_sb(cpu, location, 0xa0);
    cpu->r[4] = 0x0e;
    cpu->r[5] = location;
    cpu->r[6] = 0;
    am3d_dispatch(cpu, 0x80081cd8);
    if (cpu->r[2] != 1) return false;
    if (setloc(0x00160200, 0x80081cd8) != 1) return false;

    constexpr uint32_t ready_callback_slot = 0x800b5fb4;
    constexpr uint32_t sector_dest = 0x80004000;
    am3d_sw(cpu, sync_callback_slot, cd_sync_callback);
    am3d_sw(cpu, ready_callback_slot, cd_ready_callback);
    am3d_sw(cpu, guest_address + 0x50, 0);
    am3d_sw(cpu, guest_address + 0x58, 0);
    am3d_mtc0(cpu, 12, 0x401);
    am3d_sh(cpu, interrupt_mask, cd_irq);
    cpu->r[4] = 6;
    cpu->r[5] = 0;
    cpu->r[6] = 0;
    cpu->r[18] = 0xabcdef;
    am3d_dispatch(cpu, 0x80082af0);
    if (cpu->r[2] != 0) return false;
    am3d_dispatch(cpu, translated_entry);
    if (am3d_lw(cpu, guest_address + 0x50) != 0) return false;
    for (int index = 0; index < 256; ++index) am3d_step(cpu, translated_entry);
    am3d_dispatch(cpu, translated_entry);
    if (am3d_lw(cpu, guest_address + 0x50) != 2 ||
        am3d_lw(cpu, guest_address + 0x58) != 0) return false;

    cpu->r[4] = 1;
    cpu->r[5] = 0;
    cpu->r[6] = result;
    am3d_dispatch(cpu, 0x80081cd8);
    if (cpu->r[2] != 1 || am3d_lbu(cpu, result) != 0x22) return false;

    for (int index = 0; index < 256; ++index) am3d_step(cpu, translated_entry);
    am3d_dispatch(cpu, translated_entry);
    if (am3d_lw(cpu, guest_address + 0x58) != 1 ||
        am3d_lw(cpu, guest_address + 0x5c) != sync_result ||
        am3d_lw(cpu, sync_result) != 0x22 || cpu->r[18] != 0xabcdef) return false;

    constexpr uint32_t dma_interrupt = 0x1f8010f4;
    constexpr uint32_t dma_line = 1u << 3;
    constexpr uint32_t dma3_enable = 1u << 19;
    constexpr uint32_t dma_master = 1u << 23;
    constexpr uint32_t channel_slot = 0x800b7548;
    am3d_sw(cpu, 0x800b7538, dma_interrupt);
    am3d_sw(cpu, channel_slot, cd_data_callback);
    am3d_sw(cpu, dma_interrupt, dma3_enable | dma_master);
    am3d_sh(cpu, interrupt_mask, cd_irq | dma_line);
    cpu->r[4] = sector_dest;
    cpu->r[5] = 3;
    am3d_dispatch(cpu, 0x800834dc);
    if (cpu->r[2] != 0 || am3d_lw(cpu, sector_dest) != 0x02160200 ||
        am3d_lw(cpu, sector_dest + 12) != 0x30444301) return false;

    am3d_sw(cpu, guest_address + 0x58, 0);
    for (int index = 0; index < 256; ++index) am3d_step(cpu, translated_entry);
    am3d_dispatch(cpu, translated_entry);
    if (am3d_lw(cpu, guest_address + 0x58) != 1) return false;
    am3d_dispatch(cpu, 0x80082f84);
    cpu->r[4] = sector_dest;
    cpu->r[5] = 3;
    am3d_dispatch(cpu, 0x800834dc);
    if (cpu->r[2] == 0 || am3d_lw(cpu, sector_dest) != 0x02160200) return false;

    cpu->r[4] = 9;
    cpu->r[5] = 0;
    cpu->r[6] = 0;
    am3d_dispatch(cpu, 0x80082af0);
    if (cpu->r[2] != 0) return false;
    cpu->r[4] = 1;
    cpu->r[5] = 0;
    cpu->r[6] = result;
    am3d_dispatch(cpu, 0x80081cd8);
    if (cpu->r[2] != 1 || am3d_lbu(cpu, result) != 2) return false;

    if (setloc(0x00160200, 0x80081cd8) != 1) return false;
    cpu->r[4] = 0x1b;
    cpu->r[5] = 0;
    cpu->r[6] = 0;
    am3d_dispatch(cpu, 0x80082af0);
    if (cpu->r[2] != 0) return false;
    for (int index = 0; index < 256; ++index) am3d_step(cpu, translated_entry);
    am3d_dispatch(cpu, translated_entry);
    cpu->r[4] = 1;
    cpu->r[5] = 0;
    cpu->r[6] = result;
    am3d_dispatch(cpu, 0x80081cd8);
    if (cpu->r[2] != 1 || am3d_lbu(cpu, result) != 0x22) return false;
    for (int index = 0; index < 256; ++index) am3d_step(cpu, translated_entry);
    am3d_dispatch(cpu, translated_entry);
    cpu->r[4] = sector_dest;
    cpu->r[5] = 3;
    am3d_dispatch(cpu, 0x800834dc);
    if (cpu->r[2] != 0 || am3d_lw(cpu, sector_dest) != 0x02160200) return false;

    cpu->r[4] = 9;
    cpu->r[5] = 0;
    cpu->r[6] = 0;
    am3d_dispatch(cpu, 0x80082af0);
    cpu->r[4] = 1;
    cpu->r[5] = 0;
    cpu->r[6] = result;
    am3d_dispatch(cpu, 0x80081cd8);
    if (cpu->r[2] != 1 || am3d_lbu(cpu, result) != 2) return false;

    cpu->r[4] = 3;
    cpu->r[5] = 0;
    cpu->r[6] = 0;
    am3d_dispatch(cpu, 0x80082af0);
    if (cpu->r[2] != 0) return false;
    cpu->r[4] = 1;
    cpu->r[5] = 0;
    cpu->r[6] = result;
    am3d_dispatch(cpu, 0x80081cd8);
    if (cpu->r[2] != 1 || am3d_lbu(cpu, result) != 0x82) return false;
    cpu->r[4] = 9;
    cpu->r[5] = 0;
    cpu->r[6] = 0;
    am3d_dispatch(cpu, 0x80082af0);
    cpu->r[4] = 1;
    cpu->r[5] = 0;
    cpu->r[6] = result;
    am3d_dispatch(cpu, 0x80081cd8);
    if (cpu->r[2] != 1 || am3d_lbu(cpu, result) != 2) return false;

    constexpr uint32_t ring = 0x80006000;
    constexpr uint32_t ring_count = 2;
    if (setloc(0x00170200, 0x80081cd8) != 1) return false;
    am3d_sw(cpu, 0x800e1c50, ring);
    am3d_sw(cpu, 0x800e1c54, ring_count);
    am3d_sw(cpu, 0x800e1c34, 0);
    am3d_sw(cpu, 0x800e1c3c, 0);
    am3d_sw(cpu, ring, 0);
    am3d_sw(cpu, ring + 32, 0);
    am3d_mtc0(cpu, 12, 0x401);
    am3d_sh(cpu, interrupt_mask, cd_irq);
    cpu->r[4] = 0x1b;
    cpu->r[5] = 0;
    cpu->r[6] = 0;
    am3d_dispatch(cpu, 0x80082af0);
    if (cpu->r[2] != 0) return false;
    for (int index = 0; index < 256; ++index) am3d_step(cpu, translated_entry);
    am3d_dispatch(cpu, translated_entry);
    for (int index = 0; index < 256; ++index) am3d_step(cpu, translated_entry);
    am3d_dispatch(cpu, translated_entry);
    am3d_dispatch(cpu, 0x800849ac);
    return am3d_lhu(cpu, ring) == 2 && am3d_lbu(cpu, ring + 2) == 0xcd &&
           am3d_lbu(cpu, ring + ring_count * 32) == 0xab;
}

// A mod script's EXPLODE reaches the empty body FUN_8004ffc0 with the
// object in a1. It runs the blast at the object as explosives (slot 6),
// then gives back the object's own half word and ra. An object parked in
// collision cell (0,0) and a null object get no blast.
// See docs/research/re/mod-explode.md.
bool runs_mod_explode_as_blast(CPU *cpu) {
    constexpr uint32_t object = 0x80100000u;
    am3d_sw(cpu, 0x800ad0a0u, 2000);  // ExplosiveExplosionRadius in slot 6
    am3d_sw(cpu, 0x8009f0f0u, 0);
    am3d_sw(cpu, object + 24, 100000);
    am3d_sw(cpu, object + 28, 120000);
    am3d_sh(cpu, object + 152, 0x1234);
    blast_calls = 0;
    cpu->r[5] = object;
    cpu->r[31] = 0x80039068u;
    am3d_dispatch(cpu, 0x8004ffc0u);
    if (blast_calls != 1 || blast_source != object || blast_weapon != 6) return false;
    if (am3d_lhu(cpu, object + 152) != 0x1234 || cpu->r[31] != 0x80039068u) return false;

    am3d_sw(cpu, object + 24, 3648);
    am3d_sw(cpu, object + 28, 2527);
    am3d_dispatch(cpu, 0x8004ffc0u);
    if (blast_calls != 1) return false;
    cpu->r[5] = 0;
    am3d_dispatch(cpu, 0x8004ffc0u);
    return blast_calls == 1;
}

} // namespace

int main(int argc, char **argv) {
    const am3d::recomp::Override overrides[] = {{overridden_entry, read_guest_halfword}};
    am3d::recomp::RuntimeConfig config{lookup, overrides, 1};
    config.stop_on_unresolved = argc == 2 && std::strcmp(argv[1], "--unresolved") == 0;
    am3d::recomp::configure_runtime(config);

    CPU cpu{};
    if (config.stop_on_unresolved) {
        am3d_dispatch(&cpu, 0x87654320u);
        return 0;
    }
    am3d_step(&cpu, translated_entry);
    am3d_sw(&cpu, guest_address, 0x12345678);
    am3d_dispatch(&cpu, translated_entry);
    if (cpu.pc != translated_entry || cpu.r[2] != 0x12345678) return 1;

    am3d_dispatch(&cpu, overridden_entry);
    if (cpu.r[2] != 0x1234) return 2;

    config.native_libgpu = true;
    config.retail_startup = true;
    am3d::recomp::configure_runtime(config);
    if (!native_clear_matches_dma(&cpu)) return 3;
    if (!writes_guest_console(&cpu)) return 4;
    if (!selects_retail_startup(&cpu)) return 5;
    if (!selects_alp1_mission_fields(&cpu)) return 32;
    if (!skips_the_ini_fallback_scene(&cpu)) return 33;
    config.two_player = true;
    am3d::recomp::configure_runtime(config);
    if (!selects_two_player_mode_from_original_handler(&cpu)) return 39;
    if (!keeps_two_player_sprintf_operands(&cpu)) return 40;
    if (!leaves_mode4_campaign_arm_alone(&cpu)) return 41;
    if (!copies_ini_fog_when_event_six_is_patched(&cpu)) return 46;
    if (!runs_mod_explode_as_blast(&cpu)) return 47;
    if (!am3d::recomp::detail::digital_pad2_connected) return 44;
    config.two_player = false;
    am3d::recomp::configure_runtime(config);
    if (am3d::recomp::detail::digital_pad2_connected) return 45;
    if (!skips_the_ini_fallback_scene(&cpu)) return 42;
    if (!selects_alp1_mission_fields(&cpu)) return 43;

    config.native_interrupts = true;
    am3d::recomp::configure_runtime(config);
    if (!latches_dma_interrupt(&cpu)) return 6;
    if (!registers_exception_hook(&cpu)) return 7;
    if (!starts_vsync_interrupt(&cpu)) return 8;
    if (!sets_interrupt_ack_policy(&cpu)) return 9;
    if (!programs_root_counters(&cpu)) return 22;
    if (!waits_for_vblank_with_the_native_clock(&cpu)) return 23;
    if (!programs_int_rp_queues(&cpu)) return 24;
    if (!removes_bios_cd_handlers(&cpu)) return 10;
    if (!switches_critical_sections(&cpu)) return 11;
    if (!sends_bios_gpu_commands(&cpu)) return 12;
    if (!uploads_dma2_blocks_in_order(&cpu)) return 27;
    if (!completes_a_long_dma2_list(&cpu)) return 34;
    if (!reports_gpu_busy_until_submitted_words_drain(&cpu)) return 38;
    if (!resets_mdec_through_dec_dct_reset(&cpu)) return 28;
    if (!completes_mdec_output_dma(&cpu)) return 29;
    if (!unsets_the_movie_ring(&cpu)) return 30;
    if (!reads_gpu_information(&cpu)) return 13;
    if (!initializes_gte_without_bios_patch(&cpu)) return 14;
    if (!transfers_spu_startup_samples(&cpu)) return 15;
    if (!transfers_spu_dma_blocks(&cpu)) return 31;
    if (!delivers_bios_events(&cpu)) return 16;
    if (!configures_spu_reverb(&cpu)) return 17;
    if (!initializes_card_service(&cpu)) return 18;
    if (!reports_absent_memory_cards(&cpu)) return 26;
    if (!initializes_cd_audio(&cpu)) return 19;
    if (!reads_mounted_cd_status(&cpu)) return 20;
    if (!exchanges_a_digital_pad_packet(&cpu)) return 25;
    if (!exchanges_a_second_digital_pad_packet(&cpu)) return 46;
    if (!applies_host_pad_snapshots()) return 35;
    config.host_paced_vsync = true;
    am3d::recomp::configure_runtime(config);
    if (!consumes_precredited_host_vsyncs(&cpu)) return 36;
    am3d::recomp::configure_runtime(config);
    if (!paces_vblank_from_the_host(&cpu)) return 37;
    config.host_paced_vsync = false;
    am3d::recomp::configure_runtime(config);
    if (argc == 2 && !transfers_mounted_cd_sectors(&cpu, argv[1])) return 21;
    return 0;
}
