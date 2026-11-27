// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace am3d::exe {

// PS1 TIM. Flag bits 0-2 are the depth. Bit 3 means a color table is present.
// See docs/research/re/front-tim.md for the 4-bit layout used by FRONT.TIM.
struct PsxTim {
    bool ok = false;
    unsigned flag = 0;
    unsigned width = 0;
    unsigned height = 0;
    // One 15-bit color per pixel, row-major. Zero is left unpainted by callers.
    std::vector<std::uint16_t> pixels;
};

PsxTim decode_psx_tim(const std::uint8_t* bytes, std::size_t size);

}  // namespace am3d::exe
