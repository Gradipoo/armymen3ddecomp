// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80064464.hpp"

namespace am3d::exe {

std::uint32_t call_80064464(const std::uint8_t* record) {
    return static_cast<std::uint32_t>(record[20]) |
           (static_cast<std::uint32_t>(record[21]) << 8) |
           (static_cast<std::uint32_t>(record[22]) << 16) |
           (static_cast<std::uint32_t>(record[23]) << 24);
}

}
