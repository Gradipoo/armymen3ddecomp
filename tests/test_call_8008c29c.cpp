// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8008c29c.hpp"
int main() {
    const std::uint32_t src[3] = {1, 2, 3};
    std::uint32_t dest[8] = {};
    if (am3d::exe::call_8008c29c(dest, src) != dest) return 1;
    if (dest[5] != 1u || dest[6] != 2u || dest[7] != 3u) return 2;
    for (int i = 0; i < 5; ++i) {
        if (dest[i] != 0u) return 3;
    }
    return 0;
}
