// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// 0x8007ab9c. Shifts three angles right by 4 and calls RotMatrixZYX.
// The callback receives the shifted angles and the matrix pointer.
// After it returns, the three translation words at matrix+20 are zero.
using Call8007ab9cRot = void (*)(std::uint16_t x, std::uint16_t y, std::uint16_t z, std::uint32_t* matrix);

void call_8007ab9c(std::uint32_t* matrix, std::uint16_t angle_x, std::uint16_t angle_y,
                   std::uint16_t angle_z, Call8007ab9cRot rot);

}
