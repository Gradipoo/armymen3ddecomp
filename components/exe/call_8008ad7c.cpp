// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8008ad7c.hpp"

namespace am3d::exe {
namespace {

#include "sin_4096.inc"

}

// rcos. A negative angle is replaced by its 32-bit negation, then the
// low 12 bits select the sample. Cosine is even, so the result is not
// negated again. Negation wraps, so the most negative input uses angle 0.
// The quarter wave is kSin4096, the same 0x401 signed halfwords as the
// table at 0x800b7718. Each quadrant folds back into index 0 through 0x400.
std::int32_t call_8008ad7c(std::int32_t angle) {
    std::uint32_t bits = static_cast<std::uint32_t>(angle);
    if (angle < 0) {
        bits = 0u - bits;
    }
    bits &= 0xfffu;
    if (bits < 0x401u) {
        return kSin4096[0x400u - bits];
    }
    if (bits < 0x801u) {
        return -kSin4096[bits - 0x400u];
    }
    if (bits < 0xc01u) {
        return -kSin4096[0xc00u - bits];
    }
    return kSin4096[bits - 0xc00u];
}

}
