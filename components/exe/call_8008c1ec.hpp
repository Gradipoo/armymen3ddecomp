// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// 0x8008c1ec, ApplyMatrix. Same multiply as ApplyMatrixSV, stored as
// three 32-bit words instead of three signed halves.
struct Call8008c1ecResult {
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t z = 0;
};

Call8008c1ecResult call_8008c1ec(const std::uint32_t matrix[5], std::uint32_t vxvy,
                                 std::uint32_t vzpad);

}
