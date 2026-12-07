// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_800708fc.hpp"

#include <cstdint>

namespace {

constexpr int kScratchBytes = 0x30;

void fill(std::uint8_t* bytes, std::uint8_t value) {
    for (int i = 0; i < kScratchBytes; ++i) {
        bytes[i] = value;
    }
}

bool unchanged_except_halves(const std::uint8_t* bytes, std::uint8_t sent) {
    for (int i = 0; i < kScratchBytes; ++i) {
        if (i == 0x4 || i == 0x5 || i == 0x18 || i == 0x19 || i == 0x2c || i == 0x2d) {
            continue;
        }
        if (bytes[i] != sent) {
            return false;
        }
    }
    return true;
}

bool half_is(const std::uint8_t* bytes, int offset, std::uint8_t lo, std::uint8_t hi) {
    return bytes[offset] == lo && bytes[offset + 1] == hi;
}

}

int main() {
    std::uint8_t scratch[kScratchBytes];
    const std::uint8_t sent = 0x11;
    fill(scratch, sent);
    am3d::exe::call_800708fc(0x00000720u, scratch);
    if (!half_is(scratch, 0x4, 0x07, 0x00) ||
        !half_is(scratch, 0x18, 0x07, 0x00) ||
        !half_is(scratch, 0x2c, 0x07, 0x00) ||
        !unchanged_except_halves(scratch, sent)) {
        return 1;
    }
    return 0;
}
