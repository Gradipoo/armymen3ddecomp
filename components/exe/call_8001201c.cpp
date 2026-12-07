// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8001201c.hpp"

namespace am3d::exe {

std::uint16_t call_8001201c(std::int16_t half, std::int32_t quotient, std::uint16_t current) {
    const std::int64_t product =
        static_cast<std::int64_t>(half) * static_cast<std::int64_t>(quotient);
    const std::int32_t shifted = static_cast<std::int32_t>(product) >> 16;
    const std::uint32_t sum = static_cast<std::uint32_t>(shifted) + current;
    return static_cast<std::uint16_t>(sum);
}

}
