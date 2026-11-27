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
    std::uint32_t word_8;
    std::uint32_t table_address;
    std::uint32_t table_word;
    std::uint32_t name_word;
    int name_compared;
    int name_compare;
    std::uint32_t match_word;
    std::uint32_t match_copy;
};

// Saves the entry arguments, sets the index to zero, and compares that zero
// with the signed word at actor offset 0xc. A positive word follows the table
// at actor offset 0x8 and compares the stack word with the word at offset 0x74.
// A zero strcmp result reloads the word at offset 0xc and copies it. The bne
// on that word stays open. A word that is not greater than zero, and a strcmp
// result that is not zero, leave those paths open.
Call80033218Prefix call_80033218(std::uint32_t actor, std::uint32_t second, std::uint32_t third,
                                 std::uint32_t fourth, std::uint32_t stack_14, std::uint32_t stack_18,
                                 const std::uint8_t* actor_bytes = nullptr,
                                 const std::uint8_t* slot_bytes = nullptr,
                                 const std::uint8_t* record_bytes = nullptr,
                                 const char* stack_text = nullptr, const char* record_text = nullptr);

}
