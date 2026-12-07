// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace am3d::recomp::detail {

// Host rendering of the 24 SPU voices, from the public hardware
// description (psx-spx, Sound Processing Unit). Output only: it reads the
// register file and sound RAM the guest wrote and never writes them, so
// what the game reads back does not change. One output frame is one SPU
// sample at 44,100 Hz.
//
// regs is the SPU register file from 0x1f801c00 as halfwords. ram is the
// 512 KiB of sound RAM as halfwords.
class SpuMixer {
public:
    static constexpr unsigned voices = 24;
    static constexpr std::size_t ram_bytes = 512 * 1024;

    // Key on latches the start address and starts the attack. Key off
    // starts the release. Each bit is one voice, as in the KON and KOFF
    // registers.
    void key_on(std::uint32_t mask, const std::uint16_t* regs);
    void key_off(std::uint32_t mask);
    // Adds count stereo frames of every voice into mix, left then right.
    void mix(const std::uint16_t* regs, const std::uint16_t* ram, std::int32_t* mix, std::size_t count);
    // Envelope level of one voice, 0 to 0x7fff. For tests.
    std::int32_t level(unsigned voice) const { return voices_[voice].level; }
    bool active(unsigned voice) const { return voices_[voice].phase != Phase::off; }

private:
    enum class Phase : std::uint8_t { off, attack, decay, sustain, release };
    struct Voice {
        Phase phase = Phase::off;
        std::uint32_t address = 0;  // byte address of the current block
        std::uint32_t repeat = 0;   // byte address the loop end jumps to
        std::uint32_t counter = 0;  // pitch counter, 12 fraction bits
        std::array<std::int16_t, 28> block{};
        std::int16_t older = 0, old = 0;  // decoder history
        std::int16_t previous = 0;        // last sample, for interpolation
        bool decoded = false;
        std::uint8_t flags = 0;
        std::int32_t level = 0;
        std::int32_t wait = 0;  // samples until the next envelope step
    };
    void decode(Voice& voice, const std::uint16_t* ram);
    void step_envelope(Voice& voice, const std::uint16_t* regs, unsigned index);

    std::array<Voice, voices> voices_{};
};

}  // namespace am3d::recomp::detail
