// SPDX-License-Identifier: GPL-3.0-or-later
#include "runtime.hpp"

#include <cstring>

namespace {

constexpr uint32_t translated_entry = 0x80010000;
constexpr uint32_t overridden_entry = 0x80010004;
constexpr uint32_t guest_address = 0x80000100;
constexpr uint32_t clear_otag_r_dma = 0x80087a80;

void read_guest_word(CPU *cpu) {
    cpu->r[2] = am3d_lw(cpu, guest_address);
}

void read_guest_halfword(CPU *cpu) {
    cpu->r[2] = am3d_lhu(cpu, guest_address + 2);
}

am3d::recomp::CompiledFunction lookup(uint32_t address) {
    switch (address) {
    case translated_entry:
    case overridden_entry:
        return read_guest_word;
    case clear_otag_r_dma:
        return read_guest_halfword;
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
    am3d::recomp::configure_runtime(config);
    if (!native_clear_matches_dma(&cpu)) return 3;
    return writes_guest_console(&cpu) ? 0 : 4;
}
