// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80019074.hpp"

namespace am3d::exe {

Call80019074Result call_80019074(std::uint32_t base_3c, std::uint32_t base_40,
                                 std::uint32_t base_44, std::int16_t dx, std::int16_t dy,
                                 std::int16_t dz) {
    Call80019074Result out;
    out.at_64 = base_3c + static_cast<std::uint32_t>(static_cast<std::int32_t>(dx));
    out.at_68 = base_40 + static_cast<std::uint32_t>(static_cast<std::int32_t>(dy));
    out.at_6c = base_44 + static_cast<std::uint32_t>(static_cast<std::int32_t>(dz));
    out.x_delta = out.at_64 - base_3c;
    return out;
}

}
