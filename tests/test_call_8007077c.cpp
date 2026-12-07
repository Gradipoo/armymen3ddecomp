// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007077c.hpp"

#include <cstdint>

int main() {
    std::uint32_t vxy0 = 0;
    std::uint32_t vz0 = 0;
    am3d::exe::call_8007077c(0xabd65410u, &vxy0, &vz0);
    if (vxy0 != 0xfac0f560u || vz0 != 0x00000a80u) {
        return 1;
    }
    return 0;
}
