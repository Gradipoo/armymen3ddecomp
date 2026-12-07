// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_800707dc.hpp"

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

// Behavior reference: docs/research/re/call-800707dc.md.
// Two cop2 writes from the handler at 0x800707dc.
void call_800707dc(std::uint32_t command, std::uint32_t* rd2, std::uint32_t* rd3) {
    const auto shifted = command >> 8;
    const auto x = gte_byte(shifted >> 16);
    const auto y = gte_byte(shifted >> 8);
    *rd2 = (y << 16) | x;
    *rd3 = gte_byte(shifted);
}

}
