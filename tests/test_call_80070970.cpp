// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80070970.hpp"

#include <cstdint>

namespace {

constexpr int kScratchBytes = 0x80;

void fill(std::uint8_t* bytes, std::uint8_t value) {
    for (int i = 0; i < kScratchBytes; ++i) {
        bytes[i] = value;
    }
}

bool kept(const std::uint8_t* bytes, std::uint8_t sent) {
    for (int i = 0; i < kScratchBytes; ++i) {
        if (i == 0x5c || i == 0x5d || i == 0x64 || i == 0x65 || i == 0x66 || i == 0x67 ||
            i == 0x7c || i == 0x7d) {
            continue;
        }
        if (bytes[i] != sent) {
            return false;
        }
    }
    return true;
}

}

int main() {
    std::uint32_t records[8] = {};
    records[2 * 2] = 0x01234567u;
    records[2 * 2 + 1] = 0x00010022u;
    records[3 * 2] = 0x89abcdefu;
    records[3 * 2 + 1] = 0x00ab80cdu;

    std::uint8_t scratch[kScratchBytes];
    const std::uint8_t sent = 0x11;
    fill(scratch, sent);

    std::uint32_t rd12 = 0;
    std::uint32_t rd17 = 0;
    std::uint32_t rd13 = 0;
    std::uint32_t rd18 = 0;
    am3d::exe::call_80070970(0x00300240u, records, scratch, &rd12, &rd17, &rd13, &rd18);
    if (rd12 != 0x89abcdefu || rd17 != 0x00ab80cdu || rd13 != 0x01234567u || rd18 != 0x00010022u) {
        return 1;
    }
    if (scratch[0x5c] != 0xffu || scratch[0x5d] != 0xffu) {
        return 1;
    }
    if (scratch[0x64] != 0xabu || scratch[0x65] != 0x00u) {
        return 1;
    }
    if (scratch[0x66] != 0x01u || scratch[0x67] != 0x00u) {
        return 1;
    }
    if (scratch[0x7c] != 0x80u || scratch[0x7d] != 0x00u) {
        return 1;
    }
    if (!kept(scratch, sent)) {
        return 1;
    }
    return 0;
}
