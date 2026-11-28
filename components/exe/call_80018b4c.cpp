// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80018b4c.hpp"

namespace am3d::exe {
namespace {

void store_word(std::uint8_t* address, std::uint32_t value) {
    address[0] = static_cast<std::uint8_t>(value);
    address[1] = static_cast<std::uint8_t>(value >> 8);
    address[2] = static_cast<std::uint8_t>(value >> 16);
    address[3] = static_cast<std::uint8_t>(value >> 24);
}

}

std::uint32_t call_80018b4c(std::uint8_t* record, std::uint32_t a1,
                            std::uint32_t a2, std::uint32_t a3) {
    store_word(record + 60, a1);
    store_word(record + 64, a2);
    store_word(record + 68, a3);
    store_word(record + 8, 3u);
    return 3u;
}

}
