// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80028838.hpp"

namespace am3d::exe {

void call_80028838(void (*store_word)(std::uint32_t address, std::uint32_t value)) {
    store_word(0x800d268cu, 0u);
    store_word(0x800d2690u, 0u);
}

}
