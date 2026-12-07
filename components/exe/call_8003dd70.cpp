// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8003dd70.hpp"
namespace am3d::exe {
void call_8003dd70(std::uint32_t a0, std::uint8_t const* bytes, std::uint32_t& a1, std::uint32_t& a2) {
    a1 = std::uint32_t(bytes[0x9c]) | (std::uint32_t(bytes[0x9d]) << 8) |
         (std::uint32_t(bytes[0x9e]) << 16) | (std::uint32_t(bytes[0x9f]) << 24);
    a2 = a0 + 0xa0u;
    // gap: beq at 0x8003dda4 compares a1 with 0.
}
}
