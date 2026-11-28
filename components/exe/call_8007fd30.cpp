// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007fd30.hpp"

namespace am3d::exe {

std::uint32_t call_8007fd30(std::uint32_t channel,
                            std::uint32_t (*load_word)(std::uint32_t address),
                            void (*store_word)(std::uint32_t address, std::uint32_t value)) {
    const std::uint32_t index = channel & 0xffffu;
    const std::uint32_t slot = index << 2;
    const std::uint32_t table = load_word(0x800b5e38u);
    const std::uint32_t mask = load_word(0x800b5e40u + slot);
    const std::uint32_t flags = load_word(table + 4u);
    store_word(table + 4u, flags | mask);
    return index < 3u ? 1u : 0u;
}

}
