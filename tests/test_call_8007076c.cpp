// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007076c.hpp"

#include <cstdint>

namespace {

constexpr int kScratchWords = 22;
constexpr int kField = 0x54 / 4;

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
    am3d::exe::call_8007076c(0x80808008u, scratch);
    if (scratch[kField] != 0x00808080u || !unchanged_except_field(scratch, sent)) {
        return 1;
    }
    return 0;
}
