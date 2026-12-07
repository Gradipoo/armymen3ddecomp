// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80028868.hpp"

namespace am3d::exe {

void call_80028868(std::uint32_t first, std::uint32_t second,
                   void (*store_half)(std::uint32_t address, std::uint32_t value)) {
    store_half(0x800d25ecu, first);
    store_half(0x800d25eeu, second);
}

}
