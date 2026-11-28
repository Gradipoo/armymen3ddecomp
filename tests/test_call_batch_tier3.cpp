// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8001a364.hpp"
#include "call_800361d0.hpp"
#include "call_80036214.hpp"
#include "call_80071f54.hpp"
#include "call_8008012c.hpp"

#include <cstdint>
#include <map>

namespace {

std::map<std::uint32_t, std::uint8_t> bytes;
int loads;

std::uint32_t load_word(std::uint32_t address) {
    loads += 1;
    std::uint32_t value = 0;
    for (int i = 0; i < 4; ++i) {
        value |= static_cast<std::uint32_t>(bytes[address + static_cast<std::uint32_t>(i)]) << (8 * i);
    }
    return value;
}

void store_word(std::uint32_t address, std::uint32_t value) {
    for (int i = 0; i < 4; ++i) {
        bytes[address + static_cast<std::uint32_t>(i)] =
            static_cast<std::uint8_t>(value >> (8 * i));
    }
}

std::uint16_t load_half(std::uint32_t address) {
    return static_cast<std::uint16_t>(bytes[address] |
                                      (static_cast<std::uint16_t>(bytes[address + 1u]) << 8));
}

void store_half(std::uint32_t address, std::uint16_t value) {
    bytes[address] = static_cast<std::uint8_t>(value);
    bytes[address + 1u] = static_cast<std::uint8_t>(value >> 8);
}

std::int8_t load_byte(std::uint32_t address) {
    return static_cast<std::int8_t>(bytes[address]);
}

void put_half(std::uint32_t address, std::uint16_t value) {
    store_half(address, value);
}

void put_word(std::uint32_t address, std::uint32_t value) {
    store_word(address, value);
}

int fail(int code) {
    return code;
}

}

int main() {
    bytes.clear();
    const std::uint32_t src = 0x1000u;
    const std::uint32_t dest = 0x2000u;
    for (int i = 0; i < 17; ++i) {
        put_half(src + static_cast<std::uint32_t>(i * 2), static_cast<std::uint16_t>(0x100 + i));
    }
    put_half(dest + 160u + 32u, 0xeeeeu);
    am3d::exe::call_8001a364(dest, src, load_half, store_half);
    for (int i = 0; i < 16; ++i) {
        if (load_half(dest + 160u + static_cast<std::uint32_t>(i * 2)) !=
            static_cast<std::uint16_t>(0x100 + i)) {
            return fail(1);
        }
    }
    if (load_half(dest + 160u + 32u) != 0xeeeeu) {
        return fail(2);
    }

    bytes.clear();
    loads = 0;
    const std::uint32_t base = 0x3000u;
    put_word(base + 0x30u, 0u);
    am3d::exe::call_800361d0(base, load_word, store_word);
    if (loads != 2) {
        return fail(3);
    }
    put_word(base + 0x30u, 1u);
    put_word(base + 0x20u, 0x4000u);
    put_word(0x4000u + 0x78u, 0u);
    am3d::exe::call_800361d0(base, load_word, store_word);
    if (load_word(0x4000u + 0x78u) != 2u) {
        return fail(4);
    }
    put_word(base + 0x30u, 0u);
    put_word(base + 0x20u, 0x5000u);
    put_word(0x5000u + 0x78u, 9u);
    am3d::exe::call_80036214(base, load_word, store_word);
    if (load_word(0x5000u + 0x78u) != 9u) {
        return fail(5);
    }
    put_word(base + 0x30u, 1u);
    am3d::exe::call_80036214(base, load_word, store_word);
    if (load_word(0x5000u + 0x78u) != 1u) {
        return fail(6);
    }

    bytes.clear();
    const std::uint32_t clear_base = 0x80073508u;
    const std::uint32_t clear_bytes = 32u * 32u;
    for (std::uint32_t i = 0; i < clear_bytes + 4u; i += 4u) {
        put_word(clear_base + i, 0xffffffffu);
    }
    am3d::exe::call_80071f54(store_word);
    for (std::uint32_t i = 0; i < clear_bytes; i += 4u) {
        if (load_word(clear_base + i) != 0u) {
            return fail(7);
        }
    }
    if (load_word(clear_base + clear_bytes) != 0xffffffffu) {
        return fail(8);
    }

    bytes.clear();
    if (am3d::exe::call_8008012c(0u, load_byte) != 0) {
        return fail(9);
    }
    put_word(0x6000u, 0u);
    if (am3d::exe::call_8008012c(0x6000u, load_byte) != 0) {
        return fail(10);
    }
    bytes[0x6000u] = static_cast<std::uint8_t>('A');
    bytes[0x6001u] = 0u;
    if (am3d::exe::call_8008012c(0x6000u, load_byte) != 1) {
        return fail(11);
    }
    return 0;
}
