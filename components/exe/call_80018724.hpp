// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
namespace am3d::exe {
struct Call80018724Words {
    std::uint32_t at_18;
    std::uint32_t at_1c;
    std::uint32_t at_20;
    std::uint32_t at_6c;
    std::uint32_t at_70;
    std::uint32_t at_74;
    std::uint32_t at_80;
};
void call_80018724(std::uint16_t& half_at_9a, std::uint16_t half_at_8009f874,
                   Call80018724Words& words);
}
