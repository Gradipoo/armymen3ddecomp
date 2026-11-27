// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007ab9c.hpp"

namespace am3d::exe {

void call_8007ab9c(std::uint32_t* matrix, std::uint16_t angle_x, std::uint16_t angle_y,
                   std::uint16_t angle_z, Call8007ab9cRot rot) {
    const std::uint16_t x = static_cast<std::uint16_t>(angle_x >> 4);
    const std::uint16_t y = static_cast<std::uint16_t>(angle_y >> 4);
    const std::uint16_t z = static_cast<std::uint16_t>(angle_z >> 4);
    // gap: RotMatrixZYX at 0x8008ccdc. a0 is the shifted angles. a1 is the matrix.
    if (rot != nullptr) {
        rot(x, y, z, matrix);
    }
    if (matrix != nullptr) {
        matrix[5] = 0;
        matrix[6] = 0;
        matrix[7] = 0;
    }
}

}
