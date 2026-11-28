// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007fcf8.hpp"

namespace am3d::exe {

std::uint32_t call_8007fcf8(std::uint32_t channel, std::uint32_t (*load_word)(std::uint32_t address),
                            std::uint16_t (*load_half)(std::uint32_t address)) {
    const std::uint32_t slot = channel & 0xffffu;
    if (static_cast<std::int32_t>(slot) >= 3) {
        return 0u;
    }
    const std::uint32_t table = load_word(0x800b5e3cu);
    return load_half(table + (slot << 4));
}

}
