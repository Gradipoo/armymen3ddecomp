// SPDX-License-Identifier: GPL-3.0-or-later
// Not retail-checked. Selector 1 jumps into the selector 0 tail.
#include "call_80032bec.hpp"

namespace am3d::exe {

void call_80032bec(std::uint32_t record,
                   std::uint32_t mode,
                   void (*store_byte)(std::uint32_t address, std::uint8_t value)) {
    std::uint8_t byte4 = 0xffu;
    std::uint8_t byte5 = 0u;
    std::uint8_t byte6 = 0u;
    if (mode == 0u) {
        byte4 = 0u;
        byte5 = 0xffu;
    } else if (mode == 1u) {
        byte5 = 0xffu;
    } else if (mode == 2u) {
        byte4 = 0u;
        byte6 = 0xffu;
    } else if (mode == 3u) {
        byte5 = 0xffu;
        byte6 = 0xffu;
    }
    store_byte(record + 4u, byte4);
    store_byte(record + 5u, byte5);
    store_byte(record + 6u, byte6);
}

}
