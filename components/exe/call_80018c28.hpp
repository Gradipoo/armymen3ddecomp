// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

constexpr std::uint32_t kCameraModeWord = 0x8009f820u;
constexpr std::uint32_t kCameraPadHalf = 0x800dd7c8u;

struct GuestMem80018c28 {
    std::uint32_t (*lw)(std::uint32_t address);
    void (*sw)(std::uint32_t address, std::uint32_t value);
    std::uint16_t (*lhu)(std::uint32_t address);
    std::int16_t (*lh)(std::uint32_t address);
};

// Mode-4 split heading from the half at camera +0xe.
// (half << 16 >> 17) + (half << 16 >> 18). Otherwise signed half.
std::int32_t camera_split_y_80018c60(std::uint32_t mode, std::uint16_t half);

// FUN_80018c28. Camera update. Idle pad 0 stores 0 at +0x2c and returns.
// Mode 4 combines the heading half. Kind at +8 selects follow (1),
// target (2), matrix (3), or pad (0). jalr and GTE callees are skipped
// when those pointers are 0. See docs/research/re/call-80018c28.md.
void call_80018c28(std::uint32_t camera, const GuestMem80018c28& mem);

}
