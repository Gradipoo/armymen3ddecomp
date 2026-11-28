// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80081fcc.hpp"

namespace am3d::exe {
namespace {

std::uint32_t bcd_byte(std::uint8_t value) {
    const std::uint32_t high = value >> 4;
    const std::uint32_t low = value & 0x0fu;
    return high * 10u + low;
}

}

std::uint32_t call_80081fcc(const std::uint8_t* position) {
    const std::uint32_t minute = bcd_byte(position[0]);
    const std::uint32_t second = bcd_byte(position[1]);
    const std::uint32_t sector = bcd_byte(position[2]);
    const std::uint32_t linear = (minute * 60u + second) * 75u + sector;
    return linear - 150u;
}

}
