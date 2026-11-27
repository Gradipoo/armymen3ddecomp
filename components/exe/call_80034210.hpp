// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

struct Call80034210Prefix {
    std::uint32_t actor;
    std::uint32_t world_x;
    std::uint32_t world_z;
    std::uint32_t third;
    std::uint32_t sixth;
    int name_compare;
};

// Saves the entry arguments and compares the name word with greensarge1.
// The branch on that compare stays open.
Call80034210Prefix call_80034210(std::uint32_t actor, std::uint32_t world_x, std::uint32_t world_z,
                                 std::uint32_t third, const char* name, std::uint32_t sixth);

}
