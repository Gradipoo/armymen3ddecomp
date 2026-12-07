// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8008ac7c.hpp"

namespace am3d::exe {

std::uint32_t call_8008ac7c(std::uint32_t prim, std::uint32_t enable_bit10, std::uint32_t enable_bit9,
                            std::uint32_t field, void (*store_byte)(std::uint32_t address, std::uint8_t value),
                            void (*store_word)(std::uint32_t address, std::uint32_t value)) {
    store_byte(prim + 3u, 1u);
    std::uint32_t command = 0xe1000000u;
    if (enable_bit9 != 0u) {
        command |= 0x200u;
    }
    std::uint32_t bits = field & 0x9ffu;
    if (enable_bit10 != 0u) {
        bits |= 0x400u;
    }
    const std::uint32_t word = command | bits;
    store_word(prim + 4u, word);
    return word;
}

}
