// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80081e24.hpp"

#include "call_80082efc.hpp"

namespace am3d::exe {

std::uint32_t call_80081e24(const std::uint8_t* volume,
                            std::uint32_t (*load_word)(std::uint32_t address),
                            void (*store_byte)(std::uint32_t address, std::uint32_t value)) {
    call_80082efc(volume, load_word, store_byte);
    return 1u;
}

}
