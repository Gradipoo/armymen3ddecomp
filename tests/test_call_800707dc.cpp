// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_800707dc.hpp"

#include <cstdint>

int main() {
    std::uint32_t rd2 = 0;
    std::uint32_t rd3 = 0;
    am3d::exe::call_800707dc(0x99432114u, &rd2, &rd3);
    if (rd2 != 0x0860f320u || rd3 != 0x00000420u) {
        return 1;
    }
    return 0;
}
