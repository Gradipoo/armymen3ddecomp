// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_800378b0.hpp"
namespace am3d::exe {
std::uint32_t call_800378b0(std::uint32_t a0) {
    // gap: beq at 0x800378e4 compares the word at a0 plus 0x9c with 0.
    return a0 + 0xa0u;
}
}
