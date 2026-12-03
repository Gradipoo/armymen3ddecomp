// SPDX-License-Identifier: GPL-3.0-or-later
#include "runtime.hpp"

#include <cstring>

namespace {

constexpr uint32_t translated_entry = 0x80010000;
constexpr uint32_t overridden_entry = 0x80010004;
constexpr uint32_t guest_address = 0x80000100;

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
    default:
        return nullptr;
    }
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
    return cpu.r[2] == 0x1234 ? 0 : 2;
}
