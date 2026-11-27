// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// 0x8008d44c, RotMatrix_gte. Builds the 3 by 3 from three 12-bit angles.
// The half at angle +4 is the heading used by the Alpine walk step.
// Translation words are not written.
struct Call8008d44cResult {
    std::int16_t m00 = 0;
    std::int16_t m01 = 0;
    std::int16_t m02 = 0;
    std::int16_t m10 = 0;
    std::int16_t m11 = 0;
    std::int16_t m12 = 0;
    std::int16_t m20 = 0;
    std::int16_t m21 = 0;
    std::int16_t m22 = 0;
};

Call8008d44cResult call_8008d44c(std::int16_t vx, std::int16_t vy, std::int16_t vz);

// 0x80011fe8. Signed quotient (step << 16) / duration.
// FUN_80011da0 uses it to scale one animation half.
std::int32_t call_80011fe8(std::int32_t shifted_step, std::int32_t duration);

}
