// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// 0x8008c23c, ApplyMatrixSV. Multiplies the 3 by 3 short matrix by the
// short vector and shifts each sum right by 12. No translation is added.
struct Call8008c23cResult {
    std::int16_t x = 0;
    std::int16_t y = 0;
    std::int16_t z = 0;
};

Call8008c23cResult call_8008c23c(const std::uint32_t matrix[5], std::uint32_t vxvy,
                                 std::uint32_t vzpad);

}
