// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::platform {

// One vertex projected by GTE RTPS or RTPT. The same code site and input
// vertex in the next game frame names the same point, so its screen
// positions in two frames can be blended. Presentation only.
struct GteProjection {
    std::uint32_t pc = 0;     // address of the RTPS or RTPT instruction
    std::uint32_t vxy = 0;    // input VXY (x low, y high)
    std::uint32_t vz = 0;     // input VZ
    std::int32_t tx = 0, ty = 0, tz = 0;  // translation vector TR
    std::uint32_t sxy = 0;    // resulting screen XY as the GPU reads it
};

}  // namespace am3d::platform
