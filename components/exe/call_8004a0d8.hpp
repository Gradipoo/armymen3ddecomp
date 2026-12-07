// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// 0x8004a0d8 through 0x8004a114. Adds the signed halves at actor
// offsets 0x19c, 0x19e, and 0x1a0 into +0x18, +0x1c, and +0x20.
// The third sum also adds the word at +0x1a4. The store of the third
// word is in the delay slot of the following branch, so it always runs.
struct Call8004a0d8Result {
    std::uint32_t x = 0;
    std::uint32_t z = 0;
    std::uint32_t third = 0;
};

Call8004a0d8Result call_8004a0d8(std::uint32_t x, std::uint32_t z, std::uint32_t third,
                                 std::int16_t dx, std::int16_t dz, std::int16_t d_third,
                                 std::uint32_t extra);

}
