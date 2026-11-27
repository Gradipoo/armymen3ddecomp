// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

#include "call_80010d38.hpp"

namespace am3d::exe {

struct Call80034210Prefix {
    std::uint32_t actor;
    std::uint32_t world_x;
    std::uint32_t world_z;
    std::uint32_t third;
    std::uint32_t sixth;
    int name_compare;
    std::uint32_t actor_word_1c;
    std::uint32_t greensarge;
};

// Saves the entry arguments and compares the name word with greensarge1.
// Both sides load the word at actor offset 0x1c and call 0x80010d38.
// A zero compare passes the greensarge address. A nonzero compare passes the
// name pointer. The beq on the next stack word stays open.
Call80034210Prefix call_80034210(std::uint32_t actor, std::uint32_t world_x, std::uint32_t world_z,
                                 std::uint32_t third, const char* name, std::uint32_t sixth,
                                 const std::uint8_t* actor_bytes = nullptr,
                                 Call80010d74Fn greensarge_side = nullptr);

}
