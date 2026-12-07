// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8001a364.hpp"

namespace am3d::exe {

void call_8001a364(std::uint32_t dest, std::uint32_t src,
                   std::uint16_t (*load_half)(std::uint32_t address),
                   void (*store_half)(std::uint32_t address, std::uint16_t value)) {
    dest += 160u;
    std::int32_t remaining = 15;
    do {
        const std::uint16_t value = load_half(src);
        src += 2u;
        remaining -= 1;
        store_half(dest, value);
        dest += 2u;
    } while (remaining != -1);
}

}
