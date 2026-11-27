// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007ab9c.hpp"

namespace {
std::uint16_t g_x = 1;
std::uint16_t g_y = 1;
std::uint16_t g_z = 1;
std::uint32_t* g_matrix = nullptr;

void record(std::uint16_t x, std::uint16_t y, std::uint16_t z, std::uint32_t* matrix) {
    g_x = x;
    g_y = y;
    g_z = z;
    g_matrix = matrix;
}
}

int main() {
    std::uint32_t matrix[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    am3d::exe::call_8007ab9c(matrix, 0xfa54, 0, 0xb8e4, record);
    if (g_x != 0x0fa5 || g_y != 0 || g_z != 0x0b8e || g_matrix != matrix) {
        return 1;
    }
    if (matrix[5] != 0 || matrix[6] != 0 || matrix[7] != 0) {
        return 2;
    }
    return 0;
}
