// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007090c.hpp"

namespace am3d::exe {
namespace {

void store_half(std::uint8_t* scratch, int offset, std::uint16_t value) {
    scratch[offset] = static_cast<std::uint8_t>(value);
    scratch[offset + 1] = static_cast<std::uint8_t>(value >> 8);
}

}

// Behavior reference: docs/research/re/call-8007090c.md.
// Three halfword stores from the handler at 0x8007090c.
void call_8007090c(std::uint32_t command, std::uint8_t* scratch) {
    const auto half = static_cast<std::uint16_t>(command >> 8);
    store_half(scratch, 0x8, half);
    store_half(scratch, 0x1c, half);
    store_half(scratch, 0x30, half);
}

}
