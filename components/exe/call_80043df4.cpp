// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80043df4.hpp"

namespace am3d::exe {

std::int32_t turn_word_80043df4(std::uint16_t pad_half, std::int8_t stick) {
    if ((pad_half & 0x80u) != 0u) {
        return -128;
    }
    if ((pad_half & 0x20u) != 0u) {
        return 127;
    }
    return stick;
}

}
