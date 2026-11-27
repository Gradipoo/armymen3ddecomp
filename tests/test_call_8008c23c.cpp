// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8008c23c.hpp"

int main() {
    const std::uint32_t matrix[5] = {0x02c9f03eu, 0xfd370019u, 0xff73f040u, 0xff700000u, 0x80080ffdu};
    const am3d::exe::Call8008c23cResult out = am3d::exe::call_8008c23c(matrix, 0x1c000000u, 0);
    if (out.x != 0x04df || out.y != static_cast<std::int16_t>(0xe470) ||
        out.z != static_cast<std::int16_t>(0xff04)) {
        return 1;
    }
    return 0;
}
