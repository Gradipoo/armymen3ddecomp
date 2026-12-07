// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80082efc.hpp"

namespace am3d::exe {

std::uint32_t call_80082efc(const std::uint8_t* volume,
                            std::uint32_t (*load_word)(std::uint32_t address),
                            void (*store_byte)(std::uint32_t address, std::uint32_t value)) {
    store_byte(load_word(0x800b6274u), 2u);
    store_byte(load_word(0x800b627cu), volume[0]);
    store_byte(load_word(0x800b6280u), volume[1]);
    store_byte(load_word(0x800b6274u), 3u);
    store_byte(load_word(0x800b6278u), volume[2]);
    store_byte(load_word(0x800b627cu), volume[3]);
    store_byte(load_word(0x800b6280u), 0x20u);
    return 0u;
}

}
