// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8008b98c.hpp"

int main() {
    const std::uint32_t matrix[5] = {0x02c9f03eu, 0xfd370019u, 0xff73f040u, 0xff700000u, 0x80080ffdu};
    const am3d::exe::Call8008b98cResult short_vector =
        am3d::exe::call_8008b98c(matrix, 0, 0x1c00u, 0);
    if (short_vector.x != 1247 || short_vector.y != -7056 || short_vector.z != -252) {
        return 1;
    }
    const am3d::exe::Call8008b98cResult long_vector =
        am3d::exe::call_8008b98c(matrix, 1048676u, 0xfff00000u, 100u);
    if (long_vector.x != -1215330 || long_vector.y != 849643 || long_vector.z != 36963) {
        return 1;
    }
    const am3d::exe::Call8008b98cResult wide_vector =
        am3d::exe::call_8008b98c(matrix, 0x7fffffffu, 0, 0);
    if (wide_vector.x != 0 || wide_vector.y != 0 || wide_vector.z != 0) {
        return 1;
    }
    return 0;
}
