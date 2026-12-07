// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007c2c4.hpp"
namespace am3d::exe {
// gap: Retail loads both operands from the packet buffer state.
std::uint32_t call_8007c2c4(std::uint32_t high, std::uint32_t low) {
    return high - low;
}
}
