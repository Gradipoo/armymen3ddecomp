// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007083c.hpp"

namespace am3d::exe {
namespace {

// Same test as call_8007077c: bit 7 selects ori 0x700, then the byte shifts left by 5.
std::uint32_t gte_byte(std::uint32_t bits) {
    std::uint32_t value = bits & 0xffu;
    if ((value & 0x80u) != 0) {
        value |= 0x700u;
    }
    return value << 5;
}

}

// Behavior reference: docs/research/re/call-8007083c.md.
// Two cop2 writes from the handler at 0x8007083c.
void call_8007083c(std::uint32_t command, std::uint32_t* rd4, std::uint32_t* rd5) {
    const auto shifted = command >> 8;
    const auto x = gte_byte(shifted >> 16);
    const auto y = gte_byte(shifted >> 8);
    *rd4 = (y << 16) | x;
    *rd5 = gte_byte(shifted);
}

}
