// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007afa0.hpp"

namespace am3d::exe {
namespace {

std::uint32_t load_word(const std::uint8_t* address) {
    return static_cast<std::uint32_t>(address[0]) |
           (static_cast<std::uint32_t>(address[1]) << 8) |
           (static_cast<std::uint32_t>(address[2]) << 16) |
           (static_cast<std::uint32_t>(address[3]) << 24);
}

void store_word(std::uint8_t* address, std::uint32_t value) {
    address[0] = static_cast<std::uint8_t>(value);
    address[1] = static_cast<std::uint8_t>(value >> 8);
    address[2] = static_cast<std::uint8_t>(value >> 16);
    address[3] = static_cast<std::uint8_t>(value >> 24);
}

}

void call_8007afa0(std::uint8_t* left, std::uint8_t* right, std::uint8_t* out,
                   void (*mul_matrix0)(std::uint8_t* left, std::uint8_t* right, std::uint8_t* out),
                   void (*apply_matrix_lv)(std::uint8_t* matrix, std::uint8_t* in_vector,
                                           std::uint8_t* out_vector)) {
    mul_matrix0(left, right, out);
    apply_matrix_lv(left, right + 0x14, out + 0x14);
    store_word(out + 0x14, load_word(out + 0x14) + load_word(left + 0x14));
    store_word(out + 0x18, load_word(out + 0x18) + load_word(left + 0x18));
    store_word(out + 0x1c, load_word(out + 0x1c) + load_word(left + 0x1c));
}

}
