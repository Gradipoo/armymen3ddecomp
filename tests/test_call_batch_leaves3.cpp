// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007fd30.hpp"

#include <cstdint>
#include <map>

namespace {

std::map<std::uint32_t, std::uint32_t> words;

std::uint32_t load_word(std::uint32_t address) {
    return words.at(address);
}

void store_word(std::uint32_t address, std::uint32_t value) {
    words[address] = value;
}

}

int main() {
    words.clear();
    words[0x800b5e38u] = 0x1000u;
    words[0x1000u + 4u] = 0xf0u;
    words[0x800b5e40u + 4u] = 0x0fu;
    if (am3d::exe::call_8007fd30(1u, load_word, store_word) != 1u || words[0x1004u] != 0xffu) {
        return 1;
    }

    words[0x1004u] = 0x10u;
    words[0x800b5e40u + 12u] = 0x20u;
    if (am3d::exe::call_8007fd30(3u, load_word, store_word) != 0u || words[0x1004u] != 0x30u) {
        return 2;
    }
    return 0;
}
