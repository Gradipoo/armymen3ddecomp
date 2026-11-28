// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80070c3c.hpp"

#include <cstdint>

namespace {

constexpr int kScratchWords = 19;
constexpr int kField = 0x40 / 4;

void fill(std::uint32_t* words, std::uint32_t value) {
    for (int i = 0; i < kScratchWords; ++i) {
        words[i] = value;
    }
}

bool unchanged_except_field(const std::uint32_t* words, std::uint32_t sent) {
    for (int i = 0; i < kScratchWords; ++i) {
        if (i == kField) {
            continue;
        }
        if (words[i] != sent) {
            return false;
        }
    }
    return true;
}

}

int main() {
    std::uint32_t scratch[kScratchWords];
    const std::uint32_t sent = 0x11111111u;
    fill(scratch, sent);
    am3d::exe::call_80070c3c(0x01000058u, nullptr, scratch);
    for (int i = 0; i < kScratchWords; ++i) {
        if (scratch[i] != sent) {
            return 1;
        }
    }

    std::uint32_t block[16] = {};
    block[0x1c / 4] = 0x00080000u;
    block[0x2c / 4] = 0x00100000u;
    block[0x3c / 4] = 0x12345678u;
    fill(scratch, sent);
    am3d::exe::call_80070c3c(0x01000058u, block, scratch);
    if (scratch[kField] != 0x48du || !unchanged_except_field(scratch, sent)) {
        return 1;
    }

    fill(scratch, sent);
    am3d::exe::call_80070c3c(0x00000058u, block, scratch);
    if (scratch[kField] != 2u || !unchanged_except_field(scratch, sent)) {
        return 1;
    }

    fill(scratch, sent);
    am3d::exe::call_80070c3c(0x00800058u, block, scratch);
    if (scratch[kField] != 2u || !unchanged_except_field(scratch, sent)) {
        return 1;
    }
    return 0;
}
