// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "call_80010d38.hpp"

namespace am3d::exe {

// Word at 0x68 of the object named by the actor word at 0x1c.
inline constexpr std::size_t kCall80034290Link = 0x68;
// Signed half at 0x88 and word at 0x8c of the object named by that link.
inline constexpr std::size_t kCall80034290Half = 0x88;
inline constexpr std::size_t kCall80034290Target = 0x8c;

// a0, a1, a2, and a3 for the unnamed jalr at 0x800342b4. a3 is 0.
using Call80034290Fn = void (*)(std::uint32_t a0, std::uint32_t a1, std::uint32_t a2,
                                std::uint32_t a3);

struct Call80034210Prefix {
    std::uint32_t actor;
    std::uint32_t world_x;
    std::uint32_t world_z;
    std::uint32_t third;
    std::uint32_t sixth;
    int name_compare;
    std::uint32_t actor_word_1c;
    std::uint32_t greensarge;
    int zero_s2;
    std::uint32_t zero_s2_a0;
    std::uint32_t zero_s2_a1;
    std::uint32_t zero_s2_a2;
    std::uint32_t zero_s2_a3;
    std::uint32_t zero_s2_target;
    std::uint32_t zero_s2_link;
};

// Saves the entry arguments and compares the name word with greensarge1.
// Both sides load the word at actor offset 0x1c and call 0x80010d38.
// A zero compare passes the greensarge address. A nonzero compare passes the
// name pointer. sixth is s2. Zero runs the loads at 0x80034290 and the jalr.
// A nonzero sixth leaves 0x80034284 open.
// linked_bytes is the object at the actor word. table_bytes is the object at
// its word 0x68. indirect stands in for the word at table offset 0x8c.
Call80034210Prefix call_80034210(std::uint32_t actor, std::uint32_t world_x, std::uint32_t world_z,
                                 std::uint32_t third, const char* name, std::uint32_t sixth,
                                 const std::uint8_t* actor_bytes = nullptr,
                                 Call80010d74Fn greensarge_side = nullptr,
                                 const std::uint8_t* linked_bytes = nullptr,
                                 const std::uint8_t* table_bytes = nullptr,
                                 Call80034290Fn indirect = nullptr);

}
