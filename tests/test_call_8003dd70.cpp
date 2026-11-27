// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8003dd70.hpp"
int main() {
    std::uint8_t bytes[0xa0] = {};
    std::uint32_t a1 = 9;
    std::uint32_t a2 = 9;
    am3d::exe::call_8003dd70(0x1000u, bytes, a1, a2);
    if (a1 != 0u || a2 != 0x10a0u) return 1;
    bytes[0x9c] = 1;
    am3d::exe::call_8003dd70(0x1000u, bytes, a1, a2);
    if (a1 != 1u || a2 != 0x10a0u) return 1;
    return 0;
}
