// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007091c.hpp"

#include <cstdint>

namespace {

constexpr int kScratchBytes = 0x36;

void fill(std::uint8_t* bytes, std::uint8_t value) {
    for (int i = 0; i < kScratchBytes; ++i) {
        bytes[i] = value;
    }
}

bool unchanged_except_halves(const std::uint8_t* bytes, std::uint8_t sent) {
    for (int i = 0; i < kScratchBytes; ++i) {
        if (i == 0xc || i == 0xd || i == 0x20 || i == 0x21 || i == 0x34 || i == 0x35) {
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
    am3d::exe::call_8007091c(0x000f0028u, scratch);
    if (!half_is(scratch, 0xc, 0x00, 0x0f) ||
        !half_is(scratch, 0x20, 0x00, 0x0f) ||
        !half_is(scratch, 0x34, 0x00, 0x0f) ||
        !unchanged_except_halves(scratch, sent)) {
        return 1;
    }
    return 0;
}
