// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80018b4c.hpp"
#include "call_80033954.hpp"
#include "call_80033968.hpp"
#include "call_80064470.hpp"
#include "call_8007c35c.hpp"

#include <cstdint>
#include <map>
#include <vector>

namespace {

std::map<std::uint32_t, std::uint32_t> words;

std::uint32_t load_word(std::uint32_t address) {
    return words.at(address);
}

void store(std::uint8_t* address, std::uint32_t value) {
    address[0] = static_cast<std::uint8_t>(value);
    address[1] = static_cast<std::uint8_t>(value >> 8);
    address[2] = static_cast<std::uint8_t>(value >> 16);
    address[3] = static_cast<std::uint8_t>(value >> 24);
}

std::uint32_t load(const std::uint8_t* address) {
    return static_cast<std::uint32_t>(address[0]) |
           (static_cast<std::uint32_t>(address[1]) << 8) |
           (static_cast<std::uint32_t>(address[2]) << 16) |
           (static_cast<std::uint32_t>(address[3]) << 24);
}

}

int main() {
    words[0x1000u + 28u] = 0x2000u;
    words[0x2000u + 24u] = 0x00002800u;
    words[0x2000u + 28u] = 0xFFFFFC00u;
    if (am3d::exe::call_80033954(0x1000u, load_word) != 10) {
        return 1;
    }
    if (am3d::exe::call_80033968(0x1000u, load_word) != 255u - 0xFFFFFFFFu) {
        return 2;
    }

    std::vector<std::uint8_t> record(72, 0);

    store(record.data() + 16, 0x11223344u);
    if (am3d::exe::call_80064470(record.data()) != 0x11223344u) {
        return 3;
    }

    std::vector<std::uint8_t> actor(80, 0);
    if (am3d::exe::call_80018b4c(actor.data(), 9u, 8u, 7u) != 3u) {
        return 4;
    }
    if (load(actor.data() + 60) != 9u || load(actor.data() + 64) != 8u ||
        load(actor.data() + 68) != 7u || load(actor.data() + 8) != 3u) {
        return 5;
    }

    std::uint32_t slot = 0x80000001u;
    if (am3d::exe::call_8007c35c(slot) != 0x40000000u || slot != 0x40000000u) {
        return 6;
    }
    return 0;
}
