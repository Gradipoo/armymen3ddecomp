// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80018724.hpp"
namespace am3d::exe {
void call_80018724(std::uint16_t& half_at_9a, std::uint16_t half_at_8009f874,
                   Call80018724Words& words) {
    const std::uint16_t stored =
        static_cast<std::uint16_t>(half_at_9a - half_at_8009f874);
    half_at_9a = stored;
    if (static_cast<std::int16_t>(stored) <= 0) {
        // gap: blez at 0x80018754 compares the sign-extended difference with 0.
        return;
    }
    words.at_6c = words.at_18;
    words.at_70 = words.at_1c;
    words.at_74 = words.at_20;
    words.at_80 = words.at_80 - 0x14u;
    // gap: bne at 0x8001877c compares the updated word at offset 0x80 with 0.
}
}
