// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80065130.hpp"

#include <cstdint>

int main() {
    std::uint32_t index = 2u;
    std::uint32_t stack = 0u;
    am3d::exe::call_80065130(index, stack, 4u);
    if (index != 8u || stack != 4u) {
        return 1;
    }
    am3d::exe::call_80065130(index, stack, 2u);
    if (index != 14u || stack != 6u) {
        return 2;
    }
    return 0;
}