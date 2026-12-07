// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_800197fc.hpp"

namespace am3d::exe {
namespace {

std::uint32_t quarter(std::uint32_t current, std::uint32_t goal) {
    const std::uint32_t delta = goal - current;
    const std::uint32_t shifted =
        (delta & 0x80000000u) != 0u ? static_cast<std::uint32_t>(~(~delta >> 2)) : (delta >> 2);
    return current + shifted;
}

}

Call800197fcResult call_800197fc(std::uint32_t at_64, std::uint32_t at_68, std::uint32_t at_6c,
                                 std::uint32_t goal_60, std::uint32_t goal_64,
                                 std::uint32_t goal_68) {
    Call800197fcResult out;
    out.at_64 = quarter(at_64, goal_60);
    out.at_68 = quarter(at_68, goal_64);
    out.at_6c = quarter(at_6c, goal_68);
    return out;
}

}
