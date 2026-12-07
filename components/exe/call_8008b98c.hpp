// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// 0x8008b98c, ApplyMatrixLV. Multiplies the 3 by 3 short matrix by a
// 32-bit vector. Each component is split into a high half and a low
// 15-bit half. The low half uses the ApplyMatrix multiply. The high
// half uses those same products with no shift, then shifts left by 3.
// No translation is added.
struct Call8008b98cResult {
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t z = 0;
};

Call8008b98cResult call_8008b98c(const std::uint32_t matrix[5], std::uint32_t vx, std::uint32_t vy,
                                 std::uint32_t vz);

}
