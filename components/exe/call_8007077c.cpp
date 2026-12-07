// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007077c.hpp"

namespace am3d::exe {
namespace {

std::uint32_t gte_byte(std::uint32_t bits) {
    std::uint32_t value = bits & 0xffu;
    if ((value & 0x80u) != 0) {
        value |= 0x700u;
    }
    return value << 5;
}

}

// Behavior reference: docs/research/re/call-8007077c.md.
// Two cop2 writes from the handler at 0x8007077c.
void call_8007077c(std::uint32_t command, std::uint32_t* vxy0, std::uint32_t* vz0) {
    const auto shifted = command >> 8;
    const auto x = gte_byte(shifted >> 16);
    const auto y = gte_byte(shifted >> 8);
    *vxy0 = (y << 16) | x;
    *vz0 = gte_byte(shifted);
}

}
