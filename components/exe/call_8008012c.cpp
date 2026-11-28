// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8008012c.hpp"

namespace am3d::exe {

std::int32_t call_8008012c(std::uint32_t address,
                           std::int8_t (*load_byte)(std::uint32_t address)) {
    std::int32_t length = 0;
    if (address == 0u) {
        return 0;
    }
    for (;;) {
        const std::int8_t byte = load_byte(address);
        address += 1u;
        if (byte == 0) {
            return length;
        }
        length += 1;
    }
}

}
