// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007090c.hpp"

#include <cstdint>

namespace {

constexpr int kScratchBytes = 0x32;

void fill(std::uint8_t* bytes, std::uint8_t value) {
    for (int i = 0; i < kScratchBytes; ++i) {
        bytes[i] = value;
    }
}

bool unchanged_except_halves(const std::uint8_t* bytes, std::uint8_t sent) {
    for (int i = 0; i < kScratchBytes; ++i) {
        if (i == 0x8 || i == 0x9 || i == 0x1c || i == 0x1d || i == 0x30 || i == 0x31) {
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
    am3d::exe::call_8007090c(0x00000024u, scratch);
    if (!half_is(scratch, 0x8, 0x00, 0x00) ||
        !half_is(scratch, 0x1c, 0x00, 0x00) ||
        !half_is(scratch, 0x30, 0x00, 0x00) ||
        !unchanged_except_halves(scratch, sent)) {
        return 1;
    }
    return 0;
}
