// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// 0x80019074 through 0x800190b4. Adds three signed halves to the words at
// offsets 0x3c, 0x40, and 0x44, and stores the sums at 0x64, 0x68, and 0x6c.
struct Call80019074Result {
    std::uint32_t at_64 = 0;
    std::uint32_t at_68 = 0;
    std::uint32_t at_6c = 0;
    std::uint32_t x_delta = 0;
};

Call80019074Result call_80019074(std::uint32_t base_3c, std::uint32_t base_40,
                                 std::uint32_t base_44, std::int16_t dx, std::int16_t dy,
                                 std::int16_t dz);

}
