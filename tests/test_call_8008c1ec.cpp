// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8008c1ec.hpp"

int main() {
    const std::uint32_t matrix[5] = {0x02c9f03eu, 0xfd370019u, 0xff73f040u, 0xff700000u, 0x80080ffdu};
    const am3d::exe::Call8008c1ecResult out = am3d::exe::call_8008c1ec(matrix, 0x1c000000u, 0);
    if (out.x != 0x04df || out.y != -7056 || out.z != -252) {
        return 1;
    }
    return 0;
}
