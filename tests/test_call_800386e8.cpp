// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_800386e8.hpp"

#include <cstdint>
#include <unordered_map>

namespace {

std::unordered_map<std::uint32_t, std::uint32_t> words;

std::uint32_t load_word(std::uint32_t address) {
    const auto found = words.find(address);
    return found == words.end() ? 0u : found->second;
}

void store_word(std::uint32_t address, std::uint32_t value) {
    words[address] = value;
}

}

int main() {
    constexpr std::uint32_t base = 0x800aa298u;
    const std::uint32_t first = am3d::exe::call_800386e8(load_word, store_word);
    if (first != base || words[base + 12u] != 1u) {
        return 1;
    }
    const std::uint32_t second = am3d::exe::call_800386e8(load_word, store_word);
    if (second != base + 16u || words[second + 12u] != 1u) {
        return 1;
    }
    words.clear();
    for (std::uint32_t index = 0; index < 200u; index += 1u) {
        words[base + index * 16u + 12u] = 1u;
    }
    if (am3d::exe::call_800386e8(load_word, store_word) != 0u) {
        return 1;
    }
    return 0;
}
