// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_800288f8.hpp"

namespace am3d::exe {

void call_800288f8(std::uint32_t first, std::uint32_t second,
                   void (*store_word)(std::uint32_t address, std::uint32_t value)) {
    store_word(0x800d26a0u, first);
    store_word(0x800d26a4u, second);
}

}
