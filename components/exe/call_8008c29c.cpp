// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8008c29c.hpp"

namespace am3d::exe {

std::uint32_t* call_8008c29c(std::uint32_t* matrix, const std::uint32_t* vec) {
    matrix[5] = vec[0];
    matrix[6] = vec[1];
    matrix[7] = vec[2];
    return matrix;
}

}
