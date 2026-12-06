// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80018aec.hpp"

#include <cstdint>
#include <map>

namespace {

std::map<std::uint32_t, std::uint8_t> bytes;

void store_word(std::uint32_t address, std::uint32_t value) {
    for (int i = 0; i < 4; ++i) {
        bytes[address + static_cast<std::uint32_t>(i)] =
            static_cast<std::uint8_t>(value >> (8 * i));
    }
}

void store_half(std::uint32_t address, std::uint16_t value) {
    bytes[address] = static_cast<std::uint8_t>(value);
    bytes[address + 1u] = static_cast<std::uint8_t>(value >> 8);
}

std::uint32_t load_word(std::uint32_t address) {
    std::uint32_t value = 0;
    for (int i = 0; i < 4; ++i) {
        value |= static_cast<std::uint32_t>(bytes[address + static_cast<std::uint32_t>(i)])
                 << (8 * i);
    }
    return value;
}

std::uint16_t load_half(std::uint32_t address) {
    return static_cast<std::uint16_t>(bytes[address] |
                                      (static_cast<std::uint16_t>(bytes[address + 1u]) << 8));
}

}

int main() {
    const std::uint32_t record = 0x80020000u;
    const std::uint32_t entry = am3d::exe::kClipTable8009e948 + 24u;
    store_word(entry, 0x11223344u);
    store_half(entry + 4u, 0x5566u);
    store_half(entry + 8u, 0x7788u);
    store_half(entry + 0xcu, 0x99aau);
    store_half(entry + 0x10u, 0xbbccu);
    am3d::exe::call_80018aec(record, 1u, load_word, load_half, store_word, store_half);
    if (load_half(record + 0xcu) != 1u) {
        return 1;
    }
    if (load_word(record + 8u) != 0x11223344u) {
        return 2;
    }
    if (load_half(record + 0xeu) != 0x5566u) {
        return 3;
    }
    if (load_half(record + 0x14u) != 0x7788u) {
        return 4;
    }
    if (load_half(record + 0x12u) != 0x99aau) {
        return 5;
    }
    if (load_half(record + 0x10u) != 0xbbccu) {
        return 6;
    }

    const std::uint32_t zero = am3d::exe::kClipTable8009e948;
    store_word(zero, 0xa1a2a3a4u);
    store_half(zero + 4u, 1u);
    store_half(zero + 8u, 2u);
    store_half(zero + 0xcu, 3u);
    store_half(zero + 0x10u, 4u);
    am3d::exe::call_80018aec(record, 0u, load_word, load_half, store_word, store_half);
    if (load_half(record + 0xcu) != 0u || load_word(record + 8u) != 0xa1a2a3a4u) {
        return 7;
    }
    return 0;
}
