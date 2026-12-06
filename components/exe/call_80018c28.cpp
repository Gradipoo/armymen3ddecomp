// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80018c28.hpp"

namespace am3d::exe {

std::int32_t camera_split_y_80018c60(std::uint32_t mode, std::uint16_t half) {
    if (mode != 4u) {
        return static_cast<std::int16_t>(half);
    }
    const std::int32_t shifted = static_cast<std::int32_t>(static_cast<std::uint32_t>(half) << 16);
    return (shifted >> 17) + (shifted >> 18);
}

void call_80018c28(std::uint32_t camera, const GuestMem80018c28& mem) {
    const std::uint32_t mode = mem.lw(kCameraModeWord);
    const std::int32_t split_y = camera_split_y_80018c60(mode, mem.lhu(camera + 0xeu));
    (void)split_y;
    const std::uint32_t kind = mem.lw(camera + 8u);
    if (kind == 1u) {
        const std::uint32_t src = mem.lw(camera + 0xc0u);
        mem.sw(camera + 0x3cu, mem.lw(src + 0x7cu));
        mem.sw(camera + 0x40u, mem.lw(src + 0x80u));
        mem.sw(camera + 0x44u, mem.lw(src + 0x84u));
        mem.sw(camera + 0x30u, mem.lw(src + 0x8cu));
        mem.sw(camera + 0x34u, mem.lw(src + 0x90u));
        mem.sw(camera + 0x38u, mem.lw(src + 0x88u));
        return;
    }
    if (kind == 2u) {
        if (mem.lw(camera + 0x9cu) == 0u) {
            return;
        }
        return;
    }
    if (kind == 3u) {
        return;
    }
    const std::uint16_t pad = mem.lhu(kCameraPadHalf);
    if (pad == 0u) {
        mem.sw(camera + 0x2cu, 0u);
        return;
    }
    if ((pad & 8u) != 0u) {
        mem.sw(camera + 0x2cu, 0u);
        mem.sw(camera + 0x30u, 0xc000u);
        mem.sw(camera + 0x34u, 0u);
        mem.sw(camera + 0x38u, 0u);
        return;
    }
    mem.sw(camera + 0x2cu, mem.lw(camera + 0x2cu) + 1u);
}

}
