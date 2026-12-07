// SPDX-License-Identifier: GPL-3.0-or-later
#include "spu_mixer.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

using am3d::recomp::detail::SpuMixer;

namespace {

int fail(int code, const char* what) {
    std::fprintf(stderr, "test_spu_mixer: %s\n", what);
    return code;
}

void put_byte(std::vector<std::uint16_t>& ram, std::uint32_t address, std::uint8_t value) {
    std::uint16_t& word = ram[address >> 1];
    word = std::uint16_t((address & 1u) != 0u ? (word & 0x00ffu) | value << 8 : (word & 0xff00u) | value);
}

// One ADPCM block: header (shift, filter), flags, then 28 nibbles.
void put_block(std::vector<std::uint16_t>& ram, std::uint32_t address, std::uint8_t shift_filter,
               std::uint8_t flags, std::uint8_t nibbles) {
    put_byte(ram, address, shift_filter);
    put_byte(ram, address + 1, flags);
    for (std::uint32_t i = 2; i < 16; ++i) put_byte(ram, address + i, nibbles);
}

}  // namespace

int main() {
    std::vector<std::uint16_t> ram(SpuMixer::ram_bytes / 2, 0);
    std::vector<std::uint16_t> regs(0x100, 0);
    // Voice 0 at 0x1000: a silent block, then nibble 7 at shift 0 (sample
    // 0x7000), filter 0, then a block that ends without repeat.
    put_block(ram, 0x1000, 0x00, 0, 0x00);
    put_block(ram, 0x1010, 0x00, 0, 0x77);
    put_block(ram, 0x1020, 0x00, 1, 0x77);
    regs[0] = 0x3fff;   // left volume, fixed mode
    regs[1] = 0x3fff;   // right
    regs[2] = 0x1000;   // one sample per output frame
    regs[3] = 0x1000 / 8;
    regs[4] = 0x000f;   // attack linear, fastest; sustain level 0x8000
    regs[5] = 0x0000;   // sustain linear increase, release linear
    SpuMixer mixer;
    mixer.key_on(1, regs.data());
    std::vector<std::int32_t> out(2 * 100, 0);
    mixer.mix(regs.data(), ram.data(), out.data(), 100);
    // The first 28 frames come from the silent block.
    if (out[0] != 0 || out[2 * 27] != 0) return fail(1, "silent first block");
    // Then full level times 0x7000 times volume 0x7ffe.
    const std::int32_t loud = out[2 * 40];
    if (loud < 0x6f00 || loud > 0x7000 || out[2 * 40 + 1] != loud) return fail(2, "decoded sample at full level");
    // Loop end without repeat stops the voice after the third block.
    if (mixer.active(0) || out[2 * 90] != 0) return fail(3, "loop end without repeat stops");

    // Repeat: the third block loops to the second, which marks loop start.
    put_block(ram, 0x1010, 0x00, 4, 0x77);
    put_block(ram, 0x1020, 0x00, 3, 0x77);
    mixer.key_on(1, regs.data());
    std::vector<std::int32_t> loop(2 * 200, 0);
    mixer.mix(regs.data(), ram.data(), loop.data(), 200);
    if (!mixer.active(0) || loop[2 * 190] < 0x6f00) return fail(4, "loop repeats");

    // Key off releases to silence.
    regs[5] = 0x0005;  // release linear, shift 5
    mixer.key_off(1);
    std::vector<std::int32_t> tail(2 * 4000, 0);
    mixer.mix(regs.data(), ram.data(), tail.data(), 4000);
    if (mixer.active(0) || tail[2 * 3999] != 0 || tail[0] == 0) return fail(5, "release ends the voice");

    // Pitch 0x800 plays each sample for two frames.
    put_block(ram, 0x1000, 0x00, 0, 0x77);
    regs[2] = 0x0800;
    mixer.key_on(1, regs.data());
    std::vector<std::int32_t> slow(2 * 60, 0);
    mixer.mix(regs.data(), ram.data(), slow.data(), 60);
    if (!mixer.active(0)) return fail(6, "half pitch still in the first blocks");
    return 0;
}
