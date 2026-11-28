// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007c35c.hpp"

namespace am3d::exe {

std::uint32_t call_8007c35c(std::uint32_t& word_at_gp_plus_56) {
    const std::uint32_t word = word_at_gp_plus_56;
    std::uint32_t mixed = (word >> 1) | (word << 31);
    mixed ^= word;
    word_at_gp_plus_56 = word - mixed;
    return word_at_gp_plus_56;
}

}
