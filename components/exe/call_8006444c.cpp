// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8006444c.hpp"

namespace am3d::exe {

std::uint32_t call_8006444c(const std::uint8_t* record) {
    return static_cast<std::uint32_t>(record[8]) |
           (static_cast<std::uint32_t>(record[9]) << 8) |
           (static_cast<std::uint32_t>(record[10]) << 16) |
           (static_cast<std::uint32_t>(record[11]) << 24);
}

}
