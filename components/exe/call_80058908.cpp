// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80058908.hpp"

namespace am3d::exe {
namespace {

std::int32_t mulhi(std::int32_t a, std::int32_t b) {
    const std::int64_t product = std::int64_t(a) * std::int64_t(b);
    return std::int32_t(product >> 32);
}

// mult by 0x2aaaaaab, mfhi, sra 3, subtract the sign bit. Toward-zero / 48.
std::int32_t div_48(std::int32_t n) {
    const std::int32_t hi = mulhi(n, 0x2aaaaaab);
    const std::int32_t sign = n >> 31;
    return (hi >> 3) - sign;
}

// bgez skip, else addiu 15, then sra 4. Toward-zero / 16.
std::int32_t div_16(std::int32_t n) {
    if (n < 0) {
        n += 15;
    }
    return n >> 4;
}

}

std::int32_t call_80058908(std::int32_t at_0x24, std::int32_t at_0x2c, int a2,
                           std::int32_t& at_0x2c_out) {
    if (a2 != 0) {
        at_0x2c = 0;
    }
    at_0x2c_out = at_0x2c;
    const std::int32_t stored = div_16(at_0x2c) + div_48(at_0x24) + 0x154;
    // gap: jal FUN_800587ac, then the copies from the pointer at offset
    // 0x14, jal FUN_80022b9c, and jal FUN_800272a4. Section halfwords are
    // not read. Retail v0 on return is not this stored word.
    return stored;
}

}
