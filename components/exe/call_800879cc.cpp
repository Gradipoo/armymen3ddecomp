// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_800879cc.hpp"

namespace am3d::exe {

std::uint32_t call_800879cc(std::uint32_t x, std::uint32_t y) {
    const std::uint32_t y_field = (y & 0x7ffu) << 11;
    const std::uint32_t x_field = x & 0x7ffu;
    return y_field | 0xe5000000u | x_field;
}

}
