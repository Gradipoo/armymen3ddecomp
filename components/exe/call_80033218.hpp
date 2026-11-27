// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// a0, a1, a2, and a3 for the unnamed jalr at 0x80033358. a3 is 0.
using Call80033320Fn = void (*)(std::uint32_t a0, std::uint32_t a1, std::uint32_t a2,
                                std::uint32_t a3);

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
    std::uint32_t word_8;
    std::uint32_t table_address;
    std::uint32_t table_word;
    std::uint32_t name_word;
    int name_compared;
    int name_compare;
    std::uint32_t match_word;
    std::uint32_t match_copy;
    int nonzero_c;
    std::uint32_t link_68;
    std::uint32_t call_a0;
    std::uint32_t call_a1;
    std::uint32_t call_a2;
    std::uint32_t call_a3;
    std::uint32_t call_target;
};

// Saves the entry arguments, sets the index to zero, and compares that zero
// with the signed word at actor offset 0xc. A positive word follows the table
// at actor offset 0x8 and compares the stack word with the word at offset 0x74.
// A zero strcmp result reloads the word at offset 0xc and copies it. A nonzero
// reloaded word calls 0x80010d38, then adds the signed half at offset 0x88 of
// the object named by slot offset 0x68 to the slot word and calls the stand-in
// for the word at offset 0x8c. A word that is not greater than zero, a strcmp
// result that is not zero, and a zero reloaded word leave those paths open.
// linked_bytes is the object named by slot offset 0x68. indirect stands in for
// the word at its offset 0x8c.
Call80033218Prefix call_80033218(std::uint32_t actor, std::uint32_t second, std::uint32_t third,
                                 std::uint32_t fourth, std::uint32_t stack_14, std::uint32_t stack_18,
                                 const std::uint8_t* actor_bytes = nullptr,
                                 const std::uint8_t* slot_bytes = nullptr,
                                 const std::uint8_t* record_bytes = nullptr,
                                 const char* stack_text = nullptr, const char* record_text = nullptr,
                                 const std::uint8_t* linked_bytes = nullptr,
                                 Call80033320Fn indirect = nullptr);

}
