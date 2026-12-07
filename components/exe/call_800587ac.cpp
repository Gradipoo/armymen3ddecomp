// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_800587ac.hpp"

namespace am3d::exe {

bool call_800587ac(const std::uint8_t* record, std::size_t size, std::int16_t out[3]) {
    if (record == nullptr || out == nullptr || size < 6) {
        return false;
    }
    for (int i = 0; i < 3; ++i) {
        const std::uint16_t bits = std::uint16_t(record[i * 2]) |
                                    (std::uint16_t(record[i * 2 + 1]) << 8);
        out[i] = std::int16_t(bits);
    }
    // gap: the retail loop at 0x800587e8 reads lhu from 0x8009f0b4 and
    // addiu at 0x8005880c steps that pointer by 6. Those bytes are
    // 4096, 0, 0, 0, 4096, 0, 0, 0, 4096. It then calls FUN_800205e0,
    // RotMatrixX (0x8008cf6c), and RotMatrixZ (0x8008d2ac). The section
    // halfwords are not read.
    return true;
}

}
