// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8008acac.hpp"

namespace am3d::exe {
namespace {

#include "sin_4096.inc"

// sin_1 at 0x8008ace8. The signed halfwords at 0x800b7718 are 0x401
// entries, index 0 through 0x400 (2050 bytes). They match kSin4096
// over that range. Quadrants fold back into that quarter wave.
std::int32_t sin_1(std::uint32_t angle) {
    if (angle < 0x401u) {
        return kSin4096[angle];
    }
    if (angle < 0x801u) {
        return kSin4096[0x800u - angle];
    }
    if (angle < 0xc01u) {
        return -kSin4096[angle - 0x800u];
    }
    return -kSin4096[0x1000u - angle];
}

}

// rsin. A non-negative angle uses sin_1 of the low 12 bits. A negative
// angle uses the negation of sin_1 of the low 12 bits of the negated
// angle. Negation is a 32-bit wrap, so the most negative input stays
// in range and returns 0.
std::int32_t call_8008acac(std::int32_t angle) {
    const std::uint32_t bits = static_cast<std::uint32_t>(angle);
    if (angle >= 0) {
        return sin_1(bits & 0xfffu);
    }
    return -sin_1((0u - bits) & 0xfffu);
}

}
