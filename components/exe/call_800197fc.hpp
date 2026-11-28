// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// 0x800197fc through 0x8001984c. Each word moves one quarter of the way
// from its current value toward the stack goal. The shift is arithmetic.
struct Call800197fcResult {
    std::uint32_t at_64 = 0;
    std::uint32_t at_68 = 0;
    std::uint32_t at_6c = 0;
};

Call800197fcResult call_800197fc(std::uint32_t at_64, std::uint32_t at_68, std::uint32_t at_6c,
                                 std::uint32_t goal_60, std::uint32_t goal_64,
                                 std::uint32_t goal_68);

}
