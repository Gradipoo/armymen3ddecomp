// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80064470.hpp"

namespace am3d::exe {

std::uint32_t call_80064470(const std::uint8_t* record) {
    return static_cast<std::uint32_t>(record[16]) |
           (static_cast<std::uint32_t>(record[17]) << 8) |
           (static_cast<std::uint32_t>(record[18]) << 16) |
           (static_cast<std::uint32_t>(record[19]) << 24);
}

}
