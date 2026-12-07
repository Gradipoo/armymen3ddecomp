// SPDX-License-Identifier: GPL-3.0-or-later
#include "spu_mixer.hpp"

#include <algorithm>

namespace am3d::recomp::detail {
namespace {

// Voice registers, halfword index from the voice base (voice * 8).
constexpr unsigned volume_left = 0, volume_right = 1, pitch = 2, start = 3, adsr_low = 4, adsr_high = 5,
                   repeat_address = 7;

constexpr std::uint32_t block_bytes = 16;
constexpr std::uint32_t block_samples = 28;
constexpr std::int32_t level_max = 0x7fff;

// ADPCM prediction filters, in 64ths. psx-spx, SPU ADPCM.
constexpr std::int32_t filter_old[5] = {0, 60, 115, 98, 122};
constexpr std::int32_t filter_older[5] = {0, 0, -52, -55, -60};

// Block header flags.
constexpr std::uint8_t loop_end = 1, loop_repeat = 2, loop_start = 4;

std::uint8_t ram_byte(const std::uint16_t* ram, std::uint32_t address) {
    address &= SpuMixer::ram_bytes - 1;
    return std::uint8_t(ram[address >> 1] >> ((address & 1u) * 8u));
}

std::int16_t clamp16(std::int32_t value) { return std::int16_t(std::clamp(value, -32768, 32767)); }

// A volume register in fixed mode holds volume / 2 in bits 14 to 0.
std::int32_t fixed_volume(std::uint16_t value) {
    if ((value & 0x8000u) != 0u) return 0;  // gap: volume sweep is not rendered
    return std::int16_t(std::uint16_t(value << 1u));
}

struct EnvelopeStep {
    bool exponential, decrease;
    unsigned shift;
    std::int32_t step;
};

}  // namespace

void SpuMixer::key_on(std::uint32_t mask, const std::uint16_t* regs) {
    for (unsigned index = 0; index < voices; ++index) {
        if ((mask >> index & 1u) == 0u) continue;
        Voice& voice = voices_[index];
        const std::uint16_t* r = regs + index * 8u;
        voice = Voice{};
        voice.phase = Phase::attack;
        voice.address = std::uint32_t(r[start]) * 8u;
        voice.repeat = std::uint32_t(r[repeat_address]) * 8u;
    }
}

void SpuMixer::key_off(std::uint32_t mask) {
    for (unsigned index = 0; index < voices; ++index) {
        if ((mask >> index & 1u) == 0u) continue;
        Voice& voice = voices_[index];
        if (voice.phase != Phase::off) {
            voice.phase = Phase::release;
            voice.wait = 0;
        }
    }
}

void SpuMixer::decode(Voice& voice, const std::uint16_t* ram) {
    const std::uint8_t header = ram_byte(ram, voice.address);
    voice.flags = ram_byte(ram, voice.address + 1u);
    unsigned shift = header & 0x0fu;
    if (shift > 12u) shift = 9u;  // psx-spx: shift 13 to 15 act as 9
    const unsigned filter = std::min<unsigned>((header >> 4u) & 7u, 4u);
    if ((voice.flags & loop_start) != 0u) voice.repeat = voice.address;
    for (std::uint32_t index = 0; index < block_samples; ++index) {
        const std::uint8_t byte = ram_byte(ram, voice.address + 2u + index / 2u);
        const std::uint16_t nibble = (index & 1u) != 0u ? byte >> 4u : byte & 0x0fu;
        std::int32_t sample = std::int16_t(std::uint16_t(nibble << 12u)) >> shift;
        sample += (voice.old * filter_old[filter] + voice.older * filter_older[filter] + 32) >> 6;
        voice.older = voice.old;
        voice.old = clamp16(sample);
        voice.block[index] = voice.old;
    }
    voice.decoded = true;
}

// One sample of the ADSR envelope. psx-spx, SPU ADSR: every
// 1 << max(0, shift - 11) samples the level moves by
// step << max(0, 11 - shift). An exponential increase above 0x6000 waits
// four times as long. An exponential decrease scales the step by the
// level.
void SpuMixer::step_envelope(Voice& voice, const std::uint16_t* regs, unsigned index) {
    const std::uint16_t low = regs[index * 8u + adsr_low];
    const std::uint16_t high = regs[index * 8u + adsr_high];
    const std::int32_t sustain_level = std::int32_t((low & 0x0fu) + 1u) * 0x800;
    if (voice.phase == Phase::attack && voice.level >= level_max) voice.phase = Phase::decay;
    if (voice.phase == Phase::decay && voice.level <= sustain_level) voice.phase = Phase::sustain;
    EnvelopeStep e{};
    switch (voice.phase) {
    case Phase::attack:
        e = {(low & 0x8000u) != 0u, false, (low >> 10u) & 0x1fu, 7 - std::int32_t((low >> 8u) & 3u)};
        break;
    case Phase::decay: e = {true, true, (low >> 4u) & 0x0fu, -8}; break;
    case Phase::sustain: {
        const bool decrease = (high & 0x4000u) != 0u;
        const std::int32_t rate = std::int32_t((high >> 6u) & 3u);
        e = {(high & 0x8000u) != 0u, decrease, (high >> 8u) & 0x1fu, decrease ? -8 + rate : 7 - rate};
        break;
    }
    case Phase::release: e = {(high & 0x20u) != 0u, true, high & 0x1fu, -8}; break;
    case Phase::off: return;
    }
    if (voice.wait > 0) {
        --voice.wait;
        return;
    }
    std::int32_t wait = 1 << std::max(0, int(e.shift) - 11);
    std::int32_t step = e.step * (1 << std::max(0, 11 - int(e.shift)));
    if (e.exponential && !e.decrease && voice.level > 0x6000) wait *= 4;
    if (e.exponential && e.decrease) step = step * voice.level >> 15;
    voice.level = std::clamp(voice.level + step, 0, level_max);
    voice.wait = wait - 1;
    if (voice.phase == Phase::release && voice.level == 0) voice.phase = Phase::off;
}

void SpuMixer::mix(const std::uint16_t* regs, const std::uint16_t* ram, std::int32_t* mix, std::size_t count) {
    for (unsigned index = 0; index < voices; ++index) {
        Voice& voice = voices_[index];
        if (voice.phase == Phase::off) continue;
        const std::uint16_t* r = regs + index * 8u;
        const std::int32_t left = fixed_volume(r[volume_left]);
        const std::int32_t right = fixed_volume(r[volume_right]);
        const std::uint32_t step = std::min<std::uint32_t>(r[pitch], 0x4000u);
        for (std::size_t frame = 0; frame < count && voice.phase != Phase::off; ++frame) {
            if (!voice.decoded) decode(voice, ram);
            const std::uint32_t position = voice.counter >> 12u;
            const std::int32_t fraction = std::int32_t(voice.counter & 0xfffu);
            const std::int32_t current = voice.block[position];
            const std::int32_t before = position > 0 ? voice.block[position - 1u] : voice.previous;
            const std::int32_t sample = before + ((current - before) * fraction >> 12);
            step_envelope(voice, regs, index);
            const std::int32_t out = sample * voice.level >> 15;
            mix[frame * 2u] += out * left >> 15;
            mix[frame * 2u + 1u] += out * right >> 15;
            voice.counter += step;
            while (voice.counter >= block_samples << 12u && voice.phase != Phase::off) {
                voice.counter -= block_samples << 12u;
                voice.previous = voice.block[block_samples - 1u];
                if ((voice.flags & loop_end) != 0u) {
                    voice.address = voice.repeat;
                    // A loop end without repeat ends the sound at once.
                    if ((voice.flags & loop_repeat) == 0u) {
                        voice.phase = Phase::off;
                        voice.level = 0;
                    }
                } else {
                    voice.address = (voice.address + block_bytes) & (ram_bytes - 1u);
                }
                decode(voice, ram);
            }
        }
    }
}

}  // namespace am3d::recomp::detail
