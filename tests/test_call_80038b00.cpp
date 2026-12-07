// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80038b00.hpp"

#include <cstdint>
#include <cstring>
#include <map>

namespace {

std::map<std::uint32_t, std::uint8_t> bytes;
std::uint32_t alloc_word = 0x186a0u;

const std::uint32_t kHashFactors[31] = {
    0x01e356e1u, 0x00030acbu, 0x004e5757u, 0x00064303u, 0x00001651u, 0x00000ea7u,
    0x000001afu, 0x000024ddu, 0x000098d3u, 0x000006afu, 0x00000029u, 0x000003cbu,
    0x0004dc1bu, 0x000006edu, 0x0000032bu, 0x001273a3u, 0x00000011u, 0x0000137fu,
    0x007848f1u, 0x01e5850fu, 0x00000003u, 0x01e356e1u, 0x00030ab7u, 0x004e5b3fu,
    0x000646ebu, 0x00000039u, 0x0000015fu, 0x00000597u, 0x00002609u, 0x000098d1u,
    0x00000459u,
};

void store_word(std::uint32_t address, std::uint32_t value) {
    for (int i = 0; i < 4; ++i) {
        bytes[address + static_cast<std::uint32_t>(i)] =
            static_cast<std::uint8_t>(value >> (8 * i));
    }
}

std::uint32_t load_word(std::uint32_t address) {
    std::uint32_t value = 0;
    for (int i = 0; i < 4; ++i) {
        value |= static_cast<std::uint32_t>(bytes[address + static_cast<std::uint32_t>(i)])
                 << (8 * i);
    }
    return value;
}

std::uint8_t load_byte(std::uint32_t address) {
    return bytes[address];
}

void plant_string(std::uint32_t address, const char* text) {
    const std::size_t n = std::strlen(text);
    for (std::size_t i = 0; i <= n; ++i) {
        bytes[address + static_cast<std::uint32_t>(i)] = static_cast<std::uint8_t>(text[i]);
    }
}

void plant_hash_table() {
    for (int i = 0; i < 31; ++i) {
        store_word(am3d::exe::kInternHashTable + static_cast<std::uint32_t>(i) * 4u,
                   kHashFactors[i]);
    }
}

std::uint32_t alloc_id() {
    const std::uint32_t old = alloc_word;
    alloc_word += 1u;
    return old;
}

}

int main() {
    plant_hash_table();
    plant_string(0x80010000u, "greenwins");
    if (am3d::exe::intern_hash_80076508(0x80010000u, load_byte, load_word) != 0xe5993d64u) {
        return 1;
    }
    plant_string(0x80010020u, "tanwins");
    if (am3d::exe::intern_hash_80076508(0x80010020u, load_byte, load_word) != 0x00cd573eu) {
        return 2;
    }
    plant_string(0x80010040u, "");
    if (am3d::exe::intern_hash_80076508(0x80010040u, load_byte, load_word) != 0u) {
        return 3;
    }

    store_word(am3d::exe::kInternCount, 0u);
    alloc_word = 0x186a0u;
    const std::uint32_t first =
        am3d::exe::call_80038b00(0x80010000u, load_word, store_word, load_byte, alloc_id);
    if (first != 0x186a0u) {
        return 4;
    }
    if (load_word(am3d::exe::kInternCount) != 1u) {
        return 5;
    }
    if (load_word(am3d::exe::kInternTable) != 0xe5993d64u) {
        return 6;
    }
    if (load_word(am3d::exe::kInternTable + 4u) != 0x186a0u) {
        return 7;
    }
    if (alloc_word != 0x186a1u) {
        return 8;
    }

    const std::uint32_t hit =
        am3d::exe::call_80038b00(0x80010000u, load_word, store_word, load_byte, alloc_id);
    if (hit != 0x186a0u || load_word(am3d::exe::kInternCount) != 1u || alloc_word != 0x186a1u) {
        return 9;
    }

    const std::uint32_t second =
        am3d::exe::call_80038b00(0x80010020u, load_word, store_word, load_byte, alloc_id);
    if (second != 0x186a1u || load_word(am3d::exe::kInternCount) != 2u) {
        return 10;
    }
    if (load_word(am3d::exe::kInternTable + 8u) != 0x00cd573eu) {
        return 11;
    }
    return 0;
}
