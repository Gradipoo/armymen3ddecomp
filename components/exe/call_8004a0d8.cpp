// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8004a0d8.hpp"

namespace am3d::exe {

Call8004a0d8Result call_8004a0d8(std::uint32_t x, std::uint32_t z, std::uint32_t third,
                                 std::int16_t dx, std::int16_t dz, std::int16_t d_third,
                                 std::uint32_t extra) {
    Call8004a0d8Result out;
    out.x = x + static_cast<std::uint32_t>(static_cast<std::int32_t>(dx));
    out.z = z + static_cast<std::uint32_t>(static_cast<std::int32_t>(dz));
    out.third = third + static_cast<std::uint32_t>(static_cast<std::int32_t>(d_third)) + extra;
    return out;
}

}
