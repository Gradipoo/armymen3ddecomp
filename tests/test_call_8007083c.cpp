// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007083c.hpp"

#include <cstdint>

int main() {
    std::uint32_t rd4 = 0;
    std::uint32_t rd5 = 0;
    am3d::exe::call_8007083c(0xab2a5518u, &rd4, &rd5);
    if (rd4 != 0x0540f560u || rd5 != 0x00000aa0u) {
        return 1;
    }
    return 0;
}
