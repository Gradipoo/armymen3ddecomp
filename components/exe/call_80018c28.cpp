// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80018c28.hpp"

#include "call_8008acac.hpp"
#include "call_8008ad7c.hpp"

namespace am3d::exe {
namespace {

std::int32_t scaled_trig(std::int32_t trig, std::int32_t step) {
    const std::int64_t product =
        static_cast<std::int64_t>(step) * static_cast<std::int64_t>(trig << 4);
    return static_cast<std::int32_t>(static_cast<std::int32_t>(product) >> 16);
}

void apply_look(std::uint32_t camera, std::int32_t angle, std::int32_t step,
                const GuestMem80018c28& mem) {
    mem.sw(camera + 0x3cu, mem.lw(camera + 0x3cu) - scaled_trig(call_8008acac(angle), step));
    mem.sw(camera + 0x40u, mem.lw(camera + 0x40u) + scaled_trig(call_8008ad7c(angle), step));
}

}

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
    const std::uint32_t held = mem.lw(camera + 0x2cu) + 1u;
    mem.sw(camera + 0x2cu, held);
    const std::int32_t step = held < 0x29u ? 0x100 : 0x400;
    const std::int32_t yaw = 0x16c;
    const std::int32_t lift = 0x80;
    if ((pad & 0x1000u) != 0u) {
        apply_look(camera, static_cast<std::int32_t>(mem.lw(camera + 0x38u)) >> 4, step, mem);
    } else if ((pad & 0x4000u) != 0u) {
        apply_look(camera,
                   static_cast<std::int32_t>((mem.lw(camera + 0x38u) + 0x8000u) & 0xffffu) >> 4,
                   step, mem);
    }
    if ((pad & 0x8000u) != 0u) {
        apply_look(camera, static_cast<std::int32_t>((mem.lw(camera + 0x38u) + 0x4000u) & 0xffffu) >> 4,
                   step, mem);
    } else if ((pad & 0x2000u) != 0u) {
        apply_look(camera, static_cast<std::int32_t>((mem.lw(camera + 0x38u) - 0x4000u) & 0xffffu) >> 4,
                   step, mem);
    }
    if ((pad & 0x800u) != 0u) {
        mem.sw(camera + 0x44u, mem.lw(camera + 0x44u) + static_cast<std::uint32_t>(lift));
    } else if ((pad & 0x200u) != 0u) {
        mem.sw(camera + 0x44u, mem.lw(camera + 0x44u) - static_cast<std::uint32_t>(lift));
    }
    if ((pad & 0x10u) != 0u) {
        mem.sw(camera + 0x30u, (mem.lw(camera + 0x30u) - static_cast<std::uint32_t>(yaw)) & 0xffffu);
    } else if ((pad & 0x40u) != 0u) {
        mem.sw(camera + 0x30u, (mem.lw(camera + 0x30u) + static_cast<std::uint32_t>(yaw)) & 0xffffu);
    }
    if ((pad & 0x80u) != 0u) {
        mem.sw(camera + 0x38u, (mem.lw(camera + 0x38u) + static_cast<std::uint32_t>(yaw)) & 0xffffu);
    } else if ((pad & 0x20u) != 0u) {
        mem.sw(camera + 0x38u, (mem.lw(camera + 0x38u) - static_cast<std::uint32_t>(yaw)) & 0xffffu);
    }
    if ((pad & 0x400u) != 0u) {
        mem.sw(camera + 0x34u, (mem.lw(camera + 0x34u) + static_cast<std::uint32_t>(yaw)) & 0xffffu);
    } else if ((pad & 0x100u) != 0u) {
        mem.sw(camera + 0x34u, (mem.lw(camera + 0x34u) - static_cast<std::uint32_t>(yaw)) & 0xffffu);
    }
}

}
