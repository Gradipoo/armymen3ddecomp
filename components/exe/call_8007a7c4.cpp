// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007a7c4.hpp"

namespace am3d::exe {
namespace {

void store_half(std::uint8_t* address, std::uint32_t value) {
    address[0] = static_cast<std::uint8_t>(value);
    address[1] = static_cast<std::uint8_t>(value >> 8);
}

void store_word(std::uint8_t* address, std::uint32_t value) {
    address[0] = static_cast<std::uint8_t>(value);
    address[1] = static_cast<std::uint8_t>(value >> 8);
    address[2] = static_cast<std::uint8_t>(value >> 16);
    address[3] = static_cast<std::uint8_t>(value >> 24);
}

}

void call_8007a7c4(std::uint8_t* matrix) {
    store_half(matrix + 0, 0x1000u);
    store_half(matrix + 2, 0u);
    store_half(matrix + 4, 0u);
    store_half(matrix + 6, 0u);
    store_half(matrix + 8, 0x1000u);
    store_half(matrix + 10, 0u);
    store_half(matrix + 12, 0u);
    store_half(matrix + 14, 0u);
    store_half(matrix + 16, 0x1000u);
    store_word(matrix + 0x14, 0u);
    store_word(matrix + 0x18, 0u);
    store_word(matrix + 0x1c, 0u);
}

}
