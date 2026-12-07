// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_800361d0.hpp"

namespace am3d::exe {

void call_800361d0(std::uint32_t base,
                   std::uint32_t (*load_word)(std::uint32_t address),
                   void (*store_word)(std::uint32_t address, std::uint32_t value)) {
    std::int32_t count = static_cast<std::int32_t>(load_word(base + 0x30u));
    if (count <= 0) {
        load_word(base + 0x30u);
        return;
    }
    std::int32_t index = 0;
    std::uint32_t cursor = base;
    do {
        const std::uint32_t slot = load_word(cursor + 0x20u);
        store_word(slot + 0x78u, 2u);
        count = static_cast<std::int32_t>(load_word(base + 0x30u));
        index += 1;
        cursor += 4u;
    } while (index < count);
    load_word(base + 0x30u);
}

}
