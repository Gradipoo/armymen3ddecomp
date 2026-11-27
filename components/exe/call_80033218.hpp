// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

struct Call80033218Prefix {
    std::uint32_t actor;
    std::uint32_t second;
    std::uint32_t third;
    std::uint32_t fourth;
    std::uint32_t stack_14;
    std::uint32_t stack_18;
    std::uint32_t index;
    std::uint32_t word_c;
    int compared;
    std::uint32_t scaled_index;
};

// Saves the entry arguments, sets the index to zero, and compares that zero
// with the signed word at actor offset 0xc. The beq on that result stays open.
Call80033218Prefix call_80033218(std::uint32_t actor, std::uint32_t second, std::uint32_t third,
                                 std::uint32_t fourth, std::uint32_t stack_14, std::uint32_t stack_18,
                                 const std::uint8_t* actor_bytes = nullptr);

}
